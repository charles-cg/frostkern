#ifndef FK_ADC_H
#define FK_ADC_H

/* ADC4, both nodes: PA5 = NTC divider (ADC4_IN4), PA6 = battery divider
 * (ADC4_IN3). Polled, one scan of both channels per call. Same settings as
 * FrostKernST MX_ADC4_Init, which works on this board. */

#include <stdbool.h>
#include <stdint.h>

bool fk_adc_init(void);

/* ntc or battery may be NULL. False on an ADC error. */
bool fk_adc_read(uint16_t *ntc, uint16_t *battery);

#endif /* FK_ADC_H */
