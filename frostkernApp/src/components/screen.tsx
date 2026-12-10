import type { ReactNode } from "react";
import { Platform, ScrollView, StyleSheet, View } from "react-native";
import { useSafeAreaInsets } from "react-native-safe-area-context";

import { ThemedText } from "@/components/themed-text";
import { ThemedView } from "@/components/themed-view";
import { MaxContentWidth, Spacing } from "@/constants/theme";

type ScreenProps = {
  title: string;
  // Shown top-right, next to the title (e.g. the live status pill).
  accessory?: ReactNode;
  children: ReactNode;
};

// Every tab: scrolls, keeps clear of the notch and tab bar, big title on top.
export default function Screen({ title, accessory, children }: ScreenProps) {
  const insets = useSafeAreaInsets();

  return (
    <ThemedView style={styles.container}>
      <ScrollView
        // Tapping outside an input or dragging closes the keyboard.
        keyboardShouldPersistTaps="handled"
        keyboardDismissMode="on-drag"
        contentContainerStyle={[
          styles.content,
          {
            paddingTop: insets.top + Spacing.three,
            // On iOS the tab bar floats over the content, and inside Native
            // Tabs insets.bottom already includes its height. Android already
            // keeps content above its tab bar.
            paddingBottom:
              (Platform.OS === "ios" ? insets.bottom : 0) + Spacing.four,
          },
        ]}
      >
        <View style={styles.header}>
          <View style={styles.titles}>
            <ThemedText type="eyebrow" themeColor="accent">
              FrostKern
            </ThemedText>
            <ThemedText type="display">{title}</ThemedText>
          </View>
          {accessory}
        </View>
        {children}
      </ScrollView>
    </ThemedView>
  );
}

const styles = StyleSheet.create({
  container: {
    flex: 1,
  },
  content: {
    gap: Spacing.four,
    paddingHorizontal: Spacing.three,
    width: "100%",
    maxWidth: MaxContentWidth,
    alignSelf: "center",
  },
  header: {
    flexDirection: "row",
    alignItems: "flex-end",
    justifyContent: "space-between",
    gap: Spacing.two,
  },
  titles: {
    flexShrink: 1,
  },
});
