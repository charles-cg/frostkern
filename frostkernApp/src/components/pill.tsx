import { StyleSheet, View } from "react-native";

import { ThemedText } from "@/components/themed-text";
import { Radius, Spacing, withAlpha, type ThemeColor } from "@/constants/theme";
import { useTheme } from "@/hooks/use-theme";

type PillProps = {
  label: string;
  color: ThemeColor;
  // A small dot before the text, e.g. for "Live".
  dot?: boolean;
};

export default function Pill({ label, color, dot }: PillProps) {
  const theme = useTheme();

  return (
    <View
      style={[styles.pill, { backgroundColor: withAlpha(theme[color], 0.14) }]}
    >
      {dot ? (
        <View style={[styles.dot, { backgroundColor: theme[color] }]} />
      ) : null}
      <ThemedText type="caption" themeColor={color} style={styles.text}>
        {label}
      </ThemedText>
    </View>
  );
}

const styles = StyleSheet.create({
  pill: {
    flexDirection: "row",
    alignItems: "center",
    gap: Spacing.one + 2,
    borderRadius: Radius.pill,
    paddingHorizontal: Spacing.two + 2,
    paddingVertical: Spacing.one,
    alignSelf: "flex-start",
    maxWidth: "100%",
  },
  dot: {
    width: 7,
    height: 7,
    borderRadius: 4,
  },
  text: {
    fontWeight: "600",
    flexShrink: 1,
  },
});
