import { StyleSheet, View } from "react-native";

import { Radius, withAlpha, type ThemeColor } from "@/constants/theme";
import { useTheme } from "@/hooks/use-theme";

type ProgressBarProps = {
  percent: number; // 0..100
  color: ThemeColor;
};

export default function ProgressBar({ percent, color }: ProgressBarProps) {
  const theme = useTheme();
  const clamped = Math.min(100, Math.max(0, percent));

  return (
    <View style={[styles.track, { backgroundColor: withAlpha(theme[color], 0.15) }]}>
      <View
        style={[
          styles.fill,
          { width: `${clamped}%`, backgroundColor: theme[color] },
        ]}
      />
    </View>
  );
}

const styles = StyleSheet.create({
  track: {
    height: 8,
    borderRadius: Radius.pill,
    overflow: "hidden",
  },
  fill: {
    height: "100%",
    borderRadius: Radius.pill,
  },
});
