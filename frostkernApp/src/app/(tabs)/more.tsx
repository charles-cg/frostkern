import Constants from "expo-constants";
import { StyleSheet, View } from "react-native";

import IconBadge from "@/components/icon-badge";
import Screen from "@/components/screen";
import Section from "@/components/section";
import SettingPicker from "@/components/setting-picker";
import { ThemedText } from "@/components/themed-text";
import { Spacing } from "@/constants/theme";
import { useSettings, type ThemePreference } from "@/context/settings";
import { LANGUAGE_NAMES, type Language } from "@/i18n/translations";

export default function More() {
  const { theme, setTheme, language, setLanguage, t } = useSettings();

  const themeOptions: { label: string; value: ThemePreference }[] = [
    { label: t("themeSystem"), value: "system" },
    { label: t("themeLight"), value: "light" },
    { label: t("themeDark"), value: "dark" },
  ];

  const languageOptions = (Object.keys(LANGUAGE_NAMES) as Language[]).map(
    (code) => ({ label: LANGUAGE_NAMES[code], value: code }),
  );

  return (
    <Screen title={t("tabMore")}>
      <Section title={t("preferences")}>
        <SettingPicker
          label={t("appearance")}
          icon="palette-outline"
          options={themeOptions}
          value={theme}
          onValueChange={setTheme}
        />
        <SettingPicker
          label={t("language")}
          icon="translate"
          options={languageOptions}
          value={language}
          onValueChange={setLanguage}
        />
      </Section>

      <View style={styles.about}>
        <IconBadge icon="snowflake" color="accent" size={44} />
        <ThemedText type="default" style={styles.bold}>
          FrostKern {Constants.expoConfig?.version ?? ""}
        </ThemedText>
        <ThemedText type="caption" themeColor="textSecondary" style={styles.center}>
          {t("about")}
        </ThemedText>
      </View>
    </Screen>
  );
}

const styles = StyleSheet.create({
  about: {
    alignItems: "center",
    gap: Spacing.one,
    paddingTop: Spacing.four,
  },
  bold: {
    fontWeight: "700",
  },
  center: {
    textAlign: "center",
  },
});
