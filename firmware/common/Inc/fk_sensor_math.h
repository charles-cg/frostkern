#ifndef FK_SENSOR_MATH_H
#define FK_SENSOR_MATH_H

/* Pure conversions, no HAL: tested on the host (common/test). */

#include <stdbool.h>
#include <stdint.h>

#define FK_ADC_MAX_RAW 4095U /* 12-bit ADC4 */
#define FK_VDDA_MV 3300U     /* ADC reference: the board's 3.3 V rail */

/* NTC: 50 kΩ at 25 °C, beta 3950, on the GND side of the divider.
 * 22 kΩ fixed resistor from NTC_BIAS (PB15) to the ADC pin. Same values as
 * FrostKernST sensor_task.c, which reads correct temperatures on the rig. */
#define FK_NTC_R_FIXED_OHM 22000.0f
#define FK_NTC_R25_OHM 50000.0f
#define FK_NTC_BETA_K 3950.0f

/* Battery divider: 2 MΩ top, 1 MΩ bottom, so Vbat = Vadc × 3 (max 9.9 V). */
#define FK_BAT_DIVIDER_TOP_OHM 2000000U
#define FK_BAT_DIVIDER_BOTTOM_OHM 1000000U

/* YF-B7: f (Hz) = 11 × Q (L/min). */
#define FK_FLOW_HZ_PER_LPM 11U

/* False when raw is at either end (open or shorted NTC) or the result is
 * outside -40..125 °C. */
bool fk_ntc_centi_celsius(uint16_t raw, int16_t *centi);

/* Battery voltage in mV from the ADC reading of the divider midpoint. */
uint16_t fk_battery_mv(uint16_t raw);

/* State of charge (0..100) of 4 alkaline AA in series, from pack mV.
 * Rough light-load curve, linear between points (per cell): 1.58 V = 100 %,
 * 1.50 = 80, 1.40 = 55, 1.30 = 30, 1.20 = 15, 1.10 = 5, 1.00 V = 0 %. */
uint8_t fk_battery_percent_4aa(uint16_t mv);

/* Flow in 0.01 L/min from pulses counted over windowMs. 0 if windowMs is 0.
 * Saturates at 655.35 L/min. */
uint16_t fk_flow_centi_lpm(uint32_t pulses, uint32_t windowMs);

#endif /* FK_SENSOR_MATH_H */
