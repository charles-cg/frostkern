import LineGraph from "@/components/line-graph";
import Pill from "@/components/pill";
import Screen from "@/components/screen";
import Section from "@/components/section";
import type { SensorId } from "@/constants/sensors";
import {
  HISTORY_LENGTH,
  HISTORY_PERIOD_MS,
  useLiveData,
} from "@/context/live-data";
import { useSettings } from "@/context/settings";

const WINDOW_MIN = Math.round((HISTORY_LENGTH * HISTORY_PERIOD_MS) / 60_000);

export default function Graph() {
  const { t } = useSettings();
  const { history, readings } = useLiveData();

  // A sensor's valid values over the window. Gaps (no reading) are skipped,
  // never drawn as 0.
  const graph = (sensor: SensorId) => (
    <LineGraph
      sensor={sensor}
      data={history.flatMap((p) => {
        const value = p.readings[sensor];
        return value === null ? [] : [value];
      })}
      current={readings[sensor]}
    />
  );

  return (
    <Screen
      title={t("tabGraph")}
      accessory={
        <Pill
          label={t("graphWindow").replace("{min}", String(WINDOW_MIN))}
          color="textSecondary"
        />
      }
    >
      <Section title={t("waterLoop")}>
        {graph("temperatureIn")}
        {graph("temperatureOut")}
        {graph("flowRateIn")}
        {graph("flowRateOut")}
      </Section>
      <Section title={t("acSection")}>{graph("acAirOut")}</Section>
      <Section title={t("batterySection")}>
        {graph("batteryIn")}
        {graph("batteryOut")}
      </Section>
    </Screen>
  );
}
