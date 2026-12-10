import { StyleSheet, View, type ViewProps } from "react-native";

import { Radius, Spacing, withAlpha, type ThemeColor } from "@/constants/theme";
import { useTheme } from "@/hooks/use-theme";

type CardProps = ViewProps & {
  // Tints the card with a color (e.g. the engine state) instead of plain surface.
  tint?: ThemeColor;
};

// The one card look used everywhere: surface, hairline border, soft shadow.
export default function Card({ style, tint, ...rest }: CardProps) {
  const theme = useTheme();

  return (
    <View
      style={[
        styles.card,
        {
          backgroundColor: tint ? withAlpha(theme[tint], 0.12) : theme.surface,
          borderColor: tint ? withAlpha(theme[tint], 0.35) : theme.border,
        },
        style,
      ]}
      {...rest}
    />
  );
}

const styles = StyleSheet.create({
  card: {
    borderRadius: Radius.card,
    borderWidth: StyleSheet.hairlineWidth,
    padding: Spacing.three,
    gap: Spacing.two,
    boxShadow: "0 2px 10px rgba(15, 30, 40, 0.06)",
  },
});
