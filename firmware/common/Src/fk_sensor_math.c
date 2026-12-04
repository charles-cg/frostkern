#include "fk_sensor_math.h"

#include "fk_config.h"

#include <math.h>

bool fk_ntc_centi_celsius(uint16_t raw, int16_t *centi)
{
    if (centi == 0 || raw == 0U || raw >= FK_ADC_MAX_RAW) {
        return false;
    }
    const float resistance = FK_NTC_R_FIXED_OHM * (float)raw / (float)(FK_ADC_MAX_RAW - raw);
    const float inverseKelvin = 1.0f / 298.15f + logf(resistance / FK_NTC_R25_OHM) / FK_NTC_BETA_K;
    const long value = lroundf((1.0f / inverseKelvin - 273.15f) * 100.0f);
    if (value < -4000L || value > 12500L) {
        return false;
    }
    *centi = (int16_t)value;
    return true;
}

int16_t fk_ntc_offset_centi(uint64_t ieee)
{
    if (ieee == FK_NTC_CAL_INLET_IEEE) {
        return FK_NTC_CAL_INLET_CENTI;
    }
    if (ieee == FK_NTC_CAL_OUTLET_IEEE) {
        return FK_NTC_CAL_OUTLET_CENTI;
    }
    return 0;
}

int16_t fk_iir_step(fk_iir_t *f, int16_t x)
{
    if (!f->primed) {
        f->y = (float)x;
        f->primed = true;
    } else {
        f->y += FK_NTC_IIR_ALPHA * ((float)x - f->y);
    }
    return (int16_t)lroundf(f->y);
}

uint16_t fk_battery_mv(uint16_t raw)
{
    if (raw > FK_ADC_MAX_RAW) {
        raw = FK_ADC_MAX_RAW;
    }
    const uint32_t adcMv = ((uint32_t)raw * FK_VDDA_MV + FK_ADC_MAX_RAW / 2U) / FK_ADC_MAX_RAW;
    return (uint16_t)((uint64_t)adcMv * (FK_BAT_DIVIDER_TOP_OHM + FK_BAT_DIVIDER_BOTTOM_OHM) /
                      FK_BAT_DIVIDER_BOTTOM_OHM);
}

uint8_t fk_battery_percent_4aa(uint16_t mv)
{
    static const struct {
        uint16_t mv;
        uint8_t pct;
    } curve[] = {
        {6320U, 100U}, {6000U, 80U}, {5600U, 55U}, {5200U, 30U},
        {4800U, 15U},  {4400U, 5U},  {4000U, 0U},
    };
    const unsigned n = sizeof curve / sizeof curve[0];
    if (mv >= curve[0].mv) {
        return 100U;
    }
    for (unsigned i = 1U; i < n; ++i) {
        if (mv >= curve[i].mv) {
            const uint32_t span = curve[i - 1U].mv - curve[i].mv;
            const uint32_t rise = curve[i - 1U].pct - curve[i].pct;
            return (uint8_t)(curve[i].pct + ((mv - curve[i].mv) * rise + span / 2U) / span);
        }
    }
    return 0U;
}

uint16_t fk_flow_centi_lpm(uint32_t pulses, uint32_t windowMs)
{
    if (windowMs == 0U) {
        return 0U;
    }
    /* Q = f / 11 = pulses × 1000 / (11 × ms) L/min; × 100 for 0.01 L/min. */
    const uint64_t num = (uint64_t)pulses * 100000U;
    const uint64_t den = (uint64_t)FK_FLOW_HZ_PER_LPM * windowMs;
    const uint64_t value = (num + den / 2U) / den;
    return value > UINT16_MAX ? UINT16_MAX : (uint16_t)value;
}
