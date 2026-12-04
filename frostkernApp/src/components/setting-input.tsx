import { TextInput } from "@expo/ui";
import { StyleSheet, View } from "react-native";

import { ThemedHost } from "@/components/themed-host";
import { ThemedText } from "@/components/themed-text";
import { Radius, Spacing } from "@/constants/theme";
import { useTheme } from "@/hooks/use-theme";

type SettingInputProps = {
  label: string;
  unit: string;
  defaultValue: string;
  onChangeText: (text: string) => void;
  // Shown in red under the row, e.g. "Enter a number".
  error?: string;
  // Draws a hairline above the row, to separate rows inside one card.
  divider?: boolean;
};

// One labelled number row; put several inside a Card.
export default function SettingInput({
  label,
  unit,
  defaultValue,
  onChangeText,
  error,
  divider,
}: SettingInputProps) {
  const theme = useTheme();

  return (
    <View
      style={[
        styles.wrap,
        divider && {
          borderTopWidth: StyleSheet.hairlineWidth,
          borderTopColor: theme.border,
        },
      ]}
    >
      <View style={styles.row}>
        <ThemedText type="small" style={styles.label}>
          {label}
        </ThemedText>
        {/* matchContents vertical: the Host takes the input's height, while
            the fixed width keeps every box in the card lined up. */}
        <ThemedHost matchContents={{ vertical: true }} style={styles.host}>
          <TextInput
            defaultValue={defaultValue}
            onChangeText={onChangeText}
            keyboardType="decimal-pad"
            placeholder="0.0"
            style={{
              backgroundColor: theme.background,
              borderRadius: Radius.small,
              paddingHorizontal: Spacing.three,
              paddingVertical: Spacing.two,
            }}
            textStyle={{ fontSize: 18, fontWeight: "700", color: theme.text }}
          />
        </ThemedHost>
        <ThemedText type="small" themeColor="textSecondary" style={styles.unit}>
          {unit}
        </ThemedText>
      </View>
      {error ? (
        <ThemedText type="caption" themeColor="danger">
          {error}
        </ThemedText>
      ) : null}
    </View>
  );
}

const styles = StyleSheet.create({
  wrap: {
    gap: Spacing.one,
    paddingVertical: Spacing.two,
  },
  row: {
    flexDirection: "row",
    alignItems: "center",
    gap: Spacing.two,
  },
  label: {
    flex: 1,
  },
  host: {
    width: 110,
  },
  // Fixed width so every input box lines up, whatever the unit's length.
  unit: {
    width: 44,
  },
});
