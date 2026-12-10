import { Platform } from "react-native";

export const Colors = {
  light: {
    text: "#0F1E28",
    background: "#EEF3F7",
    surface: "#FFFFFF",
    // Hairline card borders and dividers.
    border: "#DCE5EB",
    textSecondary: "#5E6E79",
    accent: "#1479B8",
    success: "#178A57",
    warning: "#D4651A",
    danger: "#B3245C",
    // Inlet readings use a frost blue; outlet readings a warm gold.
    sensorIn: "#1479B8",
    sensorOut: "#C38D12",
    // Air coming out of the A/C (Master DS18B20).
    sensorAir: "#6A55C8",
  },
  dark: {
    text: "#E9F2F7",
    background: "#0A1217",
    surface: "#131E25",
    border: "#22313A",
    textSecondary: "#8FA2AE",
    accent: "#6CCBF0",
    success: "#5BD69A",
    warning: "#FF9A52",
    danger: "#FF6B9A",
    sensorIn: "#6CCBF0",
    sensorOut: "#F2CB62",
    sensorAir: "#B3A5FF",
  },
} as const;

// "#RRGGBB" + opacity 0..1 -> "#RRGGBBAA", for tinted backgrounds and borders.
export function withAlpha(hex: string, opacity: number): string {
  const a = Math.round(Math.min(1, Math.max(0, opacity)) * 255);
  return `${hex}${a.toString(16).padStart(2, "0")}`;
}

export const Radius = {
  small: 10,
  card: 20,
  pill: 999,
} as const;

export type ThemeColor = keyof typeof Colors.light & keyof typeof Colors.dark;

export const Fonts = Platform.select({
  ios: {
    /** iOS `UIFontDescriptorSystemDesignDefault` */
    sans: "system-ui",
    /** iOS `UIFontDescriptorSystemDesignSerif` */
    serif: "ui-serif",
    /** iOS `UIFontDescriptorSystemDesignRounded` */
    rounded: "ui-rounded",
    /** iOS `UIFontDescriptorSystemDesignMonospaced` */
    mono: "ui-monospace",
  },
  default: {
    sans: "normal",
    serif: "serif",
    rounded: "normal",
    mono: "monospace",
  },
  web: {
    sans: "var(--font-display)",
    serif: "var(--font-serif)",
    rounded: "var(--font-rounded)",
    mono: "var(--font-mono)",
  },
});

export const Spacing = {
  half: 2,
  one: 4,
  two: 8,
  three: 16,
  four: 24,
  five: 32,
  six: 64,
} as const;

export const BottomTabInset = Platform.select({ ios: 50, android: 80 }) ?? 0;
export const MaxContentWidth = 800;
