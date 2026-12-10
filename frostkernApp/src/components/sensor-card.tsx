import type { ReactNode } from "react";
import { StyleSheet, View } from "react-native";

import Card from "@/components/card";
import IconBadge from "@/components/icon-badge";
import { ThemedText } from "@/components/themed-text";
import { SENSORS, type SensorId } from "@/constants/sensors";
import { Spacing } from "@/constants/theme";
import { useSettings } from "@/context/settings";

type SensorCardProps = {
  sensor: SensorId;
  value: string;
  // Wide: icon and value side by side, for a card that takes a whole row.
  wide?: boolean;
  // Extra line under the value, e.g. a battery's charge bar.
  footer?: ReactNode;
};

export default function SensorCard({ sensor, value, wide, footer }: SensorCardProps) {
  const { t } = useSettings();
  const { unit, color, icon } = SENSORS[sensor];

  const reading = (
    <ThemedText type="value">
      {value}
      <ThemedText type="small" themeColor="textSecondary">
        {" "}
        {unit}
      </ThemedText>
    </ThemedText>
  );

  if (wide) {
    return (
      <Card style={styles.wide}>
        <IconBadge icon={icon} color={color} size={44} />
        <View style={styles.wideText}>
          <ThemedText type="eyebrow" themeColor="textSecondary">
            {t(sensor)}
          </ThemedText>
          {reading}
          {footer}
        </View>
      </Card>
    );
  }

  return (
    <Card style={styles.card}>
      <View style={styles.top}>
        <IconBadge icon={icon} color={color} />
      </View>
      <ThemedText type="eyebrow" themeColor="textSecondary" numberOfLines={1}>
        {t(sensor)}
      </ThemedText>
      {reading}
      {footer}
    </Card>
  );
}

const styles = StyleSheet.create({
  card: {
    flex: 1,
    // Pins the value to the bottom so values line up across a row.
    justifyContent: "space-between",
  },
  top: {
    marginBottom: Spacing.two,
  },
  wide: {
    flexDirection: "row",
    alignItems: "center",
    gap: Spacing.three,
  },
  wideText: {
    flex: 1,
    gap: Spacing.half,
  },
});
