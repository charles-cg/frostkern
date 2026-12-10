import { MaterialCommunityIcons } from "@expo/vector-icons";
import type { ComponentProps } from "react";
import { StyleSheet, View } from "react-native";

import { Radius, withAlpha, type ThemeColor } from "@/constants/theme";
import { useTheme } from "@/hooks/use-theme";

export type IconName = ComponentProps<typeof MaterialCommunityIcons>["name"];

type IconBadgeProps = {
  icon: IconName;
  color: ThemeColor;
  size?: number;
};

// A rounded square in a soft tint of the color, with the icon on top.
export default function IconBadge({ icon, color, size = 36 }: IconBadgeProps) {
  const theme = useTheme();

  return (
    <View
      style={[
        styles.badge,
        {
          width: size,
          height: size,
          backgroundColor: withAlpha(theme[color], 0.15),
        },
      ]}
    >
      <MaterialCommunityIcons
        name={icon}
        size={Math.round(size * 0.55)}
        color={theme[color]}
      />
    </View>
  );
}

const styles = StyleSheet.create({
  badge: {
    borderRadius: Radius.small,
    alignItems: "center",
    justifyContent: "center",
  },
});
