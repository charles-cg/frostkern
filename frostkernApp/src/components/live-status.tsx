import Pill from "@/components/pill";
import type { ThemeColor } from "@/constants/theme";
import { useLiveData, type LiveStatus as Status } from "@/context/live-data";
import { useSettings } from "@/context/settings";
import type { TranslationKey } from "@/i18n/translations";

const STATUS_CONFIG: Record<Status, { label: TranslationKey; color: ThemeColor }> = {
  connecting: { label: "liveConnecting", color: "textSecondary" },
  live: { label: "liveOk", color: "success" },
  bridgeOffline: { label: "liveOffline", color: "warning" },
  error: { label: "liveErrorShort", color: "danger" },
};

// A small pill next to the title: is the data live, and how old is it?
export default function LiveStatus() {
  const { status, ageMs } = useLiveData();
  const { t } = useSettings();
  const { label, color } = STATUS_CONFIG[status];

  let text = t(label);
  if (status === "live" && ageMs !== null) {
    text += ` · ${Math.round(ageMs / 1000)} s`;
  }

  return <Pill label={text} color={color} dot />;
}
