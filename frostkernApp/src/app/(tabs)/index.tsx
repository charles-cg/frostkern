import EngineStateCard from "@/components/engine-state-card";
import LiveStatus from "@/components/live-status";
import Screen from "@/components/screen";
import SensorGrid from "@/components/sensor-grid";
import { useLiveData } from "@/context/live-data";
import { useSettings } from "@/context/settings";
import Pill from "@/components/pill";

export default function Index() {
  const { t } = useSettings();
  const { status, error } = useLiveData();

  return (
    <Screen title={t("tabDashboard")} accessory={<LiveStatus />}>
      <EngineStateCard state="normal" detail={t("engineAllOk")} />
      <SensorGrid />
      {/* The long explanations, only when something is wrong. */}
      {status === "bridgeOffline" ? (
        <Pill label={t("liveBridgeOffline")} color="warning" />
      ) : null}
      {status === "error" ? (
        <Pill label={`${t("liveError")}${error ? ` (${error})` : ""}`} color="danger" />
      ) : null}
    </Screen>
  );
}
