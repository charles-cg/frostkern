import { StyleSheet, View } from "react-native";

import Card from "@/components/card";
import IconBadge, { type IconName } from "@/components/icon-badge";
import { ThemedText } from "@/components/themed-text";
import { Spacing, type ThemeColor } from "@/constants/theme";
import { useSettings } from "@/context/settings";
import type { TranslationKey } from "@/i18n/translations";

export type EngineState = "normal" | "warning" | "overheat";

const STATE_CONFIG: Record<
  EngineState,
  { label: TranslationKey; color: ThemeColor; icon: IconName }
> = {
  normal: { label: "engineNormal", color: "success", icon: "shield-check-outline" },
  warning: { label: "engineWarning", color: "warning", icon: "alert-outline" },
  overheat: { label: "engineOverheat", color: "danger", icon: "fire" },
};

type EngineStateCardProps = {
  state: EngineState;
  detail?: string;
};

// The banner at the top of the dashboard, tinted with the state's color.
export default function EngineStateCard({
  state,
  detail,
}: EngineStateCardProps) {
  const { t } = useSettings();
  const { label, color, icon } = STATE_CONFIG[state];

  return (
    <Card tint={color} style={styles.card}>
      <IconBadge icon={icon} color={color} size={52} />
      <View style={styles.content}>
        <ThemedText type="eyebrow" themeColor={color}>
          {t("engineState")}
        </ThemedText>
        <ThemedText type="title">{t(label)}</ThemedText>
        {detail ? (
          <ThemedText type="small" themeColor="textSecondary">
            {detail}
          </ThemedText>
        ) : null}
      </View>
    </Card>
  );
}

const styles = StyleSheet.create({
  card: {
    flexDirection: "row",
    alignItems: "center",
    gap: Spacing.three,
    paddingVertical: Spacing.four,
  },
  content: {
    flex: 1,
    gap: Spacing.half,
  },
});
