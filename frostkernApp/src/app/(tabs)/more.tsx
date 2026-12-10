import Constants from "expo-constants";
import { Image } from "expo-image";
import { StyleSheet, View } from "react-native";

import Screen from "@/components/screen";
import Section from "@/components/section";
import SettingPicker from "@/components/setting-picker";
import { ThemedText } from "@/components/themed-text";
import { Spacing } from "@/constants/theme";
import { useSettings, type ThemePreference } from "@/context/settings";
import { useTheme } from "@/hooks/use-theme";
import { LANGUAGE_NAMES, type Language } from "@/i18n/translations";

export default function More() {
  const { theme, setTheme, language, setLanguage, t } = useSettings();
  const colors = useTheme();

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
        {/* Logo with the snowflake cut out, tinted so it reads in light and dark. */}
        <Image
          source={require("@/assets/images/logo-mark.png")}
          style={styles.logo}
          tintColor={colors.text}
          contentFit="contain"
          accessibilityLabel="FrostKern"
        />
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
  logo: {
    width: 72,
    height: 72,
    marginBottom: Spacing.one,
  },
  bold: {
    fontWeight: "700",
  },
  center: {
    textAlign: "center",
  },
});
