import { useState } from "react";
import { StyleSheet, type LayoutChangeEvent } from "react-native";
import Svg, { Circle, Line, Path } from "react-native-svg";

import Card from "@/components/card";
import IconBadge from "@/components/icon-badge";
import { ThemedText } from "@/components/themed-text";
import { ThemedView } from "@/components/themed-view";
import { SENSORS, type SensorId } from "@/constants/sensors";
import { Spacing } from "@/constants/theme";
import { useSettings } from "@/context/settings";
import { useTheme } from "@/hooks/use-theme";

type LineGraphProps = {
  sensor: SensorId;
  // Oldest first; the newest point is drawn on the right.
  data: number[];
  // The live reading for the header, null = no valid reading right now.
  // Not data's last point: that one can be up to 5 s old, or missing.
  current: number | null;
  height?: number;
};

// Space inside the drawing so dots on the edges aren't cut off.
const INSET = 8;
const GRID_LINES = 4;
const Y_AXIS_WIDTH = 40;
// Half of the caption line height, so a label is centred on its grid line.
const LABEL_HALF_HEIGHT = 8;

export default function LineGraph({
  sensor,
  data,
  current,
  height = 180,
}: LineGraphProps) {
  const theme = useTheme();
  const { t } = useSettings();
  const { unit, color, icon, decimals, graphMinSpan } = SENSORS[sensor];
  const [width, setWidth] = useState(0);

  const onLayout = (event: LayoutChangeEvent) => {
    setWidth(event.nativeEvent.layout.width);
  };

  // Y range: the data's, widened around its middle to at least graphMinSpan.
  // A steady reading then sits mid-graph with distinct axis labels, instead
  // of tiny noise filling the whole height (or Infinity with no data).
  const dataMin = data.length > 0 ? Math.min(...data) : 0;
  const dataMax = data.length > 0 ? Math.max(...data) : 0;
  const span = Math.max(dataMax - dataMin, graphMinSpan);
  const middle = (dataMin + dataMax) / 2;
  const min = middle - span / 2;
  const max = middle + span / 2;
  const range = max - min;

  const stepX = data.length > 1 ? (width - INSET * 2) / (data.length - 1) : 0;
  const points = data.map((value, i) => ({
    x: INSET + i * stepX,
    y: INSET + (1 - (value - min) / range) * (height - INSET * 2),
  }));

  // One entry per horizontal grid line: where it sits and which value it marks.
  // i = 0 is the top line (max), the last one is the bottom line (min).
  const gridLines = Array.from({ length: GRID_LINES }, (_, i) => {
    const fraction = i / (GRID_LINES - 1);
    return {
      y: INSET + fraction * (height - INSET * 2),
      value: max - fraction * (max - min),
    };
  });

  const linePath = points
    .map((p, i) => `${i === 0 ? "M" : "L"} ${p.x} ${p.y}`)
    .join(" ");

  // The same line, closed down to the bottom: a soft fill under the curve.
  const bottom = height - INSET;
  const areaPath =
    points.length > 1
      ? `${linePath} L ${points[points.length - 1].x} ${bottom} L ${points[0].x} ${bottom} Z`
      : "";

  return (
    <Card style={styles.card}>
      <ThemedView type="surface" style={styles.header}>
        <IconBadge icon={icon} color={color} size={32} />
        <ThemedText type="eyebrow" themeColor="textSecondary" style={styles.name}>
          {t(sensor)}
        </ThemedText>
        <ThemedText type="subtitle">
          {current === null ? "—" : current.toFixed(decimals)}
          <ThemedText type="small" themeColor="textSecondary">
            {" "}
            {unit}
          </ThemedText>
        </ThemedText>
      </ThemedView>

      <ThemedView type="surface" style={styles.plotRow}>
        <ThemedView type="surface" style={[styles.yAxis, { height }]}>
          {data.length > 0 && gridLines.map(({ y, value }) => (
            <ThemedText
              key={y}
              type="caption"
              themeColor="textSecondary"
              style={[styles.yLabel, { top: y - LABEL_HALF_HEIGHT }]}
            >
              {value.toFixed(decimals)}
            </ThemedText>
          ))}
        </ThemedView>

        <ThemedView
          type="surface"
          style={[styles.plot, { height }]}
          onLayout={onLayout}
        >
          {width > 0 && data.length > 0 ? (
            <Svg width={width} height={height}>
              {gridLines.map(({ y }) => {
                return (
                  <Line
                    key={y}
                    x1={0}
                    x2={width}
                    y1={y}
                    y2={y}
                    stroke={theme.textSecondary}
                    strokeOpacity={0.2}
                    strokeWidth={1}
                  />
                );
              })}

              <Path d={areaPath} fill={theme[color]} fillOpacity={0.12} />

              <Path
                d={linePath}
                stroke={theme[color]}
                strokeWidth={2.5}
                strokeLinejoin="round"
                strokeLinecap="round"
                fill="none"
              />

              {points.map((p, i) => (
                <Circle
                  key={i}
                  cx={p.x}
                  cy={p.y}
                  r={i === points.length - 1 ? 5 : 3}
                  fill={theme[color]}
                />
              ))}
            </Svg>
          ) : null}
          {data.length === 0 ? (
            <ThemedText type="small" themeColor="textSecondary" style={styles.waiting}>
              {t("graphWaiting")}
            </ThemedText>
          ) : null}
        </ThemedView>
      </ThemedView>
    </Card>
  );
}

const styles = StyleSheet.create({
  card: {
    gap: Spacing.three,
  },
  header: {
    flexDirection: "row",
    alignItems: "center",
    gap: Spacing.two,
  },
  name: {
    flex: 1,
  },
  plotRow: {
    flexDirection: "row",
    gap: Spacing.two,
  },
  yAxis: {
    width: Y_AXIS_WIDTH,
  },
  yLabel: {
    position: "absolute",
    right: 0,
    textAlign: "right",
  },
  plot: {
    flex: 1,
    justifyContent: "center",
  },
  waiting: {
    textAlign: "center",
  },
});
