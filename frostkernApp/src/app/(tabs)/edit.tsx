import { Button } from "@expo/ui";
import { useState } from "react";
import { StyleSheet, View } from "react-native";

import Card from "@/components/card";
import IconBadge from "@/components/icon-badge";
import Pill from "@/components/pill";
import ProgressBar from "@/components/progress-bar";
import Screen from "@/components/screen";
import Section from "@/components/section";
import SettingInput from "@/components/setting-input";
import SettingSwitch from "@/components/setting-switch";
import { ThemedHost } from "@/components/themed-host";
import { ThemedText } from "@/components/themed-text";
import ThresholdBar from "@/components/threshold-bar";
import { Spacing, type ThemeColor } from "@/constants/theme";
import { useLiveData } from "@/context/live-data";
import { useSettings } from "@/context/settings";
import {
  DEFAULT_SETTINGS,
  FAN_TEMP_HIGHEST_C,
  FAN_TEMP_LOWEST_C,
  useDeviceConfig,
  type DeviceSettings,
  type SyncState,
} from "@/hooks/use-device-config";
import type { TranslationKey } from "@/i18n/translations";

const SYNC_TEXT: Record<
  SyncState,
  { label: TranslationKey; color: ThemeColor }
> = {
  loading: { label: "cfgLoading", color: "textSecondary" },
  sending: { label: "cfgSending", color: "textSecondary" },
  applied: { label: "cfgApplied", color: "success" },
  rejected: { label: "cfgRejected", color: "danger" },
  timeout: { label: "cfgTimeout", color: "warning" },
};

// FAN_STATUS reason codes (AppFanReason in app_fan_policy.h).
const RADIATOR_REASON: Record<number, TranslationKey> = {
  0: "radiatorDisabled",
  1: "radiatorCool",
  2: "radiatorRegulating",
  3: "radiatorNoInput",
  4: "radiatorBench",
};

// "30,5" (Spanish keyboards) and "30.5" both work. NaN if it isn't a number.
function parseNumber(text: string): number {
  const trimmed = text.trim().replace(",", ".");
  return trimmed === "" ? NaN : Number(trimmed);
}

type Field = "tOffC" | "tOnC" | "tFullC" | "minPct";
const FIELDS: { key: Field; label: TranslationKey; unit: string }[] = [
  { key: "tOffC", label: "tOff", unit: "°C" },
  { key: "tOnC", label: "tOn", unit: "°C" },
  { key: "tFullC", label: "tFull", unit: "°C" },
  { key: "minPct", label: "minPct", unit: "%" },
];

export default function Edit() {
  const { t } = useSettings();
  const { status: liveStatus } = useLiveData();
  const { config, master, syncState, rejectCode, error, save } =
    useDeviceConfig();

  // Saved values from Firebase, or the defaults before the first save.
  const saved: DeviceSettings = config ?? DEFAULT_SETTINGS;
  const loaded = config !== undefined;

  // What is typed in the boxes (null = untouched); sent with "Send".
  const [typed, setTyped] = useState<Partial<Record<Field, string>>>({});
  const [checked, setChecked] = useState(false);

  // Frontend only: the pump is always on and not controlled by the MCU.
  const [flowRate, setFlowRate] = useState("12.0");

  const values = Object.fromEntries(
    FIELDS.map(({ key }) => [
      key,
      parseNumber(typed[key] ?? String(saved[key])),
    ]),
  ) as Record<Field, number>;

  // Same checks as the master (AppFanConfig_Valid), so it never says no.
  const tempError = (v: number) =>
    !Number.isFinite(v)
      ? t("errNumber")
      : v < FAN_TEMP_LOWEST_C || v > FAN_TEMP_HIGHEST_C
        ? t("errRange")
            .replace("{min}", String(FAN_TEMP_LOWEST_C))
            .replace("{max}", String(FAN_TEMP_HIGHEST_C))
        : undefined;
  const errors: Partial<Record<Field, string>> = {
    tOffC: tempError(values.tOffC),
    tOnC: tempError(values.tOnC),
    tFullC: tempError(values.tFullC),
    minPct:
      Number.isInteger(values.minPct) &&
      values.minPct >= 1 &&
      values.minPct <= 100
        ? undefined
        : t("errPercent"),
  };
  if (!errors.tOffC && !errors.tOnC && values.tOffC >= values.tOnC) {
    errors.tOnC = t("errOnAboveOff");
  }
  if (!errors.tOnC && !errors.tFullC && values.tOnC >= values.tFullC) {
    errors.tFullC = t("errFullAboveOn");
  }
  const valid = Object.values(errors).every((e) => e === undefined);

  const sendThresholds = () => {
    setChecked(true); // Show errors only after the first try.
    if (!valid) return;
    void save({ ...saved, ...values });
  };

  // Switches send right away, with the thresholds that are already saved.
  // Not before they load, or it would overwrite them with the defaults.
  const setAc = (on: boolean) => {
    if (!loaded) return;
    void save({ ...saved, acOn: on });
  };

  let syncText: string;
  let syncColor: ThemeColor;
  if (error) {
    syncText = `${t("cfgSaveFailed")} (${error})`;
    syncColor = "danger";
  } else if (syncState === "sending" && liveStatus === "bridgeOffline") {
    syncText = t("cfgBridgeOffline");
    syncColor = "warning";
  } else {
    syncText = t(SYNC_TEXT[syncState].label).replace(
      "{code}",
      String(rejectCode),
    );
    syncColor = SYNC_TEXT[syncState].color;
  }

  const air =
    typeof master?.airC === "number"
      ? t("acAir").replace("{temp}", master.airC.toFixed(1))
      : t("acAirUnknown");
  const radiatorReason = RADIATOR_REASON[master?.radiatorReason ?? -1];
  const radiator =
    typeof master?.radiatorPct === "number"
      ? t("radiatorNow").replace("{pct}", String(master.radiatorPct)) +
        (radiatorReason ? ` · ${t(radiatorReason)}` : "")
      : undefined;

  const radiatorPct =
    typeof master?.radiatorPct === "number" ? master.radiatorPct : null;

  return (
    <Screen title={t("tabEdit")}>
      <Section title={t("acSection")}>
        <SettingSwitch
          label={t("acFan")}
          description={`${saved.acOn ? t("on") : t("off")} · ${air}`}
          icon="snowflake"
          iconColor="sensorAir"
          value={saved.acOn}
          onValueChange={setAc}
        />
      </Section>

      <Section title={t("radiatorFan")}>
        {/* Always AUTO, so no switch: just what the Master reports. */}
        <Card>
          <View style={styles.row}>
            <IconBadge icon="fan" color="accent" />
            <View style={styles.grow}>
              <ThemedText type="default" style={styles.bold}>
                {t("radiatorFan")}
              </ThemedText>
              <ThemedText type="caption" themeColor="textSecondary">
                {radiator ?? "—"}
              </ThemedText>
            </View>
            <Pill label={t("alwaysAuto")} color="accent" />
          </View>
          {radiatorPct !== null ? (
            <ProgressBar percent={radiatorPct} color="accent" />
          ) : null}
        </Card>
      </Section>

      <Section title={t("thresholds")}>
        <Card>
          <ThemedText type="caption" themeColor="textSecondary">
            {t("thresholdsHint")}
          </ThemedText>
          <ThresholdBar
            tOff={values.tOffC}
            tOn={values.tOnC}
            tFull={values.tFullC}
            minPct={values.minPct}
          />
          {/* The inputs only read defaultValue when they mount, so they
              appear once the saved values have arrived from Firebase. */}
          {loaded
            ? FIELDS.map(({ key, label, unit }, i) => (
                <SettingInput
                  key={key}
                  label={t(label)}
                  unit={unit}
                  defaultValue={String(saved[key])}
                  onChangeText={(text) =>
                    setTyped((prev) => ({ ...prev, [key]: text }))
                  }
                  error={checked ? errors[key] : undefined}
                  divider={i > 0}
                />
              ))
            : null}
          <View style={styles.send}>
            <ThemedHost matchContents>
              <Button
                label={t("sendThresholds")}
                onPress={sendThresholds}
                disabled={!loaded}
              />
            </ThemedHost>
            <Pill label={syncText} color={syncColor} dot />
          </View>
        </Card>
      </Section>

      <Section title={t("pump")}>
        <Card>
          <ThemedText type="caption" themeColor="textSecondary">
            {t("pumpHint")}
          </ThemedText>
          <SettingInput
            label={t("pumpFlowRate")}
            unit="L/min"
            defaultValue={flowRate}
            onChangeText={setFlowRate}
          />
        </Card>
      </Section>
    </Screen>
  );
}

const styles = StyleSheet.create({
  row: {
    flexDirection: "row",
    alignItems: "center",
    gap: Spacing.three,
  },
  grow: {
    flex: 1,
    gap: Spacing.half,
  },
  bold: {
    fontWeight: "600",
  },
  send: {
    gap: Spacing.two,
    alignItems: "flex-start",
    paddingTop: Spacing.two,
  },
});
