#ifndef FK_FAN_PWM_H
#define FK_FAN_PWM_H
#include <stdint.h>
void fk_fan_pwm_Init(void);
void fk_fan_pwm_Set(uint8_t ac_percent, uint8_t radiator_percent);
#endif
