import type { IconName } from "@/components/icon-badge";
import type { ThemeColor } from "@/constants/theme";

// Each sensor's id doubles as its translation key, so t(id) is its name.
export type SensorId =
  | "temperatureIn"
  | "temperatureOut"
  | "flowRateIn"
  | "flowRateOut"
  | "acAirOut"
  | "batteryIn"
  | "batteryOut";

export type BatteryId = Extract<SensorId, "batteryIn" | "batteryOut">;

type SensorInfo = {
  unit: string;
  color: ThemeColor;
  icon: IconName;
  // Digits after the point, on the cards and on the graph's axis.
  decimals: number;
  // Smallest value range a graph shows. Without it a steady reading would be
  // stretched over the whole height and the axis would show the same number
  // four times (or noise of 0.01 °C would look like a big swing).
  graphMinSpan: number;
};

// One place that decides how each sensor looks, used by the dashboard
// cards and the graphs alike. Inlets share one color, outlets the other.
export const SENSORS: Record<SensorId, SensorInfo> = {
  temperatureIn: { unit: "°C", color: "sensorIn", icon: "thermometer", decimals: 1, graphMinSpan: 2 },
  temperatureOut: { unit: "°C", color: "sensorOut", icon: "thermometer", decimals: 1, graphMinSpan: 2 },
  // Flows to 0.01 L/min so a slow flow doesn't round to 0.
  flowRateIn: { unit: "L/min", color: "sensorIn", icon: "water-outline", decimals: 2, graphMinSpan: 0.5 },
  flowRateOut: { unit: "L/min", color: "sensorOut", icon: "water-outline", decimals: 2, graphMinSpan: 0.5 },
  // The Master's DS18B20: air coming out of the A/C (MASTER_AIR frame).
  acAirOut: { unit: "°C", color: "sensorAir", icon: "snowflake", decimals: 1, graphMinSpan: 2 },
  // Each slave's 4×AA pack, measured before the regulator (BATTERY frame 0x15).
  batteryIn: { unit: "V", color: "sensorIn", icon: "battery-medium", decimals: 2, graphMinSpan: 0.2 },
  batteryOut: { unit: "V", color: "sensorOut", icon: "battery-medium", decimals: 2, graphMinSpan: 0.2 },
};
