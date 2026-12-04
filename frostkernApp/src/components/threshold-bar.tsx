import { StyleSheet, View } from "react-native";

import { ThemedText } from "@/components/themed-text";
import { Radius, Spacing, withAlpha } from "@/constants/theme";
import { useTheme } from "@/hooks/use-theme";

type ThresholdBarProps = {
  tOff: number;
  tOn: number;
  tFull: number;
  minPct: number;
};

// A picture of the AUTO curve: off up to T off, a hysteresis band up to T on,
// minPct→100 % ramp up to T full, then 100 %. Updates while typing.
export default function ThresholdBar({ tOff, tOn, tFull, minPct }: ThresholdBarProps) {
  const theme = useTheme();
  const ok =
    [tOff, tOn, tFull].every(Number.isFinite) && tOff < tOn && tOn < tFull;
  if (!ok) return null;

  // Padding on both ends so the "off" and "100 %" parts are visible too.
  const pad = Math.max(2, (tFull - tOff) * 0.25);
  const span = tFull - tOff + pad * 2;
  const grow = (a: number, b: number) => ({ flexGrow: Math.max(0.0001, (b - a) / span) });

  const label = (v: number) => `${Number.isInteger(v) ? v : v.toFixed(1)}°`;

  return (
    <View style={styles.wrap}>
      <View style={styles.track}>
        <View style={[grow(0, pad), { backgroundColor: theme.border }]} />
        <View style={[grow(tOff, tOn), { backgroundColor: withAlpha(theme.accent, 0.25) }]} />
        <View style={[grow(tOn, tFull), { backgroundColor: withAlpha(theme.accent, 0.6) }]} />
        <View style={[grow(0, pad), { backgroundColor: theme.accent }]} />
      </View>
      <View style={styles.labels}>
        <View style={grow(0, pad)} />
        <ThemedText type="caption" themeColor="textSecondary" style={[grow(tOff, tOn), styles.left]}>
          {label(tOff)}
        </ThemedText>
        <ThemedText type="caption" themeColor="textSecondary" style={[grow(tOn, tFull), styles.left]}>
          {label(tOn)} · {minPct}%
        </ThemedText>
        <ThemedText type="caption" themeColor="accent" style={[grow(0, pad), styles.left]}>
          {label(tFull)}
        </ThemedText>
      </View>
    </View>
  );
}

const styles = StyleSheet.create({
  wrap: {
    gap: Spacing.one,
    paddingTop: Spacing.one,
    paddingBottom: Spacing.two,
  },
  track: {
    flexDirection: "row",
    height: 10,
    borderRadius: Radius.pill,
    overflow: "hidden",
    gap: 2,
  },
  labels: {
    flexDirection: "row",
  },
  left: {
    flexBasis: 0,
    fontWeight: "600",
  },
});
