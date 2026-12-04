#include "fk_adc.h"

#include "main.h"

/* ADC4 and LPTIM1 are not enabled in the .ioc yet: CMakeLists.txt defines
 * HAL_ADC_MODULE_ENABLED / HAL_LPTIM_MODULE_ENABLED and adds the HAL sources.
 * Clock and pins are set here, not in a HAL_ADC_MspInit, so a later CubeMX
 * regeneration with ADC4 enabled does not give two definitions. */

static ADC_HandleTypeDef hadc4;

bool fk_adc_init(void)
{
    RCC_PeriphCLKInitTypeDef clk = {0};
    clk.PeriphClockSelection = RCC_PERIPHCLK_ADC;
    clk.AdcClockSelection = RCC_ADCCLKSOURCE_HCLK;
    if (HAL_RCCEx_PeriphCLKConfig(&clk) != HAL_OK) {
        return false;
    }
    __HAL_RCC_ADC4_CLK_ENABLE();
    __HAL_RCC_GPIOA_CLK_ENABLE();

    GPIO_InitTypeDef gpio = {0};
    gpio.Pin = GPIO_PIN_5 | GPIO_PIN_6;
    gpio.Mode = GPIO_MODE_ANALOG;
    gpio.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOA, &gpio);

    hadc4.Instance = ADC4;
    hadc4.Init.ClockPrescaler = ADC_CLOCK_ASYNC_DIV4;
    hadc4.Init.Resolution = ADC_RESOLUTION_12B;
    hadc4.Init.DataAlign = ADC_DATAALIGN_RIGHT;
    hadc4.Init.ScanConvMode = ADC_SCAN_ENABLE;
    hadc4.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
    hadc4.Init.LowPowerAutoPowerOff = DISABLE;
    hadc4.Init.LowPowerAutonomousDPD = ADC_LP_AUTONOMOUS_DPD_DISABLE;
    hadc4.Init.LowPowerAutoWait = ENABLE; /* Ximena's SensorTask sets this too. */
    hadc4.Init.ContinuousConvMode = DISABLE;
    hadc4.Init.NbrOfConversion = 2;
    hadc4.Init.DiscontinuousConvMode = DISABLE;
    hadc4.Init.ExternalTrigConv = ADC_SOFTWARE_START;
    hadc4.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
    hadc4.Init.DMAContinuousRequests = DISABLE;
    hadc4.Init.TriggerFrequencyMode = ADC_TRIGGER_FREQ_LOW;
    hadc4.Init.Overrun = ADC_OVR_DATA_PRESERVED;
    /* Longest sample time: the battery divider is 3 MΩ / 667 kΩ source. */
    hadc4.Init.SamplingTimeCommon1 = ADC_SAMPLETIME_814CYCLES_5;
    hadc4.Init.SamplingTimeCommon2 = ADC_SAMPLETIME_1CYCLE_5;
    hadc4.Init.OversamplingMode = DISABLE;
    if (HAL_ADC_Init(&hadc4) != HAL_OK) {
        return false;
    }

    ADC_ChannelConfTypeDef ch = {0};
    ch.Channel = ADC_CHANNEL_4; /* PA5 NTC */
    ch.Rank = ADC_REGULAR_RANK_1;
    ch.SamplingTime = ADC_SAMPLINGTIME_COMMON_1;
    if (HAL_ADC_ConfigChannel(&hadc4, &ch) != HAL_OK) {
        return false;
    }
    ch.Channel = ADC_CHANNEL_3; /* PA6 battery */
    ch.Rank = ADC_REGULAR_RANK_2;
    if (HAL_ADC_ConfigChannel(&hadc4, &ch) != HAL_OK) {
        return false;
    }
    return HAL_ADCEx_Calibration_Start(&hadc4) == HAL_OK;
}

bool fk_adc_read(uint16_t *ntc, uint16_t *battery)
{
    if (HAL_ADC_Start(&hadc4) != HAL_OK) {
        return false;
    }
    HAL_StatusTypeDef status = HAL_ADC_PollForConversion(&hadc4, 10U);
    if (status == HAL_OK) {
        uint32_t first = HAL_ADC_GetValue(&hadc4);
        status = HAL_ADC_PollForConversion(&hadc4, 10U);
        if (status == HAL_OK) {
            uint32_t second = HAL_ADC_GetValue(&hadc4);
            if (ntc != NULL) {
                *ntc = (uint16_t)first;
            }
            if (battery != NULL) {
                *battery = (uint16_t)second;
            }
        }
    }
    /* Stop also disables ADC4 until the next read. */
    HAL_StatusTypeDef stop = HAL_ADC_Stop(&hadc4);
    return status == HAL_OK && stop == HAL_OK;
}
