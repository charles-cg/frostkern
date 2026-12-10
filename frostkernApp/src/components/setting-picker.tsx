import { Picker } from "@expo/ui";
import { Platform, StyleSheet, View } from "react-native";

import Card from "@/components/card";
import IconBadge, { type IconName } from "@/components/icon-badge";
import { ThemedHost } from "@/components/themed-host";
import { ThemedText } from "@/components/themed-text";
import { Spacing } from "@/constants/theme";

type SettingPickerProps<T extends string> = {
  label: string;
  icon?: IconName;
  options: { label: string; value: T }[];
  value: T;
  onValueChange: (value: T) => void;
};

export default function SettingPicker<T extends string>({
  label,
  icon,
  options,
  value,
  onValueChange,
}: SettingPickerProps<T>) {
  return (
    <Card style={styles.card}>
      {icon ? <IconBadge icon={icon} color="accent" /> : null}
      <ThemedText type="default" style={styles.label}>
        {label}
      </ThemedText>

      {/* appearance="menu": a native dropdown menu on iOS and Android.
          On Android it's a Material text field that wants ~280dp, which
          squeezes the label, so we cap its width there. */}
      <View>
        <ThemedHost
          matchContents={Platform.OS === "android" ? { vertical: true } : true}
          style={Platform.OS === "android" ? styles.androidPicker : undefined}
        >
          <Picker
            appearance="menu"
            selectedValue={value}
            onValueChange={onValueChange}
          >
            {options.map((option) => (
              <Picker.Item
                key={option.value}
                label={option.label}
                value={option.value}
              />
            ))}
          </Picker>
        </ThemedHost>
      </View>
    </Card>
  );
}

const styles = StyleSheet.create({
  card: {
    flexDirection: "row",
    alignItems: "center",
    gap: Spacing.three,
  },
  label: {
    flex: 1,
    fontWeight: "600",
  },
  androidPicker: {
    width: 150,
  },
});
