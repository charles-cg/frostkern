/* Master control: slave table, fans, A/C air DS18B20, Master battery.
 * Fan command handling and AUTO evaluation are ported from FrostKernST
 * app_master_control.c, so the ESP32 and the app see the same behaviour. */

#include "fk_master.h"

#include <string.h>

#include "FreeRTOS.h"
#include "queue.h"
#include "semphr.h"
#include "task.h"

#include "app_uart_protocol.h"
#include "ds18b20.h"
#include "fk_adc.h"
#include "fk_config.h"
#include "fk_fan_pwm.h"
#include "fk_sensor_math.h"
#include "log_module.h"
#include "main.h"

typedef struct {
    uint8_t type, enabled, percent, bench_mode;
    AppFanConfig config;
} MasterCommand;

static QueueHandle_t commands;
static SemaphoreHandle_t lock;       /* state */
static SemaphoreHandle_t slaveLock;  /* slaves[] */
static fk_master_snapshot_t state;
static fk_slave_t slaves[FK_MAX_SLAVES];
static uint8_t nextNodeId = 1U;
static volatile bool networkStarted;
static uint32_t benchAt;
static uint8_t benchPercent;

uint32_t fk_now_ms(void)
{
    return (uint32_t)xTaskGetTickCount() * portTICK_PERIOD_MS;
}

static uint64_t ReadIeeeBe(const uint8_t *p)
{
    uint64_t v = 0U;
    for (unsigned i = 0U; i < 8U; ++i) {
        v = (v << 8U) | p[i];
    }
    return v;
}

static int16_t Read16(const uint8_t *p)
{
    return (int16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8U));
}

/* ---------- Slaves ---------- */

void fk_master_set_network(bool started)
{
    networkStarted = started;
}

bool fk_master_network_started(void)
{
    return networkStarted;
}

void fk_master_on_report(const fk_link_report_t *r)
{
    if (r == NULL || slaveLock == NULL || xSemaphoreTake(slaveLock, pdMS_TO_TICKS(5U)) != pdTRUE) {
        return;
    }
    const uint32_t now = fk_now_ms();
    fk_slave_t *slot = NULL;
    for (unsigned i = 0U; i < FK_MAX_SLAVES && slot == NULL; ++i) {
        if (slaves[i].used && slaves[i].last.ieee == r->ieee) {
            slot = &slaves[i];
        }
    }
    if (slot == NULL) {
        /* New IEEE: a free slot, else the one silent the longest. */
        slot = &slaves[0];
        for (unsigned i = 0U; i < FK_MAX_SLAVES; ++i) {
            if (!slaves[i].used) {
                slot = &slaves[i];
                break;
            }
            if ((uint32_t)(now - slaves[i].reportAtMs) > (uint32_t)(now - slot->reportAtMs)) {
                slot = &slaves[i];
            }
        }
        memset(slot, 0, sizeof *slot);
        slot->used = true;
        slot->nodeId = nextNodeId++;
    }
    slot->last = *r;
    slot->reportAtMs = now;
    slot->reports++;
    xSemaphoreGive(slaveLock);
}

bool fk_master_slave(unsigned index, fk_slave_t *out)
{
    if (index >= FK_MAX_SLAVES || out == NULL || slaveLock == NULL ||
        xSemaphoreTake(slaveLock, pdMS_TO_TICKS(20U)) != pdTRUE) {
        return false;
    }
    *out = slaves[index];
    xSemaphoreGive(slaveLock);
    return out->used;
}

/* ---------- Commands from the ESP32 ---------- */

uint8_t fk_master_queue_command(uint8_t type, const uint8_t *p, uint8_t length)
{
    MasterCommand c = {0};
    c.type = type;
    if (p == NULL) {
        return APP_UART_ERR_LENGTH;
    }
    if (type == APP_UART_SET_AC_FAN) {
        if (length != 2U) {
            return APP_UART_ERR_LENGTH;
        }
        if (p[0] > 1U || p[1] > 100U) {
            return APP_UART_ERR_VALUE;
        }
        c.enabled = p[0];
        c.percent = p[1];
    } else if (type == APP_UART_SET_AUTO_FAN) {
        if (length != 16U) {
            return APP_UART_ERR_LENGTH;
        }
        if (p[0] > 1U) {
            return APP_UART_ERR_VALUE;
        }
        c.config.enabled = p[0] != 0U;
        c.config.target_ieee = ReadIeeeBe(p + 1);
        c.config.off_centi = Read16(p + 9);
        c.config.on_centi = Read16(p + 11);
        c.config.full_centi = Read16(p + 13);
        c.config.minimum_percent = p[15];
        if (c.config.enabled && !AppFanConfig_Valid(&c.config)) {
            return APP_UART_ERR_VALUE;
        }
    } else if (type == APP_UART_FAN_BENCH) {
        if (length != 2U) {
            return APP_UART_ERR_LENGTH;
        }
        if (p[0] > 1U || p[1] > 100U) {
            return APP_UART_ERR_VALUE;
        }
        c.bench_mode = p[0];
        c.percent = p[1];
    } else {
        return APP_UART_ERR_UNSUPPORTED;
    }
    if (commands == NULL) {
        return APP_UART_ERR_NOT_READY;
    }
    return xQueueSend(commands, &c, 0U) == pdPASS ? APP_UART_OK_QUEUED : APP_UART_ERR_QUEUE_FULL;
}

bool fk_master_read(fk_master_snapshot_t *out)
{
    if (out == NULL || lock == NULL || xSemaphoreTake(lock, pdMS_TO_TICKS(20U)) != pdTRUE) {
        return false;
    }
    *out = state;
    xSemaphoreGive(lock);
    return true;
}

/* ---------- Control ---------- */

/* The radiator input is picked by IEEE (default FC18), never by slot. */
static void FindInput(fk_master_snapshot_t *s, uint32_t now, bool *valid)
{
    *valid = false;
    s->input_age_ms = UINT32_MAX;
    s->input_centi = 0;
    for (unsigned i = 0U; i < FK_MAX_SLAVES; ++i) {
        fk_slave_t peer;
        if (!fk_master_slave(i, &peer) || peer.last.ieee != s->automatic.target_ieee) {
            continue;
        }
        s->input_age_ms = now - peer.reportAtMs;
        s->input_centi = peer.last.tempCentiC;
        *valid = (peer.last.flags & FK_LINK_TEMP_VALID) != 0U && networkStarted;
        break;
    }
}

static void Step(uint32_t now)
{
    MasterCommand c;
    if (xSemaphoreTake(lock, pdMS_TO_TICKS(20U)) != pdTRUE) {
        return;
    }
    while (xQueueReceive(commands, &c, 0U) == pdPASS) {
        if (c.type == APP_UART_SET_AC_FAN) {
            state.ac_enabled = c.enabled != 0U;
            state.ac_requested = c.percent;
        } else if (c.type == APP_UART_SET_AUTO_FAN) {
            state.automatic = c.config;
            state.bench_mode = 0U;
            state.radiator.running = false;
        } else if (c.type == APP_UART_FAN_BENCH) {
            /* An explicit bench request disables AUTO, which must be re-armed. */
            state.automatic.enabled = false;
            state.bench_mode = c.bench_mode;
            benchAt = now;
            benchPercent = c.percent;
        }
    }
    fk_master_snapshot_t next = state;
    xSemaphoreGive(lock); /* Never hold this while taking slaveLock. */

    bool valid;
    FindInput(&next, now, &valid);
    if (next.bench_mode != 0U && (uint32_t)(now - benchAt) >= APP_FAN_BENCH_LEASE_MS) {
        next.bench_mode = 0U;
    }
    next.radiator = AppFan_Evaluate(&next.automatic, next.radiator.running, valid, next.input_centi,
                                    next.input_age_ms);
    if (next.bench_mode != 0U) {
        next.radiator = (AppFanResult){benchPercent != 0U, benchPercent, APP_FAN_BENCH};
    }
    next.ac_applied = next.ac_enabled ? next.ac_requested : 0U;
    fk_fan_pwm_Set(next.ac_applied, next.radiator.duty);

    if (xSemaphoreTake(lock, pdMS_TO_TICKS(20U)) == pdTRUE) {
        /* Air and battery fields belong to other code paths: keep theirs. */
        next.air_seen = state.air_seen;
        next.air_valid = state.air_valid;
        next.air_centi = state.air_centi;
        next.air_updated_ms = state.air_updated_ms;
        next.battery_valid = state.battery_valid;
        next.battery_mv = state.battery_mv;
        next.battery_at_ms = state.battery_at_ms;
        state = next;
        xSemaphoreGive(lock);
    }
}

static void SampleBattery(bool adcOk)
{
    uint16_t raw = 0U;
    const bool ok = adcOk && fk_adc_read(NULL, &raw);
    if (xSemaphoreTake(lock, pdMS_TO_TICKS(20U)) == pdTRUE) {
        state.battery_valid = ok;
        state.battery_mv = ok ? fk_battery_mv(raw) : 0U;
        state.battery_at_ms = fk_now_ms();
        xSemaphoreGive(lock);
    }
}

static void ControlTask(void *unused)
{
    (void)unused;
    fk_fan_pwm_Init();
    const bool adcOk = fk_adc_init();
    if (!adcOk) {
        LOG_ERROR_APP("Master: ADC4 init failed, no battery reading");
    }
    uint32_t batteryAt = 0U;
    bool batteryDone = false;
    for (;;) {
        const uint32_t now = fk_now_ms();
        Step(now);
        if (!batteryDone || (uint32_t)(now - batteryAt) >= FK_MASTER_BATTERY_MS) {
            SampleBattery(adcOk);
            batteryAt = now;
            batteryDone = true;
        }
        vTaskDelay(pdMS_TO_TICKS(100U));
    }
}

static void AirTemperatureTask(void *unused)
{
    (void)unused;
    DS18B20_Init();
    bool lastOk = true;
    for (;;) {
        const bool started = DS18B20_StartConversion();
        vTaskDelay(pdMS_TO_TICKS(1000U)); /* >= 750 ms at 12 bit */
        int16_t t = 0;
        const DS18B20_Status result = started ? DS18B20_ReadTemperature(&t) : DS18B20_NO_PRESENCE;
        if (xSemaphoreTake(lock, pdMS_TO_TICKS(20U)) == pdTRUE) {
            state.air_seen = true;
            state.air_valid = result == DS18B20_OK;
            state.air_centi = state.air_valid ? t : 0;
            state.air_updated_ms = fk_now_ms();
            xSemaphoreGive(lock);
        }
        const bool ok = result == DS18B20_OK;
        if (!ok && lastOk) {
            DS18B20_Diagnostics d;
            DS18B20_GetDiagnostics(&d);
            LOG_WARNING_APP("DS18B20: no reading, status=%u fault=%u idle=%u presence=%u",
                            (unsigned)result, (unsigned)d.fault, (unsigned)d.idle_high,
                            (unsigned)d.presence_low);
        }
        lastOk = ok;
    }
}

void fk_master_start(void)
{
    lock = xSemaphoreCreateMutex();
    slaveLock = xSemaphoreCreateMutex();
    commands = xQueueCreate(8U, sizeof(MasterCommand));
    if (lock == NULL || slaveLock == NULL || commands == NULL) {
        Error_Handler();
        return;
    }
    memset(&state, 0, sizeof state);
    state.automatic.target_ieee = APP_FAN_DEFAULT_TARGET_IEEE;
    state.input_age_ms = UINT32_MAX;
    if (xTaskCreate(ControlTask, "MasterControl", FK_CONTROL_TASK_STACK_BYTES / sizeof(StackType_t),
                    NULL, FK_CONTROL_TASK_PRIO, NULL) != pdPASS ||
        xTaskCreate(AirTemperatureTask, "AirTemperature",
                    FK_AIR_TASK_STACK_BYTES / sizeof(StackType_t), NULL, FK_AIR_TASK_PRIO,
                    NULL) != pdPASS) {
        Error_Handler();
    }
}
