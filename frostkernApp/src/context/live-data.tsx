import { onAuthStateChanged, signInAnonymously } from "firebase/auth";
import { onValue, ref } from "firebase/database";
import {
  createContext,
  useContext,
  useEffect,
  useRef,
  useState,
  type ReactNode,
} from "react";

import type { BatteryId, SensorId } from "@/constants/sensors";
import { auth, db } from "@/lib/firebase";

// What the ESP32 bridge writes to /slaves/{IEEE}/telemetry.
// A missing tempC/flowLpm means that reading is not valid right now.
type Telemetry = {
  nodeId?: number;
  tempC?: number;
  flowLpm?: number;
  ts?: number;
};
// /slaves/{IEEE}/battery, from the Master's BATTERY frame. Its own node so a
// battery report doesn't count as fresh telemetry. Missing volts = no valid
// reading; missing pct = voltage known but no estimate.
type Battery = {
  volts?: number;
  pct?: number;
  ts?: number;
};
type SlavesSnapshot = Record<string, { telemetry?: Telemetry; battery?: Battery }>;

// Which slave measures what, fixed by IEEE (the Firebase key). nodeId is NOT
// used: the master gives it out in join order, so after a reboot the two
// slaves can swap numbers. FC28 sits at the radiator inlet, FD70 at the
// radiator outlet. Any other board (e.g. an old FC18 entry) is ignored.
const INLET = { temp: "temperatureIn", flow: "flowRateIn", battery: "batteryIn" } as const;
const OUTLET = { temp: "temperatureOut", flow: "flowRateOut", battery: "batteryOut" } as const;
const POSITION_BY_IEEE: Record<string, typeof INLET | typeof OUTLET> = {
  "0080E1FFFE32FC28": INLET,
  "0080E1FFFE32FD70": OUTLET,
};

function sensorsFor(ieee: string) {
  return POSITION_BY_IEEE[ieee.toUpperCase()];
}

// The bridge writes /bridge/lastSeen every 30 s; three missed writes = offline.
const BRIDGE_TIMEOUT_MS = 90_000;

export type LiveStatus = "connecting" | "live" | "bridgeOffline" | "error";
export type Readings = Record<SensorId, number | null>;
// Estimated charge 0..100 per slave pack; null = unknown.
export type BatteryPercent = Record<BatteryId, number | null>;
// One point per HISTORY_PERIOD_MS while live; null where a sensor had no
// valid reading at that moment.
export type HistoryPoint = { at: number; readings: Readings };

// The bridge only stores the latest value, so the graphs are built here from
// what the app sees: one sample every 5 s, the last 5 minutes.
export const HISTORY_PERIOD_MS = 5_000;
export const HISTORY_LENGTH = 60;

type LiveDataValue = {
  status: LiveStatus;
  readings: Readings;
  batteryPercent: BatteryPercent;
  history: HistoryPoint[];
  // Server time (ms) of the newest telemetry, and how old it is now.
  updatedAt: number | null;
  ageMs: number | null;
  error: string | null;
};

const LiveDataContext = createContext<LiveDataValue | null>(null);

export function LiveDataProvider({ children }: { children: ReactNode }) {
  const [signedIn, setSignedIn] = useState(false);
  const [error, setError] = useState<string | null>(null);
  // undefined = not loaded yet, null = loaded but nothing there.
  const [slaves, setSlaves] = useState<SlavesSnapshot | null | undefined>();
  // /master/airC: the A/C outlet air (DS18B20). Missing = no valid reading.
  const [airC, setAirC] = useState<number | null>(null);
  const [bridgeLastSeen, setBridgeLastSeen] = useState<number | null | undefined>();
  // Phone clock minus server clock; Firebase measures it for us.
  const [serverOffset, setServerOffset] = useState(0);
  // Ticks every second so "updated N s ago" counts up 1, 2, 3… instead of
  // jumping in 5 s steps, and the offline check stays current.
  const [now, setNow] = useState(() => Date.now());
  const [history, setHistory] = useState<HistoryPoint[]>([]);

  // Sign in once. The rules only let signed-in users read; an anonymous
  // account is enough and needs no screen.
  useEffect(() => {
    return onAuthStateChanged(auth, (user) => {
      if (user) {
        setSignedIn(true);
      } else {
        signInAnonymously(auth).catch((e) => setError(String(e.code ?? e)));
      }
    });
  }, []);

  // Live listeners: Firebase calls these on every change, no polling.
  useEffect(() => {
    if (!signedIn) return;
    const onError = (e: Error) => setError(e.message);
    const unsubscribers = [
      onValue(ref(db, "slaves"), (s) => setSlaves(s.val()), onError),
      onValue(
        ref(db, "master/airC"),
        (s) => setAirC(typeof s.val() === "number" ? s.val() : null),
        onError,
      ),
      onValue(ref(db, "bridge/lastSeen"), (s) => setBridgeLastSeen(s.val()), onError),
      onValue(ref(db, ".info/serverTimeOffset"), (s) => setServerOffset(s.val() ?? 0)),
    ];
    return () => unsubscribers.forEach((unsubscribe) => unsubscribe());
  }, [signedIn]);

  useEffect(() => {
    const id = setInterval(() => setNow(Date.now()), 1000);
    return () => clearInterval(id);
  }, []);

  const readings: Readings = {
    temperatureIn: null,
    temperatureOut: null,
    flowRateIn: null,
    flowRateOut: null,
    acAirOut: airC,
    batteryIn: null,
    batteryOut: null,
  };
  const batteryPercent: BatteryPercent = { batteryIn: null, batteryOut: null };
  const batteryTs: Partial<Record<BatteryId, number>> = {};
  let updatedAt: number | null = null;
  // If an old board's entry is still in /slaves, the newest telemetry wins
  // its position instead of whichever key Object.entries lists last.
  const positionTs: Partial<Record<SensorId, number>> = {};
  for (const [ieee, slave] of Object.entries(slaves ?? {})) {
    const sensors = sensorsFor(ieee);
    if (!sensors) continue;
    const battery = slave?.battery;
    const batteryAt = typeof battery?.ts === "number" ? battery.ts : 0;
    if (battery && batteryAt >= (batteryTs[sensors.battery] ?? -1)) {
      batteryTs[sensors.battery] = batteryAt;
      readings[sensors.battery] = typeof battery.volts === "number" ? battery.volts : null;
      batteryPercent[sensors.battery] =
        typeof battery.pct === "number" && battery.pct >= 0 && battery.pct <= 100
          ? battery.pct
          : null;
    }
    const telemetry = slave?.telemetry;
    if (!telemetry) continue;
    const ts = typeof telemetry.ts === "number" ? telemetry.ts : 0;
    if (ts < (positionTs[sensors.temp] ?? -1)) continue;
    positionTs[sensors.temp] = ts;
    // The bridge writes null for an invalid reading, which deletes the key.
    readings[sensors.temp] = typeof telemetry.tempC === "number" ? telemetry.tempC : null;
    readings[sensors.flow] = typeof telemetry.flowLpm === "number" ? telemetry.flowLpm : null;
    if (ts > 0) {
      updatedAt = Math.max(updatedAt ?? 0, ts);
    }
  }

  const serverNow = now + serverOffset;
  let status: LiveStatus;
  if (error) {
    status = "error";
  } else if (!signedIn || slaves === undefined || bridgeLastSeen === undefined) {
    status = "connecting";
  } else if (bridgeLastSeen === null || serverNow - bridgeLastSeen > BRIDGE_TIMEOUT_MS) {
    status = "bridgeOffline";
  } else {
    status = "live";
  }

  // The interval below reads the newest values through a ref, so it doesn't
  // restart (and lose its rhythm) every second when `now` ticks.
  const latest = useRef({ status, readings });
  useEffect(() => {
    latest.current = { status, readings };
  });
  useEffect(() => {
    const id = setInterval(() => {
      const { status: s, readings: r } = latest.current;
      // Offline = frozen last-known values; plotting them would draw a fake
      // flat line, so the graph just pauses.
      if (s !== "live") return;
      setHistory((h) => [...h, { at: Date.now(), readings: { ...r } }].slice(-HISTORY_LENGTH));
    }, HISTORY_PERIOD_MS);
    return () => clearInterval(id);
  }, []);

  return (
    <LiveDataContext.Provider
      value={{
        status,
        readings,
        batteryPercent,
        history,
        updatedAt,
        ageMs: updatedAt === null ? null : Math.max(0, serverNow - updatedAt),
        error,
      }}
    >
      {children}
    </LiveDataContext.Provider>
  );
}

export function useLiveData() {
  const context = useContext(LiveDataContext);
  if (!context) {
    throw new Error("useLiveData must be used inside <LiveDataProvider>");
  }
  return context;
}
