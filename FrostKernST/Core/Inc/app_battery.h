#ifndef FROSTKERN_APP_BATTERY_H
#define FROSTKERN_APP_BATTERY_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "app_types.h"

/* PA6 = ADC4 channel 3, second rank. Divider: VBAT--2M--PA6--1M--GND.
 * Calibrate VDDA with a meter; this is NOT the battery's nominal voltage. */
#ifndef APP_BATTERY_ADC_VREF_MV
#define APP_BATTERY_ADC_VREF_MV 3300U
#endif
#ifndef APP_BATTERY_SERIES_CELLS
#define APP_BATTERY_SERIES_CELLS 4U /* Four alkaline AA cells in series per Slave. */
#endif
#define APP_BATTERY_CELL_EMPTY_MV 900U
#define APP_BATTERY_CELL_FULL_MV 1600U
#define APP_BATTERY_ADC_MAX_RAW 4095U
#define APP_BATTERY_DIVIDER_TOP_OHM 2000000U
#define APP_BATTERY_DIVIDER_BOTTOM_OHM 1000000U
#define APP_ZB_BATTERY_CLUSTER_ID 0xFC11U
#define APP_ZB_BATTERY_ATTRIBUTE_ID 0x0000U
#define APP_ZB_BATTERY_UNKNOWN UINT32_MAX
#define APP_BATTERY_SAMPLE_MAX_AGE_MS 5000U

/* Engineering estimate, not a calibrated alkaline discharge/capacity model.
 * 0% is the configured 0.9 V/cell endpoint, not a hardware shutdown command. */
static inline uint8_t AppBattery_Percent(uint16_t millivolts)
{
    const uint32_t empty = APP_BATTERY_SERIES_CELLS * APP_BATTERY_CELL_EMPTY_MV;
    const uint32_t full = APP_BATTERY_SERIES_CELLS * APP_BATTERY_CELL_FULL_MV;
    if (full <= empty) { return APP_BATTERY_PERCENT_UNKNOWN; }
    if (millivolts <= empty) { return 0U; }
    if (millivolts >= full) { return 100U; }
    return (uint8_t)(((uint32_t)(millivolts - empty) * 100U +
                      (full - empty) / 2U) / (full - empty));
}

static inline bool AppBattery_FromRaw(uint32_t raw, uint16_t *millivolts)
{
    /* A saturated ADC cannot tell whether the actual pack is higher. */
    if (millivolts == NULL || raw >= APP_BATTERY_ADC_MAX_RAW) { return false; }
    const uint64_t denominator = (uint64_t)APP_BATTERY_ADC_MAX_RAW *
                                APP_BATTERY_DIVIDER_BOTTOM_OHM;
    const uint64_t numerator = (uint64_t)raw * APP_BATTERY_ADC_VREF_MV *
        (APP_BATTERY_DIVIDER_TOP_OHM + APP_BATTERY_DIVIDER_BOTTOM_OHM);
    const uint64_t value = (numerator + denominator / 2U) / denominator;
    if (value >= UINT16_MAX) { return false; }
    *millivolts = (uint16_t)value;
    return true;
}

/* Atomic custom ZCL uint32: bits 0..15 mV, 16..23 percent, 24..31 zero.
 * UINT32_MAX means no valid voltage; percent 255 means no capacity estimate. */
static inline bool AppBattery_Decode(uint32_t value, uint16_t *mv, uint8_t *percent)
{
    const uint8_t p = (uint8_t)(value >> 16U);
    if (mv == NULL || percent == NULL || (value >> 24U) != 0U ||
        (uint16_t)value == UINT16_MAX ||
        (p > 100U && p != APP_BATTERY_PERCENT_UNKNOWN)) { return false; }
    *mv = (uint16_t)value; *percent = p;
    return true;
}

static inline uint32_t AppBatteryReport_Value(const AppSample *sample, uint32_t now)
{
    if (sample == NULL || (sample->valid & APP_SAMPLE_VALID_BATTERY) == 0U ||
        (uint32_t)(now - sample->timestamp_ms) > APP_BATTERY_SAMPLE_MAX_AGE_MS ||
        sample->battery_mv == UINT16_MAX ||
        (sample->battery_percent > 100U &&
         sample->battery_percent != APP_BATTERY_PERCENT_UNKNOWN)) {
        return APP_ZB_BATTERY_UNKNOWN;
    }
    return (uint32_t)sample->battery_mv | ((uint32_t)sample->battery_percent << 16U);
}
#endif
