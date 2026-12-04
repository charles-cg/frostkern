import { Switch } from "@expo/ui";
import type { ReactNode } from "react";
import { StyleSheet, View } from "react-native";

import Card from "@/components/card";
import IconBadge, { type IconName } from "@/components/icon-badge";
import { ThemedHost } from "@/components/themed-host";
import { ThemedText } from "@/components/themed-text";
import { Spacing, type ThemeColor } from "@/constants/theme";

type SettingSwitchProps = {
  label: string;
  description?: string;
  icon?: IconName;
  iconColor?: ThemeColor;
  value: boolean;
  onValueChange: (value: boolean) => void;
  // Extra content under the row, inside the same card.
  children?: ReactNode;
};

export default function SettingSwitch({
  label,
  description,
  icon,
  iconColor = "accent",
  value,
  onValueChange,
  children,
}: SettingSwitchProps) {
  return (
    <Card>
      <View style={styles.row}>
        {icon ? <IconBadge icon={icon} color={iconColor} /> : null}
        <View style={styles.text}>
          <ThemedText type="default" style={styles.label}>
            {label}
          </ThemedText>
          {description ? (
            <ThemedText type="caption" themeColor="textSecondary">
              {description}
            </ThemedText>
          ) : null}
        </View>

        {/* Host is the bridge between React Native and the native UI. */}
        <ThemedHost matchContents>
          <Switch value={value} onValueChange={onValueChange} />
        </ThemedHost>
      </View>
      {children}
    </Card>
  );
}

const styles = StyleSheet.create({
  row: {
    flexDirection: "row",
    alignItems: "center",
    gap: Spacing.three,
  },
  text: {
    flex: 1,
    gap: Spacing.half,
  },
  label: {
    fontWeight: "600",
  },
});
