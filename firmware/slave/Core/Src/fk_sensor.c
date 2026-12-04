/* Slave SensorTask: loop temperature (NTC), flow (YF-B7) and battery voltage,
 * with the 5 V boost and the YF-B7 behind their load switches.
 * freertos-plan.md §7 (low power) and §10 (fail-safe). */

#include "fk_sensor.h"

#include <stdlib.h>
#include <string.h>

#include "FreeRTOS.h"
#include "task.h"

#include "fk_adc.h"
#include "fk_config.h"
#include "fk_sensor_math.h"
#include "fk_types.h"
#include "log_module.h"
#include "main.h"

/* PB15 drives the 22 kΩ NTC divider only while sampling. Not in the .ioc yet. */
#define NTC_BIAS_PIN GPIO_PIN_15
#define NTC_BIAS_PORT GPIOB

static LPTIM_HandleTypeDef hlptim1;
static fk_iir_t ntcFilter; /* NTC temperature, 0.01 °C. */

static bool flowPowered;
static uint16_t lastCount;
static TickType_t lastCountTick;

static uint32_t NowMs(void)
{
    return (uint32_t)xTaskGetTickCount() * portTICK_PERIOD_MS;
}

/* LPTIM1 counts YF-B7 pulses on PA0 (LPTIM1_IN1). Kernel clock is the LSE,
 * so it keeps counting in Stop 1. Same settings as FrostKernST. */
static bool FlowCounterInit(void)
{
    RCC_PeriphCLKInitTypeDef clk = {0};
    clk.PeriphClockSelection = RCC_PERIPHCLK_LPTIM1;
    clk.Lptim1ClockSelection = RCC_LPTIM1CLKSOURCE_LSE;
    if (HAL_RCCEx_PeriphCLKConfig(&clk) != HAL_OK) {
        return false;
    }
    __HAL_RCC_LPTIM1_CLK_ENABLE();
    __HAL_RCC_GPIOA_CLK_ENABLE();

    GPIO_InitTypeDef gpio = {0};
    gpio.Pin = GPIO_PIN_0;
    gpio.Mode = GPIO_MODE_AF_PP;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    gpio.Alternate = GPIO_AF0_LPTIM1;
    HAL_GPIO_Init(GPIOA, &gpio);

    hlptim1.Instance = LPTIM1;
    hlptim1.Init.Clock.Source = LPTIM_CLOCKSOURCE_APBCLOCK_LPOSC;
    hlptim1.Init.Clock.Prescaler = LPTIM_PRESCALER_DIV1;
    hlptim1.Init.UltraLowPowerClock.Polarity = LPTIM_CLOCKPOLARITY_RISING;
    hlptim1.Init.UltraLowPowerClock.SampleTime = LPTIM_CLOCKSAMPLETIME_DIRECTTRANSITION;
    hlptim1.Init.Trigger.Source = LPTIM_TRIGSOURCE_SOFTWARE;
    hlptim1.Init.Period = 65535;
    hlptim1.Init.UpdateMode = LPTIM_UPDATE_IMMEDIATE;
    hlptim1.Init.CounterSource = LPTIM_COUNTERSOURCE_EXTERNAL;
    hlptim1.Init.Input1Source = LPTIM_INPUT1SOURCE_GPIO;
    hlptim1.Init.Input2Source = LPTIM_INPUT2SOURCE_GPIO;
    hlptim1.Init.RepetitionCounter = 0;
    if (HAL_LPTIM_Init(&hlptim1) != HAL_OK) {
        return false;
    }
    return HAL_LPTIM_Counter_Start(&hlptim1) == HAL_OK;
}

/* The counter is asynchronous to the CPU: read until two reads agree. */
static uint16_t ReadCount(void)
{
    uint32_t a, b;
    do {
        a = HAL_LPTIM_ReadCounter(&hlptim1);
        b = HAL_LPTIM_ReadCounter(&hlptim1);
    } while (a != b);
    return (uint16_t)b;
}

/* BOOST_EN first (the YF-B7 needs 5 V), then the YF-B7 switch. */
static void FlowPower(bool on)
{
    if (on && !flowPowered) {
        HAL_GPIO_WritePin(BOOST_EN_GPIO_Port, BOOST_EN_Pin, GPIO_PIN_SET);
        vTaskDelay(pdMS_TO_TICKS(FK_BOOST_SETTLE_MS));
        HAL_GPIO_WritePin(YFB7_EN_GPIO_Port, YFB7_EN_Pin, GPIO_PIN_SET);
        vTaskDelay(pdMS_TO_TICKS(FK_YFB7_SETTLE_MS));
        flowPowered = true;
        lastCount = ReadCount(); /* Pulses while unpowered don't count. */
        lastCountTick = xTaskGetTickCount();
    } else if (!on && flowPowered) {
        HAL_GPIO_WritePin(YFB7_EN_GPIO_Port, YFB7_EN_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(BOOST_EN_GPIO_Port, BOOST_EN_Pin, GPIO_PIN_RESET);
        flowPowered = false;
    }
}

/* Flow since the previous call (or since power-on). False if unpowered. */
static bool FlowTake(uint16_t *centiLpm)
{
    if (!flowPowered) {
        return false;
    }
    const uint16_t count = ReadCount();
    const TickType_t now = xTaskGetTickCount();
    const uint32_t ms = (uint32_t)(now - lastCountTick) * portTICK_PERIOD_MS;
    const uint16_t pulses = (uint16_t)(count - lastCount);
    lastCount = count;
    lastCountTick = now;
    if (ms == 0U) {
        return false;
    }
    *centiLpm = fk_flow_centi_lpm(pulses, ms);
    return true;
}

/* NTC bias on only for the conversion. Battery is read in the same scan. */
static bool ReadAnalog(uint16_t *ntc, uint16_t *battery)
{
    HAL_GPIO_WritePin(NTC_BIAS_PORT, NTC_BIAS_PIN, GPIO_PIN_SET);
    vTaskDelay(pdMS_TO_TICKS(FK_NTC_SETTLE_MS));
    const bool ok = fk_adc_read(ntc, battery);
    HAL_GPIO_WritePin(NTC_BIAS_PORT, NTC_BIAS_PIN, GPIO_PIN_RESET);
    return ok;
}

static bool ShouldReport(const fk_link_report_t *now, const fk_link_report_t *last,
                         bool sentBefore, uint32_t sinceMs)
{
    if (!sentBefore || sinceMs >= FK_REPORT_MAX_MS) {
        return true;
    }
    if (now->faults != last->faults || now->mode != last->mode || now->flags != last->flags) {
        return true;
    }
    if (abs(now->tempCentiC - last->tempCentiC) >= FK_REPORT_DELTA_CENTI) {
        return true;
    }
    return abs((int)now->flowCentiLpm - (int)last->flowCentiLpm) >= (int)FK_REPORT_DELTA_FLOW;
}

static void SensorTask(void *argument)
{
    (void)argument;

    if (!fk_adc_init()) {
        LOG_ERROR_APP("Sensor: ADC4 init failed");
    }
    const bool counterOk = FlowCounterInit();
    if (!counterOk) {
        LOG_ERROR_APP("Sensor: LPTIM1 init failed, no flow readings");
    }

    fk_mode_t mode = FK_MODE_IDLE;
    uint16_t faults = 0U;
    bool haveFlow = false;
    uint16_t flowCenti = 0U;
    uint32_t flowWindowAt = 0U;
    bool flowWindowDone = false;
    uint32_t zeroFlowSince = 0U;
    bool zeroFlow = false;
    fk_link_report_t last;
    memset(&last, 0, sizeof last);
    bool sentBefore = false;
    uint32_t sentAt = 0U;
    uint8_t sequence = 0U;
    bool calKnown = false;
    int16_t calCenti = 0;

    for (;;) {
        const uint32_t start = NowMs();

        /* Per-board NTC offset, picked by our IEEE once the stack exists.
         * The filter restarts so it doesn't average uncorrected readings. */
        uint64_t ownIeee;
        if (!calKnown && fk_zb_own_ieee(&ownIeee)) {
            calCenti = fk_ntc_offset_centi(ownIeee);
            calKnown = true;
            ntcFilter.primed = false;
            LOG_INFO_APP("Sensor: NTC offset %d cC", (int)calCenti);
        }

        /* Flow. Active: sensor stays powered, the reading covers the time
         * since the previous sample. Idle: a short window every 5 min. */
        if (counterOk) {
            if (mode == FK_MODE_ACTIVE) {
                FlowPower(true);
                haveFlow = FlowTake(&flowCenti) || haveFlow;
            } else if (!flowWindowDone || (uint32_t)(start - flowWindowAt) >= FK_FLOW_IDLE_EVERY_MS) {
                FlowPower(true);
                vTaskDelay(pdMS_TO_TICKS(FK_FLOW_WINDOW_MS));
                haveFlow = FlowTake(&flowCenti);
                FlowPower(false);
                flowWindowAt = start;
                flowWindowDone = true;
            }
        }

        uint16_t ntcRaw = 0U, batRaw = 0U;
        const bool adcOk = ReadAnalog(&ntcRaw, &batRaw);
        int16_t tempCenti = 0;
        const bool tempOk = adcOk && fk_ntc_centi_celsius(ntcRaw, &tempCenti);
        const int16_t measuredCenti = tempCenti;
        if (tempOk) {
            /* Calibration offset first, then the IIR as in FrostKernST;
             * everything below (faults, mode, report) uses the result. */
            tempCenti = fk_iir_step(&ntcFilter, (int16_t)(tempCenti + calCenti));
        }
        const uint16_t batteryMv = adcOk ? fk_battery_mv(batRaw) : 0U;

        /* Faults (§10). */
        faults = tempOk ? (uint16_t)(faults & ~FK_FAULT_NTC) : (uint16_t)(faults | FK_FAULT_NTC);
        if (tempOk && tempCenti >= FK_OVERTEMP_CENTI) {
            faults |= FK_FAULT_OVERTEMP;
        } else if (tempOk && tempCenti < FK_OVERTEMP_CENTI - FK_OVERTEMP_HYST_CENTI) {
            faults &= (uint16_t)~FK_FAULT_OVERTEMP;
        }
        if (mode == FK_MODE_ACTIVE && flowPowered && haveFlow && flowCenti == 0U) {
            if (!zeroFlow) {
                zeroFlow = true;
                zeroFlowSince = start;
            } else if ((uint32_t)(start - zeroFlowSince) >= FK_NO_FLOW_MS) {
                faults |= FK_FAULT_NO_FLOW;
            }
        } else if (flowCenti != 0U || mode != FK_MODE_ACTIVE) {
            zeroFlow = false;
            faults &= (uint16_t)~FK_FAULT_NO_FLOW;
        }

        /* Mode. A broken NTC keeps the node Active: flow stays watched. */
        const fk_mode_t before = mode;
        if (!tempOk || tempCenti >= FK_ACTIVE_ENTER_CENTI || faults != 0U) {
            mode = FK_MODE_ACTIVE;
        } else if (tempCenti < FK_ACTIVE_EXIT_CENTI) {
            mode = FK_MODE_IDLE;
        }
        if (mode != before) {
            LOG_INFO_APP("Sensor: mode %s", mode == FK_MODE_ACTIVE ? "ACTIVE" : "IDLE");
            if (mode == FK_MODE_IDLE) {
                FlowPower(false);
                flowWindowAt = start; /* Last reading is fresh: next window in 5 min. */
            }
        }

        fk_link_report_t report = {
            .flags = (uint8_t)((tempOk ? FK_LINK_TEMP_VALID : 0U) |
                               (haveFlow ? FK_LINK_FLOW_VALID : 0U) |
                               (adcOk ? FK_LINK_BAT_VALID : 0U)),
            .tempCentiC = tempOk ? tempCenti : 0,
            .flowCentiLpm = haveFlow ? flowCenti : 0U,
            .batteryMv = batteryMv,
            .faults = faults,
            .mode = (uint8_t)mode,
        };

        LOG_INFO_APP("Sensor: T=%d cC (measured %d, raw %u) flow=%u cL/min bat=%u mV faults=0x%02X",
                     (int)report.tempCentiC, (int)measuredCenti, (unsigned)ntcRaw,
                     (unsigned)report.flowCentiLpm,
                     (unsigned)batteryMv, (unsigned)faults);

        const bool urgent = report.faults != last.faults;
        if (ShouldReport(&report, &last, sentBefore, (uint32_t)(start - sentAt)) || urgent) {
            report.sequence = sequence;
            if (fk_zb_send_report(&report)) {
                ++sequence;
                last = report;
                sentBefore = true;
                sentAt = start;
            }
        }

        const uint32_t period = mode == FK_MODE_ACTIVE ? FK_SAMPLE_ACTIVE_MS : FK_SAMPLE_IDLE_MS;
        const uint32_t spent = NowMs() - start;
        vTaskDelay(pdMS_TO_TICKS(spent < period ? period - spent : 1U));
    }
}

void fk_sensor_start(void)
{
    /* NTC_BIAS (PB15) output, low. */
    __HAL_RCC_GPIOB_CLK_ENABLE();
    HAL_GPIO_WritePin(NTC_BIAS_PORT, NTC_BIAS_PIN, GPIO_PIN_RESET);
    GPIO_InitTypeDef gpio = {0};
    gpio.Pin = NTC_BIAS_PIN;
    gpio.Mode = GPIO_MODE_OUTPUT_PP;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(NTC_BIAS_PORT, &gpio);

    if (xTaskCreate(SensorTask, "SensorTask", FK_SENSOR_TASK_STACK_BYTES / sizeof(StackType_t),
                    NULL, FK_SENSOR_TASK_PRIO, NULL) != pdPASS) {
        Error_Handler();
    }
}
