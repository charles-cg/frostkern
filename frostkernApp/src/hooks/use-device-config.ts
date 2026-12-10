import { onAuthStateChanged } from "firebase/auth";
import { onValue, ref, serverTimestamp, set } from "firebase/database";
import { useEffect, useState } from "react";

import { auth, db } from "@/lib/firebase";

// What the app writes to /config. The ESP32 polls it every 2 s and keeps the
// master's fans matching it (SET_AC_FAN + SET_AUTO_FAN UART frames).
export type DeviceConfig = {
  acOn: boolean; // A/C fan: on/off only.
  autoOn: boolean; // Radiator fan follows the slave temperature.
  tOffC: number; // Radiator stops at or below this.
  tOnC: number; // Radiator starts (from stopped) at this, at minPct.
  tFullC: number; // Radiator at 100 % at or above this.
  minPct: number; // Lowest radiator speed while running, 1–100.
  rev: number; // Server time of the write; a new value means "apply again".
};
export type DeviceSettings = Omit<DeviceConfig, "rev">;

// What the ESP32 writes to /configStatus once the master's FAN_STATUS matches
// (or the master says no, or nothing happens for a while).
type ConfigStatus = {
  rev: number;
  state: "applied" | "rejected" | "timeout";
  code: number;
};

// What the ESP32 writes to /master from MASTER_AIR and FAN_STATUS.
export type MasterState = {
  airC?: number; // A/C DS18B20; missing = no valid reading.
  acOn?: boolean;
  autoOn?: boolean;
  radiatorPct?: number;
  // 0 off, 1 cool (below T_ON), 2 regulating, 3 no fresh input (forced 100 %), 4 bench.
  radiatorReason?: number;
};

// Same rules as AppFanConfig_Valid() in FrostKernST/Core/Src/app_fan_policy.c.
export const FAN_TEMP_LOWEST_C = -40;
export const FAN_TEMP_HIGHEST_C = 125;

// Before anything is saved: AUTO off. The thresholds are only an example;
// Ximena's notes say they must come from bench calibration.
export const DEFAULT_SETTINGS: DeviceSettings = {
  acOn: false,
  autoOn: true, // Always AUTO; there is no switch for it.
  tOffC: 25,
  tOnC: 30,
  tFullC: 40,
  minPct: 40,
};

// "sending": written to Firebase, the master doesn't show it applied yet.
export type SyncState =
  "loading" | "sending" | "applied" | "rejected" | "timeout";

function isConfig(value: unknown): value is DeviceConfig {
  const v = value as DeviceConfig | null;
  return (
    v !== null &&
    typeof v === "object" &&
    typeof v.acOn === "boolean" &&
    typeof v.autoOn === "boolean" &&
    typeof v.tOffC === "number" &&
    typeof v.tOnC === "number" &&
    typeof v.tFullC === "number" &&
    typeof v.minPct === "number" &&
    typeof v.rev === "number"
  );
}

export function useDeviceConfig() {
  const [signedIn, setSignedIn] = useState(auth.currentUser !== null);
  // undefined = not loaded yet, null = nothing saved yet.
  const [config, setConfig] = useState<DeviceConfig | null | undefined>();
  const [status, setStatus] = useState<ConfigStatus | null>(null);
  const [master, setMaster] = useState<MasterState | null>(null);
  const [error, setError] = useState<string | null>(null);

  // LiveDataProvider does the (anonymous) sign-in; just wait for it.
  useEffect(
    () => onAuthStateChanged(auth, (user) => setSignedIn(user !== null)),
    [],
  );

  useEffect(() => {
    if (!signedIn) return;
    const onError = (e: Error) => setError(e.message);
    const unsubscribers = [
      onValue(
        ref(db, "config"),
        (s) => setConfig(isConfig(s.val()) ? s.val() : null),
        onError,
      ),
      onValue(ref(db, "configStatus"), (s) => setStatus(s.val()), onError),
      onValue(ref(db, "master"), (s) => setMaster(s.val()), onError),
    ];
    return () => unsubscribers.forEach((unsubscribe) => unsubscribe());
  }, [signedIn]);

  // Writes the whole object every time, so the ESP32 never reads half of it.
  const save = async (next: DeviceSettings) => {
    setError(null);
    try {
      // autoOn is forced: an old saved "false" must not stick around.
      await set(ref(db, "config"), {
        ...next,
        autoOn: true,
        rev: serverTimestamp(),
      });
    } catch (e) {
      setError(e instanceof Error ? e.message : String(e));
    }
  };

  let syncState: SyncState;
  if (config === undefined) {
    syncState = "loading";
  } else if (config === null) {
    syncState = "applied"; // Nothing saved, nothing pending.
  } else if (status?.rev !== config.rev) {
    syncState = "sending";
  } else {
    syncState = status.state;
  }

  return {
    config,
    master,
    syncState,
    rejectCode: status?.code ?? 0,
    error,
    save,
  };
}
