import { StyleSheet, View } from "react-native";

import Pill from "@/components/pill";
import ProgressBar from "@/components/progress-bar";
import Section from "@/components/section";
import { ThemedText } from "@/components/themed-text";
import { SENSORS, type BatteryId, type SensorId } from "@/constants/sensors";
import { Spacing } from "@/constants/theme";
import { useLiveData } from "@/context/live-data";
import { useSettings } from "@/context/settings";
import SensorCard from "./sensor-card";

// Below this estimate the bar turns orange: time to change the 4 AA cells.
const BATTERY_LOW_PCT = 20;

export default function SensorGrid() {
  const { readings, batteryPercent } = useLiveData();
  const { t } = useSettings();

  // "—" = no valid reading (slave not reporting or sensor fault).
  const show = (sensor: SensorId) => {
    const value = readings[sensor];
    return value === null ? "—" : value.toFixed(SENSORS[sensor].decimals);
  };

  // The percent is a voltage scale (3.6 V = 0 %, 6.4 V = 100 %), not a
  // measured capacity, so the card says "est.".
  const batteryFooter = (battery: BatteryId) => {
    const pct = batteryPercent[battery];
    if (readings[battery] === null || pct === null) return null;
    return (
      <View style={styles.battery}>
        <ProgressBar percent={pct} color={pct < BATTERY_LOW_PCT ? "warning" : "success"} />
        <ThemedText type="caption" themeColor="textSecondary">
          {t("batteryEstimate").replace("{pct}", String(pct))}
        </ThemedText>
      </View>
    );
  };

  // How much the radiator cools the water: inlet minus outlet.
  const tIn = readings.temperatureIn;
  const tOut = readings.temperatureOut;
  const delta =
    tIn !== null && tOut !== null ? (
      <Pill
        label={t("deltaT").replace("{temp}", (tIn - tOut).toFixed(1))}
        color="accent"
      />
    ) : null;

  return (
    <>
      <Section title={t("waterLoop")} accessory={delta}>
        <View style={styles.row}>
          <SensorCard sensor="temperatureIn" value={show("temperatureIn")} />
          <SensorCard sensor="temperatureOut" value={show("temperatureOut")} />
        </View>
        <View style={styles.row}>
          <SensorCard sensor="flowRateIn" value={show("flowRateIn")} />
          <SensorCard sensor="flowRateOut" value={show("flowRateOut")} />
        </View>
      </Section>

      <Section title={t("acSection")}>
        <SensorCard sensor="acAirOut" value={show("acAirOut")} wide />
      </Section>

      <Section title={t("batterySection")}>
        <View style={styles.row}>
          <SensorCard
            sensor="batteryIn"
            value={show("batteryIn")}
            footer={batteryFooter("batteryIn")}
          />
          <SensorCard
            sensor="batteryOut"
            value={show("batteryOut")}
            footer={batteryFooter("batteryOut")}
          />
        </View>
      </Section>
    </>
  );
}

const styles = StyleSheet.create({
  row: {
    flexDirection: "row",
    gap: Spacing.two + 4,
  },
  battery: {
    marginTop: Spacing.two,
    gap: Spacing.one,
  },
});
