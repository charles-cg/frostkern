/* FrostKern ESP32 bridge: STM32 Master UART frames -> Firebase Realtime Database.
 *
 * Tasks:
 *   uart_task    reads USART frames (docs: FrostKernST/docs/UART_PROTOCOL.md),
 *                keeps the latest temperature/flow/battery per slave.
 *   upload_task  every 2 s PATCHes changed slaves to /slaves/{IEEE}/telemetry
 *                (battery 0x15 to /slaves/{IEEE}/battery: volts, pct),
 *                every 30 s PATCHes /bridge. One keep-alive HTTPS connection.
 *                Also every 2 s GETs /config (A/C + radiator AUTO from the app)
 *                and keeps the Master's fans matching it (SET_AC_FAN 0x22,
 *                SET_AUTO_FAN 0x23), checked against FAN_STATUS (0x14); the
 *                result goes to /configStatus. MASTER_AIR (0x13, the DS18B20)
 *                and the fan state go to /master.
 * Wi-Fi reconnects forever; UART keeps running without Wi-Fi.
 *
 * Frame decoding and the console commands follow Ximena's working Arduino
 * receiver (ESP32/FrostKern_UART_Receiver/FrostKern_UART_Receiver.ino):
 *   console_task  reads lines from the USB console and sends the same frames:
 *                 AC ON 40 | AC OFF 40 | AUTO off_cC on_cC full_cC min_pct |
 *                 AUTO OFF | BENCH pct | BENCH OFF
 * Slaves are tracked by IEEE, never by node_id: the Master gives out node_id in
 * join order, so after a Master reboot FC18 can come back as "slave 2".
 */
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "driver/uart.h"
#include "driver/usb_serial_jtag.h"
#include "driver/usb_serial_jtag_vfs.h"
#include "esp_crt_bundle.h"
#include "esp_event.h"
#include "esp_http_client.h"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "nvs_flash.h"

#include "app_uart_protocol.h"
#include "config_sync.h"

/* XIAO ESP32-C5: D7 = GPIO12 <- STM32 PA12 (TX), D6 = GPIO11 -> STM32 PA11.
 * GPIO11/12 are also UART0's pins, so the console must be on USB (sdkconfig). */
#define BRIDGE_UART UART_NUM_1
#define BRIDGE_RX_GPIO 12
#define BRIDGE_TX_GPIO 11
#define BRIDGE_BAUD 115200
#define FRAME_GAP_US 100000 /* Protocol: a pause >= 100 ms drops a partial frame. */

/* The Master has 2 slaves (APP_SLAVE_COUNT); spare slots let a swapped board
 * show up without pushing out a known one. */
#define MAX_SLAVES 4
/* 1: log every decoded frame, like the Arduino receiver (about 7 lines/s).
 * 0: log only changes. */
#define LOG_EVERY_FRAME 1
/* A console command (AC/AUTO/BENCH) pauses /config sync this long, so the app's
 * settings don't overwrite the manual test right away. */
#define CONSOLE_OVERRIDE_MS 60000
/* The upload task runs as soon as a reading changes; this is only the longest it
 * sleeps (retries after a failed PATCH, and the /bridge heartbeat below). */
#define UPLOAD_PERIOD_MS 2000
/* After a wake-up, wait this long so temp + flow frames that arrive together go
 * out in one PATCH instead of two. */
#define UPLOAD_COALESCE_MS 50
#define BRIDGE_PERIOD_MS 30000
#define STATS_PERIOD_US 5000000
#define CONFIG_POLL_MS 2000
/* FAN_STATUS comes every 1 s and MasterControl applies queued commands every
 * 100 ms, so a sent config shows up in FAN_STATUS within about 1.1 s. */
#define CONFIG_APPLY_TIMEOUT_MS 3000
#define CONFIG_MAX_TRIES 3
/* After a timeout keep trying, slowly, so a late Master still gets it. */
#define CONFIG_SLOW_RETRY_MS 10000
#define MASTER_UPLOAD_MS 5000 /* /master: air temperature at most every 5 s. */

#define WIFI_CONNECTED_BIT BIT0

static const char *TAG = "frostkern";

typedef struct {
    bool known;
    char ieee[17]; /* 16 upper-case hex digits, no 0x: the Firebase key. */
    uint8_t node_id;
    bool temp_valid;
    int16_t temp_centi;
    uint32_t temp_updated_at;
    bool flow_valid;
    uint32_t flow_ml_min;
    uint32_t flow_updated_at;
    bool battery_valid;
    uint16_t battery_mv;
    uint8_t battery_pct; /* 0..100, or APP_UART_BATTERY_PERCENT_UNKNOWN. */
    bool battery_dirty;  /* Goes to /slaves/{IEEE}/battery, not /telemetry. */
    bool telemetry_dirty;
    bool info_dirty;
    int64_t last_frame_us; /* To pick which slot a new IEEE replaces. */
} SlaveState;

typedef struct {
    bool seen;
    bool network_started;
    uint32_t uptime_ms;
} MasterState;

/* App settings and Master fan state. Fields marked (uart) are written by
 * handle_frame(); the rest by upload_task. All under s_lock. */
typedef struct {
    bool have;              /* A valid /config has been read since boot. */
    FkConfig desired;       /* Latest /config from Firebase. */
    bool fan_seen;          /* (uart) A FAN_STATUS arrived since boot. */
    FkFanStatus fan;        /* (uart) Latest FAN_STATUS. */
    uint8_t fan_raw[33];    /* (uart) Its payload, to spot real changes. */
    bool air_seen;          /* (uart) MASTER_AIR: the A/C DS18B20. */
    bool air_valid;
    int16_t air_centi;
    bool master_dirty;      /* (uart) /master needs an upload. */
    bool fan_changed;       /* (uart) Upload /master now, not in 5 s. */
    bool waiting;           /* Frames sent, FAN_STATUS doesn't match yet. */
    TickType_t sent_at;
    unsigned tries;
    uint8_t seq_ac, seq_auto;
    bool rejected;          /* (uart) NACK for this rev: stop resending. */
    uint8_t reject_code;
    bool status_dirty;      /* /configStatus must be written. */
    int64_t status_rev;
    const char *status_state; /* "applied", "rejected" or "timeout". */
    uint8_t status_code;
    bool paused;            /* A console command is being tested. */
    TickType_t paused_at;
} ConfigState;

static SlaveState s_slaves[MAX_SLAVES];
static MasterState s_master;
static ConfigState s_cfg;
static uint8_t s_tx_sequence;
static SemaphoreHandle_t s_lock;
static EventGroupHandle_t s_wifi_events;
static esp_http_client_handle_t s_http;
static TaskHandle_t s_upload_task; /* Woken by handle_frame() on new data. */

static void format_temp(char *out, size_t cap, bool valid, int16_t centi);

/* ---------- Wire decoding ---------- */

static uint32_t read_u32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static void format_ieee(const uint8_t *p, char out[17])
{
    for (unsigned i = 0; i < 8; ++i) {
        snprintf(out + 2 * i, 3, "%02X", (unsigned)p[i]);
    }
}

/* A reading counts only when VALID is set, STALE is clear and a report was seen. */
static bool reading_valid(uint8_t flags)
{
    return (flags & APP_UART_TEMP_VALID) && !(flags & APP_UART_TEMP_STALE) &&
           (flags & APP_UART_TEMP_REPORT_SEEN);
}

/* Returns the slot for this IEEE; node_id is only recorded. A new IEEE takes a
 * free slot, or the one silent the longest. Lock must be held. */
static SlaveState *slave_for(uint8_t node_id, const uint8_t *ieee_bytes)
{
    char ieee[17];
    format_ieee(ieee_bytes, ieee);
    const int64_t now = esp_timer_get_time();
    SlaveState *s = NULL;
    for (unsigned i = 0; i < MAX_SLAVES && s == NULL; ++i) {
        if (s_slaves[i].known && strcmp(s_slaves[i].ieee, ieee) == 0) {
            s = &s_slaves[i];
        }
    }
    if (s == NULL) {
        s = &s_slaves[0];
        for (unsigned i = 0; i < MAX_SLAVES; ++i) {
            if (!s_slaves[i].known) {
                s = &s_slaves[i];
                break;
            }
            if (s_slaves[i].last_frame_us < s->last_frame_us) {
                s = &s_slaves[i];
            }
        }
        memset(s, 0, sizeof *s);
        s->known = true;
        memcpy(s->ieee, ieee, sizeof ieee);
        s->info_dirty = true;
    }
    if (s->node_id != node_id) {
        s->node_id = node_id; /* Join order changed (Master reboot): keep the data. */
        s->info_dirty = true;
        s->telemetry_dirty = true; /* telemetry carries nodeId too. */
    }
    s->last_frame_us = now;
    return s;
}

/* Prints a frame the way the Arduino receiver does, so both serial logs can be
 * compared line by line. Runs before handle_frame() checks lengths. */
static void log_frame(const AppUartFrame *f)
{
#if LOG_EVERY_FRAME
    const uint8_t *p = f->payload;
    char ieee[17];
    if (f->type == APP_UART_ACK || f->type == APP_UART_NACK) {
        if (f->length == 2) {
            ESP_LOGI(TAG, "[CMD] %s type=0x%02X seq=%u result=%u (ACK = queued; see FANS)",
                     f->type == APP_UART_ACK ? "ACK" : "NACK", p[0], f->sequence, p[1]);
        }
        return;
    }
    if (f->length == 0 || p[0] != APP_UART_PROTOCOL_VERSION) {
        return;
    }
    switch (f->type) {
    case APP_UART_HEARTBEAT:
        if (f->length == 22) {
            ESP_LOGI(TAG,
                     "[MASTER] net_started=%u uptime_ms=%" PRIu32 " rx_dropped=%" PRIu32
                     " uart_errors=%" PRIu32 " crc_errors=%" PRIu32 " tx_errors=%" PRIu32,
                     p[1], read_u32(p + 2), read_u32(p + 6), read_u32(p + 10), read_u32(p + 14),
                     read_u32(p + 18));
        }
        break;
    case APP_UART_PONG:
        if (f->length == 6) {
            ESP_LOGI(TAG, "[PONG] net_started=%u uptime_ms=%" PRIu32, p[1], read_u32(p + 2));
        }
        break;
    case APP_UART_MASTER_AIR:
        if (f->length == 12) {
            char t[16];
            format_temp(t, sizeof t, reading_valid(p[1]),
                        (int16_t)((uint16_t)p[2] | ((uint16_t)p[3] << 8)));
            ESP_LOGI(TAG, "[AIR MASTER] T=%s C updated_at_ms=%" PRIu32 " age_ms=%" PRIu32, t,
                     read_u32(p + 4), read_u32(p + 8));
        }
        break;
    case APP_UART_FAN_STATUS:
        if (f->length == 33) {
            ESP_LOGI(TAG,
                     "[FANS] AC enabled=%u requested=%u%% applied=%u%% AUTO enabled=%u applied=%u%% "
                     "reason=%u bench=%u input_age_ms=%" PRIu32,
                     p[1], p[2], p[3], p[4], p[5], p[6], p[7], read_u32(p + 18));
        }
        break;
    case APP_UART_DEVICE_JOINED:
        if (f->length == 10) {
            format_ieee(p + 2, ieee);
            ESP_LOGI(TAG, "[REGISTRO] Slave %u IEEE=0x%s", p[1], ieee);
        }
        break;
    case APP_UART_TELEMETRY_TEMP:
        if (f->length == 21) {
            char t[16];
            format_ieee(p + 2, ieee);
            format_temp(t, sizeof t, reading_valid(p[10]),
                        (int16_t)((uint16_t)p[11] | ((uint16_t)p[12] << 8)));
            ESP_LOGI(TAG, "[TEMP] Slave %u IEEE=0x%s T=%s C flags=0x%02X updated_at_ms=%" PRIu32
                          " age_ms=%" PRIu32,
                     p[1], ieee, t, p[10], read_u32(p + 13), read_u32(p + 17));
        }
        break;
    case APP_UART_TELEMETRY_FLOW:
        if (f->length == 23) {
            format_ieee(p + 2, ieee);
            ESP_LOGI(TAG, "[FLOW] Slave %u IEEE=0x%s Q=%" PRIu32 " mL/min valid=%u flags=0x%02X"
                          " updated_at_ms=%" PRIu32 " age_ms=%" PRIu32,
                     p[1], ieee, read_u32(p + 11), reading_valid(p[10]), p[10], read_u32(p + 15),
                     read_u32(p + 19));
        }
        break;
    case APP_UART_TELEMETRY_BATTERY:
        if (f->length == 22) {
            format_ieee(p + 2, ieee);
            ESP_LOGI(TAG, "[BATTERY] Slave %u IEEE=0x%s V=%u mV pct=%u valid=%u flags=0x%02X"
                          " updated_at_ms=%" PRIu32 " age_ms=%" PRIu32,
                     p[1], ieee, (unsigned)((uint16_t)p[11] | ((uint16_t)p[12] << 8)), p[13],
                     reading_valid(p[10]), p[10], read_u32(p + 14), read_u32(p + 18));
        }
        break;
    default:
        ESP_LOGI(TAG, "[UART] type=0x%02X len=%u seq=%u (not decoded)", f->type, f->length,
                 f->sequence);
        break;
    }
#else
    (void)f;
#endif
}

static uint8_t expected_length(uint8_t type)
{
    switch (type) {
    case APP_UART_HEARTBEAT: return 22;
    case APP_UART_PONG: return 6;
    case APP_UART_TELEMETRY_TEMP: return 21;
    case APP_UART_TELEMETRY_FLOW: return 23;
    case APP_UART_TELEMETRY_BATTERY: return 22;
    case APP_UART_DEVICE_JOINED: return 10;
    case APP_UART_MASTER_AIR: return 12;
    case APP_UART_FAN_STATUS: return 33;
    default: return 0;
    }
}

/* Returns false for a frame of a known type with the wrong length or version. */
/* ACK/NACK carry {request_type, result_code}, no version byte. An ACK only
 * means "queued"; FAN_STATUS tells whether it was applied. */
static void handle_answer(const AppUartFrame *f)
{
    if (f->length != 2 || f->type != APP_UART_NACK) {
        return;
    }
    const uint8_t code = f->payload[1];
    xSemaphoreTake(s_lock, portMAX_DELAY);
    const bool ours = s_cfg.waiting &&
                      ((f->payload[0] == APP_UART_SET_AC_FAN && f->sequence == s_cfg.seq_ac) ||
                       (f->payload[0] == APP_UART_SET_AUTO_FAN && f->sequence == s_cfg.seq_auto));
    /* Busy or full queue: just send again later. Anything else is a real "no". */
    if (ours && code != APP_UART_ERR_NOT_READY && code != APP_UART_ERR_QUEUE_FULL) {
        s_cfg.rejected = true;
        s_cfg.reject_code = code;
    }
    xSemaphoreGive(s_lock);
    if (ours && s_upload_task != NULL) {
        xTaskNotifyGive(s_upload_task);
    }
}

static bool handle_frame(const AppUartFrame *f)
{
    if (f->type == APP_UART_ACK || f->type == APP_UART_NACK) {
        handle_answer(f);
        return true;
    }
    const uint8_t expected = expected_length(f->type);
    if (expected == 0) {
        return true; /* Unknown/unused type (ACK, NACK...): ignore. */
    }
    const uint8_t *p = f->payload;
    if (f->length != expected || p[0] != APP_UART_PROTOCOL_VERSION) {
        return false;
    }

    bool changed = false;
    xSemaphoreTake(s_lock, portMAX_DELAY);
    if (f->type == APP_UART_HEARTBEAT) {
        s_master.seen = true;
        s_master.network_started = p[1] != 0;
        s_master.uptime_ms = read_u32(p + 2);
    } else if (f->type == APP_UART_FAN_STATUS) {
        /* Bytes 16..21 (input temperature and its age) change every second;
         * only the fan settings and duties count as a change. */
        if (!s_cfg.fan_seen || memcmp(p + 1, s_cfg.fan_raw + 1, 7) != 0 ||
            memcmp(p + 22, s_cfg.fan_raw + 22, 7) != 0) {
            config_decode_fan_status(p, f->length, &s_cfg.fan);
            ESP_LOGI(TAG, "[FANS] AC %s %u%% | AUTO %s radiator %u%% reason %u",
                     s_cfg.fan.ac_enabled ? "on" : "off", s_cfg.fan.ac_applied,
                     s_cfg.fan.auto_enabled ? "on" : "off", s_cfg.fan.radiator_duty,
                     s_cfg.fan.radiator_reason);
            s_cfg.master_dirty = true;
            s_cfg.fan_changed = true;
            changed = true;
        }
        memcpy(s_cfg.fan_raw, p, sizeof s_cfg.fan_raw);
        s_cfg.fan_seen = true;
    } else if (f->type == APP_UART_MASTER_AIR) {
        const bool valid = reading_valid(p[1]);
        const int16_t centi = valid ? (int16_t)((uint16_t)p[2] | ((uint16_t)p[3] << 8)) : 0;
        if (!s_cfg.air_seen || valid != s_cfg.air_valid || centi != s_cfg.air_centi) {
            s_cfg.air_seen = true;
            s_cfg.air_valid = valid;
            s_cfg.air_centi = centi;
            s_cfg.master_dirty = true; /* Uploaded at most every MASTER_UPLOAD_MS. */
        }
    } else if (f->type == APP_UART_DEVICE_JOINED) {
        SlaveState *s = slave_for(p[1], p + 2);
        if (s != NULL) {
            s->info_dirty = true;
            changed = true;
            ESP_LOGI(TAG, "[REGISTRO] slave %u IEEE=%s", s->node_id, s->ieee);
        }
    } else if (f->type == APP_UART_TELEMETRY_TEMP) {
        SlaveState *s = slave_for(p[1], p + 2);
        if (s != NULL) {
            const bool valid = reading_valid(p[10]);
            const int16_t centi = (int16_t)((uint16_t)p[11] | ((uint16_t)p[12] << 8));
            const uint32_t updated_at = read_u32(p + 13);
            /* Frames repeat every second; upload only a new report or a validity change. */
            if (valid != s->temp_valid || updated_at != s->temp_updated_at ||
                (valid && centi != s->temp_centi)) {
                s->temp_valid = valid;
                s->temp_centi = valid ? centi : 0;
                s->temp_updated_at = updated_at;
                s->telemetry_dirty = true;
                changed = true;
                char text[16];
                format_temp(text, sizeof text, valid, centi);
                ESP_LOGI(TAG, "[TEMP] slave %u tempC=%s", s->node_id, text);
            }
        }
    } else if (f->type == APP_UART_TELEMETRY_FLOW) {
        SlaveState *s = slave_for(p[1], p + 2);
        if (s != NULL) {
            const bool valid = reading_valid(p[10]);
            const uint32_t flow = read_u32(p + 11);
            const uint32_t updated_at = read_u32(p + 15);
            if (valid != s->flow_valid || updated_at != s->flow_updated_at ||
                (valid && flow != s->flow_ml_min)) {
                s->flow_valid = valid;
                s->flow_ml_min = valid ? flow : 0;
                s->flow_updated_at = updated_at;
                s->telemetry_dirty = true;
                changed = true;
                if (valid) {
                    ESP_LOGI(TAG, "[FLOW] slave %u %" PRIu32 " mL/min", s->node_id, flow);
                } else {
                    ESP_LOGI(TAG, "[FLOW] slave %u no valid reading", s->node_id);
                }
            }
        }
    } else if (f->type == APP_UART_TELEMETRY_BATTERY) {
        SlaveState *s = slave_for(p[1], p + 2);
        if (s != NULL) {
            const bool valid = reading_valid(p[10]);
            const uint16_t mv = valid ? (uint16_t)((uint16_t)p[11] | ((uint16_t)p[12] << 8)) : 0;
            /* 101..254 never comes from a correct Master: treat it as unknown. */
            const uint8_t pct = valid && p[13] <= 100 ? p[13] : APP_UART_BATTERY_PERCENT_UNKNOWN;
            /* The Master reports every ~10 s even when nothing moved; upload only
             * a new value or a validity change. A stale pack turns invalid. */
            if (valid != s->battery_valid || mv != s->battery_mv || pct != s->battery_pct) {
                s->battery_valid = valid;
                s->battery_mv = mv;
                s->battery_pct = pct;
                s->battery_dirty = true;
                changed = true;
                ESP_LOGI(TAG, "[BATTERY] slave %u %s %u mV %u%%", s->node_id,
                         valid ? "ok" : "no valid reading", mv, pct);
            }
        }
    }
    xSemaphoreGive(s_lock);
    if (changed && s_upload_task != NULL) {
        xTaskNotifyGive(s_upload_task); /* Upload now instead of at the next 2 s tick. */
    }
    return true;
}

static void uart_task(void *arg)
{
    (void)arg;
    const uart_config_t cfg = {
        .baud_rate = BRIDGE_BAUD,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };
    ESP_ERROR_CHECK(uart_driver_install(BRIDGE_UART, 2048, 0, 0, NULL, 0));
    ESP_ERROR_CHECK(uart_param_config(BRIDGE_UART, &cfg));
    ESP_ERROR_CHECK(uart_set_pin(BRIDGE_UART, BRIDGE_TX_GPIO, BRIDGE_RX_GPIO, UART_PIN_NO_CHANGE,
                                 UART_PIN_NO_CHANGE));

    static AppUartParser parser;
    AppUartParser_Init(&parser);
    uint8_t buf[128];
    uint32_t rx_bytes = 0, good_frames = 0, bad_messages = 0;
    int64_t last_byte_us = 0, last_stats_us = esp_timer_get_time();

    for (;;) {
        const int n = uart_read_bytes(BRIDGE_UART, buf, sizeof buf, pdMS_TO_TICKS(20));
        const int64_t now = esp_timer_get_time();
        if (n > 0) {
            if (parser.used != 0 && now - last_byte_us >= FRAME_GAP_US) {
                AppUartParser_Reset(&parser);
            }
            last_byte_us = now;
            rx_bytes += (uint32_t)n;
            for (int i = 0; i < n; ++i) {
                AppUartParser_Push(&parser, buf[i]);
                AppUartFrame frame;
                while (AppUartParser_Next(&parser, &frame)) {
                    ++good_frames;
                    log_frame(&frame);
                    if (!handle_frame(&frame)) {
                        ++bad_messages;
                    }
                }
            }
        }
        if (now - last_stats_us >= STATS_PERIOD_US) {
            last_stats_us = now;
            ESP_LOGI(TAG, "[RX] bytes=%" PRIu32 " frames_ok=%" PRIu32 " crc_errors=%" PRIu32
                          " incompatible=%" PRIu32,
                     rx_bytes, good_frames, parser.crc_errors, bad_messages);
        }
    }
}

/* ---------- Firebase ---------- */

/* Body of the last response; only GET /config reads it, so 512 bytes is plenty.
 * Longer bodies are cut (and then fail to parse). Used only by upload_task. */
static char s_resp[512];
static size_t s_resp_len;

static esp_err_t http_event(esp_http_client_event_t *e)
{
    if (e->event_id == HTTP_EVENT_ON_DATA && e->data_len > 0) {
        size_t room = sizeof s_resp - 1 - s_resp_len;
        size_t n = (size_t)e->data_len < room ? (size_t)e->data_len : room;
        memcpy(s_resp + s_resp_len, e->data, n);
        s_resp_len += n;
        s_resp[s_resp_len] = '\0';
    }
    return ESP_OK;
}

/* Sends method to {URL}{path}.json with json as body (NULL for none).
 * Returns the HTTP status, or -1 on a transport error; the body is in s_resp.
 * The handle stays open between calls (keep-alive), so TLS is negotiated once. */
static int firebase_request(esp_http_client_method_t method, const char *path, const char *json)
{
    char url[512];
    const int n = snprintf(url, sizeof url, "%s%s.json?auth=%s", CONFIG_FROSTKERN_FIREBASE_URL, path,
                           CONFIG_FROSTKERN_FIREBASE_SECRET);
    if (n < 0 || (size_t)n >= sizeof url) {
        ESP_LOGE(TAG, "[FB] URL too long");
        return -1;
    }
    if (s_http == NULL) {
        const esp_http_client_config_t config = {
            .url = url,
            .method = method,
            .event_handler = http_event,
            .crt_bundle_attach = esp_crt_bundle_attach,
            .keep_alive_enable = true,
            .timeout_ms = 8000,
        };
        s_http = esp_http_client_init(&config);
        if (s_http == NULL) {
            return -1;
        }
        esp_http_client_set_header(s_http, "Content-Type", "application/json");
    } else {
        esp_http_client_set_url(s_http, url);
    }
    esp_http_client_set_method(s_http, method);
    esp_http_client_set_post_field(s_http, json, json != NULL ? (int)strlen(json) : 0);
    s_resp_len = 0;
    s_resp[0] = '\0';
    const esp_err_t err = esp_http_client_perform(s_http);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "[FB] %s %s failed: %s", method == HTTP_METHOD_GET ? "GET" : "PATCH", path,
                 esp_err_to_name(err));
        esp_http_client_cleanup(s_http); /* Start a fresh connection next time. */
        s_http = NULL;
        return -1;
    }
    return esp_http_client_get_status_code(s_http);
}

static int firebase_patch(const char *path, const char *json)
{
    return firebase_request(HTTP_METHOD_PATCH, path, json);
}

static void format_temp(char *out, size_t cap, bool valid, int16_t centi)
{
    if (!valid) {
        snprintf(out, cap, "null"); /* null deletes the key: the app shows "no data". */
        return;
    }
    const int32_t v = centi;
    const uint32_t mag = (uint32_t)(v < 0 ? -v : v);
    snprintf(out, cap, "%s%" PRIu32 ".%02" PRIu32, v < 0 ? "-" : "", mag / 100U, mag % 100U);
}

static void format_flow(char *out, size_t cap, bool valid, uint32_t ml_min)
{
    if (!valid) {
        snprintf(out, cap, "null");
        return;
    }
    snprintf(out, cap, "%" PRIu32 ".%03" PRIu32, ml_min / 1000U, ml_min % 1000U);
}

static void upload_slaves(void)
{
    for (unsigned i = 0; i < MAX_SLAVES; ++i) {
        xSemaphoreTake(s_lock, portMAX_DELAY);
        SlaveState snap = s_slaves[i];
        s_slaves[i].telemetry_dirty = false;
        s_slaves[i].info_dirty = false;
        s_slaves[i].battery_dirty = false;
        xSemaphoreGive(s_lock);
        if (!snap.known) {
            continue;
        }

        char path[64];
        char json[192];
        if (snap.info_dirty) {
            snprintf(path, sizeof path, "/slaves/%s/info", snap.ieee);
            snprintf(json, sizeof json, "{\"nodeId\":%u,\"registered\":true,\"ts\":{\".sv\":\"timestamp\"}}",
                     snap.node_id);
            const int code = firebase_patch(path, json);
            ESP_LOGI(TAG, "[FB] info slave %u -> %d", snap.node_id, code);
            if (code != 200) {
                xSemaphoreTake(s_lock, portMAX_DELAY);
                s_slaves[i].info_dirty = true; /* Retry next round. */
                xSemaphoreGive(s_lock);
            }
        }
        if (snap.telemetry_dirty) {
            char temp[16], flow[16];
            format_temp(temp, sizeof temp, snap.temp_valid, snap.temp_centi);
            format_flow(flow, sizeof flow, snap.flow_valid, snap.flow_ml_min);
            snprintf(path, sizeof path, "/slaves/%s/telemetry", snap.ieee);
            snprintf(json, sizeof json,
                     "{\"tempC\":%s,\"flowLpm\":%s,\"nodeId\":%u,"
                     "\"ts\":{\".sv\":\"timestamp\"}}",
                     temp, flow, snap.node_id);
            const int code = firebase_patch(path, json);
            ESP_LOGI(TAG, "[FB] telemetry slave %u %s -> %d", snap.node_id, json, code);
            if (code != 200) {
                xSemaphoreTake(s_lock, portMAX_DELAY);
                s_slaves[i].telemetry_dirty = true;
                xSemaphoreGive(s_lock);
            }
        }
        if (snap.battery_dirty) {
            /* Own node, so a battery report doesn't refresh telemetry/ts. */
            char volts[16], pct[8];
            if (snap.battery_valid) {
                snprintf(volts, sizeof volts, "%u.%03u", snap.battery_mv / 1000U,
                         snap.battery_mv % 1000U);
            } else {
                snprintf(volts, sizeof volts, "null");
            }
            if (snap.battery_pct <= 100) {
                snprintf(pct, sizeof pct, "%u", snap.battery_pct);
            } else {
                snprintf(pct, sizeof pct, "null");
            }
            snprintf(path, sizeof path, "/slaves/%s/battery", snap.ieee);
            snprintf(json, sizeof json, "{\"volts\":%s,\"pct\":%s,\"ts\":{\".sv\":\"timestamp\"}}",
                     volts, pct);
            const int code = firebase_patch(path, json);
            ESP_LOGI(TAG, "[FB] battery slave %u %s -> %d", snap.node_id, json, code);
            if (code != 200) {
                xSemaphoreTake(s_lock, portMAX_DELAY);
                s_slaves[i].battery_dirty = true;
                xSemaphoreGive(s_lock);
            }
        }
    }
}

static void upload_bridge(void)
{
    xSemaphoreTake(s_lock, portMAX_DELAY);
    const MasterState m = s_master;
    xSemaphoreGive(s_lock);
    char json[192];
    snprintf(json, sizeof json,
             "{\"lastSeen\":{\".sv\":\"timestamp\"},\"masterSeen\":%s,\"networkStarted\":%s,"
             "\"masterUptimeMs\":%" PRIu32 "}",
             m.seen ? "true" : "false", m.network_started ? "true" : "false", m.uptime_ms);
    ESP_LOGI(TAG, "[FB] bridge -> %d", firebase_patch("/bridge", json));
}

/* ---------- App settings: /config -> fan frames -> /configStatus ---------- */

static void config_poll(void)
{
    const int code = firebase_request(HTTP_METHOD_GET, "/config", NULL);
    FkConfig c;
    if (code != 200 || !config_parse_json(s_resp, &c)) {
        if (code == 200 && strcmp(s_resp, "null") != 0) {
            ESP_LOGW(TAG, "[CFG] /config ignored (bad or out of range): %s", s_resp);
        }
        return;
    }
    xSemaphoreTake(s_lock, portMAX_DELAY);
    const bool is_new = !s_cfg.have || c.rev != s_cfg.desired.rev;
    if (is_new) {
        s_cfg.have = true;
        s_cfg.desired = c;
        s_cfg.waiting = false; /* A newer rev replaces one still in flight. */
        s_cfg.tries = 0;
        s_cfg.rejected = false;
    }
    xSemaphoreGive(s_lock);
    if (is_new) {
        ESP_LOGI(TAG, "[CFG] new rev %" PRId64 ": AC %d, AUTO %d off/on/full %d/%d/%d cC min %u%%",
                 c.rev, c.ac_on, c.auto_on, c.t_off_centi, c.t_on_centi, c.t_full_centi,
                 c.min_percent);
    }
}

/* Lock must be held. Queues a /configStatus write when the result changes. */
static void config_set_status(const char *state, uint8_t code)
{
    if (s_cfg.status_rev == s_cfg.desired.rev && s_cfg.status_state == state &&
        s_cfg.status_code == code) {
        return;
    }
    s_cfg.status_dirty = true;
    s_cfg.status_rev = s_cfg.desired.rev;
    s_cfg.status_state = state;
    s_cfg.status_code = code;
    ESP_LOGI(TAG, "[CFG] rev %" PRId64 " %s (code %u)", s_cfg.desired.rev, state, code);
}

/* Keeps the Master's fans equal to /config. Runs in upload_task, also without
 * Wi-Fi: after a Master reboot FAN_STATUS shows everything off, the match
 * fails and the last config is sent again. */
static void config_service(void)
{
    uint8_t ac_frame[APP_UART_MAX_FRAME], auto_frame[APP_UART_MAX_FRAME];
    size_t ac_len = 0, auto_len = 0;
    const TickType_t now = xTaskGetTickCount();

    xSemaphoreTake(s_lock, portMAX_DELAY);
    if (s_cfg.paused && now - s_cfg.paused_at >= pdMS_TO_TICKS(CONSOLE_OVERRIDE_MS)) {
        s_cfg.paused = false;
        s_cfg.waiting = false;
        s_cfg.tries = 0; /* Put the app's settings back right away. */
        ESP_LOGI(TAG, "[CMD] console override over; following /config again");
    }
    if (s_cfg.paused || !s_cfg.have || !s_cfg.fan_seen) {
        /* Console test running, nothing to apply yet, or no FAN_STATUS. */
    } else if (config_matches(&s_cfg.desired, &s_cfg.fan)) {
        s_cfg.waiting = false;
        s_cfg.tries = 0;
        s_cfg.rejected = false;
        config_set_status("applied", 0);
    } else if (s_cfg.rejected) {
        config_set_status("rejected", s_cfg.reject_code); /* Wait for a new rev. */
    } else {
        const TickType_t wait = s_cfg.tries < CONFIG_MAX_TRIES
                                    ? pdMS_TO_TICKS(CONFIG_APPLY_TIMEOUT_MS)
                                    : pdMS_TO_TICKS(CONFIG_SLOW_RETRY_MS);
        if (s_cfg.waiting && s_cfg.tries >= CONFIG_MAX_TRIES &&
            now - s_cfg.sent_at >= pdMS_TO_TICKS(CONFIG_APPLY_TIMEOUT_MS)) {
            config_set_status("timeout", 0); /* Third try unanswered for 3 s. */
        }
        if (!s_cfg.waiting || now - s_cfg.sent_at >= wait) {
            uint8_t payload[16];
            size_t n = config_encode_ac(&s_cfg.desired, payload, sizeof payload);
            s_cfg.seq_ac = s_tx_sequence++;
            ac_len = AppUart_Encode(APP_UART_SET_AC_FAN, s_cfg.seq_ac, payload, n, ac_frame,
                                    sizeof ac_frame);
            n = config_encode_auto(&s_cfg.desired, payload, sizeof payload);
            s_cfg.seq_auto = s_tx_sequence++;
            auto_len = AppUart_Encode(APP_UART_SET_AUTO_FAN, s_cfg.seq_auto, payload, n,
                                      auto_frame, sizeof auto_frame);
            s_cfg.waiting = true;
            s_cfg.sent_at = now;
            if (s_cfg.tries < CONFIG_MAX_TRIES) {
                ++s_cfg.tries;
            }
        }
    }
    xSemaphoreGive(s_lock);

    if (ac_len > 0 && auto_len > 0) {
        ESP_LOGI(TAG, "[CFG] sending SET_AC_FAN + SET_AUTO_FAN");
        uart_write_bytes(BRIDGE_UART, ac_frame, ac_len);
        uart_write_bytes(BRIDGE_UART, auto_frame, auto_len);
    }
}

/* /master: the A/C DS18B20 and what both fans are doing. */
static void upload_master(void)
{
    xSemaphoreTake(s_lock, portMAX_DELAY);
    const bool fan_seen = s_cfg.fan_seen;
    const FkFanStatus fan = s_cfg.fan;
    const bool air_valid = s_cfg.air_seen && s_cfg.air_valid;
    const int16_t air = s_cfg.air_centi;
    s_cfg.master_dirty = false;
    s_cfg.fan_changed = false;
    xSemaphoreGive(s_lock);

    char air_text[16];
    format_temp(air_text, sizeof air_text, air_valid, air);
    char json[288];
    if (fan_seen) {
        snprintf(json, sizeof json,
                 "{\"airC\":%s,\"acOn\":%s,\"acPct\":%u,\"autoOn\":%s,"
                 "\"radiatorPct\":%u,\"radiatorReason\":%u,\"ts\":{\".sv\":\"timestamp\"}}",
                 air_text, fan.ac_enabled ? "true" : "false", fan.ac_applied,
                 fan.auto_enabled ? "true" : "false", fan.radiator_duty, fan.radiator_reason);
    } else {
        snprintf(json, sizeof json,
                 "{\"airC\":%s,\"ts\":{\".sv\":\"timestamp\"}}", air_text);
    }
    const int http = firebase_patch("/master", json);
    ESP_LOGI(TAG, "[FB] master %s -> %d", json, http);
    if (http != 200) {
        xSemaphoreTake(s_lock, portMAX_DELAY);
        s_cfg.master_dirty = true;
        xSemaphoreGive(s_lock);
    }
}

static void config_upload_status(void)
{
    xSemaphoreTake(s_lock, portMAX_DELAY);
    const bool dirty = s_cfg.status_dirty;
    const int64_t rev = s_cfg.status_rev;
    const char *state = s_cfg.status_state;
    const uint8_t code = s_cfg.status_code;
    s_cfg.status_dirty = false;
    xSemaphoreGive(s_lock);
    if (!dirty) {
        return;
    }
    char json[160];
    snprintf(json, sizeof json,
             "{\"rev\":%" PRId64 ",\"state\":\"%s\",\"code\":%u,\"ts\":{\".sv\":\"timestamp\"}}", rev,
             state, code);
    const int http = firebase_patch("/configStatus", json);
    ESP_LOGI(TAG, "[FB] configStatus %s -> %d", json, http);
    if (http != 200) {
        xSemaphoreTake(s_lock, portMAX_DELAY);
        if (!s_cfg.status_dirty) { /* Unless a newer result replaced it. */
            s_cfg.status_dirty = true;
        }
        xSemaphoreGive(s_lock);
    }
}

static void upload_task(void *arg)
{
    (void)arg;
    TickType_t last_bridge = 0;
    TickType_t last_config_poll = 0;
    TickType_t last_master = 0;
    bool bridge_sent = false;
    bool config_polled = false;
    for (;;) {
        /* Sleep until handle_frame() reports new data, or at most UPLOAD_PERIOD_MS. */
        if (ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(UPLOAD_PERIOD_MS)) != 0) {
            vTaskDelay(pdMS_TO_TICKS(UPLOAD_COALESCE_MS));
            ulTaskNotifyTake(pdTRUE, 0); /* Frames in that window are in this upload. */
        }
        /* The UART side works without Wi-Fi (resend after a Master reboot). */
        config_service();
        if (!(xEventGroupGetBits(s_wifi_events) & WIFI_CONNECTED_BIT)) {
            continue;
        }
        upload_slaves();
        const TickType_t now = xTaskGetTickCount();
        if (!config_polled || now - last_config_poll >= pdMS_TO_TICKS(CONFIG_POLL_MS)) {
            last_config_poll = now;
            config_polled = true;
            config_poll();
            config_service(); /* Send a new rev right away, not on the next wake-up. */
        }
        config_upload_status();
        xSemaphoreTake(s_lock, portMAX_DELAY);
        const bool master_due = s_cfg.master_dirty &&
                                (s_cfg.fan_changed || now - last_master >= pdMS_TO_TICKS(MASTER_UPLOAD_MS));
        xSemaphoreGive(s_lock);
        if (master_due) {
            last_master = now;
            upload_master();
        }
        if (!bridge_sent || now - last_bridge >= pdMS_TO_TICKS(BRIDGE_PERIOD_MS)) {
            last_bridge = now;
            bridge_sent = true;
            upload_bridge();
        }
    }
}

/* ---------- Console commands (same as the Arduino receiver) ---------- */

static void send_command(uint8_t type, const uint8_t *payload, size_t n)
{
    uint8_t frame[APP_UART_MAX_FRAME];
    xSemaphoreTake(s_lock, portMAX_DELAY);
    const size_t len = AppUart_Encode(type, s_tx_sequence++, payload, n, frame, sizeof frame);
    s_cfg.paused = true;
    s_cfg.paused_at = xTaskGetTickCount();
    xSemaphoreGive(s_lock);
    if (len > 0) {
        uart_write_bytes(BRIDGE_UART, frame, len);
        ESP_LOGI(TAG, "[CMD] sent type=0x%02X; /config sync paused %d s", type,
                 CONSOLE_OVERRIDE_MS / 1000);
    }
}

static bool parse_integer(const char *s, long *out)
{
    if (s == NULL || *s == '\0') {
        return false;
    }
    char *end;
    const long value = strtol(s, &end, 10);
    if (*end != '\0' || value < -4000L || value > 12500L) {
        return false;
    }
    *out = value;
    return true;
}

static void command_line(char *line)
{
    char *tokens[7];
    unsigned count = 0;
    char *save = NULL;
    for (char *t = strtok_r(line, " \t", &save); t != NULL && count < 7; t = strtok_r(NULL, " \t", &save)) {
        tokens[count++] = t;
    }
    uint8_t p[16] = {0};
    long v[4];
    if (count == 3 && strcmp(tokens[0], "AC") == 0 &&
        (strcmp(tokens[1], "ON") == 0 || strcmp(tokens[1], "OFF") == 0) &&
        parse_integer(tokens[2], &v[0]) && v[0] >= 0 && v[0] <= 100) {
        p[0] = strcmp(tokens[1], "ON") == 0;
        p[1] = (uint8_t)v[0];
        send_command(APP_UART_SET_AC_FAN, p, 2);
        return;
    }
    if (count == 2 && strcmp(tokens[0], "AUTO") == 0 && strcmp(tokens[1], "OFF") == 0) {
        send_command(APP_UART_SET_AUTO_FAN, p, 16);
        return;
    }
    if (count == 5 && strcmp(tokens[0], "AUTO") == 0) {
        bool ok = true;
        for (unsigned i = 0; i < 4; ++i) {
            ok = ok && parse_integer(tokens[i + 1], &v[i]);
        }
        if (ok && v[0] < v[1] && v[1] < v[2] && v[3] >= 1 && v[3] <= 100) {
            FkConfig c = {.auto_on = true,
                          .t_off_centi = (int16_t)v[0],
                          .t_on_centi = (int16_t)v[1],
                          .t_full_centi = (int16_t)v[2],
                          .min_percent = (uint8_t)v[3]};
            const size_t n = config_encode_auto(&c, p, sizeof p); /* Same FC18 target. */
            send_command(APP_UART_SET_AUTO_FAN, p, n);
            return;
        }
    }
    if (count == 2 && strcmp(tokens[0], "BENCH") == 0) {
        if (strcmp(tokens[1], "OFF") == 0) {
            send_command(APP_UART_FAN_BENCH, p, 2);
            return;
        }
        if (parse_integer(tokens[1], &v[0]) && v[0] >= 0 && v[0] <= 100) {
            p[0] = 1;
            p[1] = (uint8_t)v[0];
            send_command(APP_UART_FAN_BENCH, p, 2);
            return;
        }
    }
    ESP_LOGI(TAG, "Commands: AC ON 40 | AC OFF 40 | AUTO off_cC on_cC full_cC min_pct | AUTO OFF | "
                  "BENCH pct | BENCH OFF");
}

static void console_task(void *arg)
{
    (void)arg;
    char line[96];
    size_t used = 0;
    bool overflow = false;
    for (;;) {
        uint8_t c;
        if (usb_serial_jtag_read_bytes(&c, 1, portMAX_DELAY) != 1) {
            continue;
        }
        if (c == '\n' || c == '\r') {
            if (overflow) {
                ESP_LOGW(TAG, "[CMD] line too long");
            } else if (used > 0) {
                line[used] = '\0';
                command_line(line);
            }
            used = 0;
            overflow = false;
        } else if (used + 1 < sizeof line) {
            line[used++] = (char)c;
        } else {
            overflow = true;
        }
    }
}

static void console_start(void)
{
    usb_serial_jtag_driver_config_t cfg = USB_SERIAL_JTAG_DRIVER_CONFIG_DEFAULT();
    if (usb_serial_jtag_driver_install(&cfg) != ESP_OK) {
        ESP_LOGW(TAG, "[CMD] USB console driver failed; no console commands");
        return;
    }
    usb_serial_jtag_vfs_use_driver(); /* Logs and our reads share the driver. */
    xTaskCreate(console_task, "console", 4096, NULL, 4, NULL);
}

/* ---------- Wi-Fi (station, reconnects forever) ---------- */

static void wifi_event_handler(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    (void)arg;
    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
        const wifi_event_sta_disconnected_t *e = data;
        xEventGroupClearBits(s_wifi_events, WIFI_CONNECTED_BIT);
        ESP_LOGW(TAG, "[WIFI] disconnected (reason %u), retrying", e->reason);
        esp_wifi_connect();
    } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        const ip_event_got_ip_t *e = data;
        ESP_LOGI(TAG, "[WIFI] connected, IP=" IPSTR, IP2STR(&e->ip_info.ip));
        xEventGroupSetBits(s_wifi_events, WIFI_CONNECTED_BIT);
    }
}

static void wifi_start(void)
{
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();
    const wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&init));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &wifi_event_handler,
                                                        NULL, NULL));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &wifi_event_handler,
                                                        NULL, NULL));
    wifi_config_t config = {
        .sta = {
            .ssid = CONFIG_ESP_WIFI_SSID,
            .password = CONFIG_ESP_WIFI_PASSWORD,
            .threshold.authmode = WIFI_AUTH_WPA2_PSK,
            .sae_pwe_h2e = WPA3_SAE_PWE_BOTH,
        },
    };
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &config));
    ESP_ERROR_CHECK(esp_wifi_start());
    ESP_LOGI(TAG, "[WIFI] connecting to \"%s\"; UART keeps running", CONFIG_ESP_WIFI_SSID);
}

static const char *reset_reason_name(esp_reset_reason_t r)
{
    switch (r) {
    case ESP_RST_POWERON: return "POWERON (power lost or first power-up)";
    case ESP_RST_BROWNOUT: return "BROWNOUT (supply voltage dipped)";
    case ESP_RST_PWR_GLITCH: return "PWR_GLITCH (supply glitch)";
    case ESP_RST_PANIC: return "PANIC (firmware crash)";
    case ESP_RST_INT_WDT: return "INT_WDT (interrupt watchdog)";
    case ESP_RST_TASK_WDT: return "TASK_WDT (task watchdog)";
    case ESP_RST_WDT: return "WDT (other watchdog)";
    case ESP_RST_SW: return "SW (esp_restart)";
    case ESP_RST_EXT: return "EXT (reset pin)";
    case ESP_RST_USB: return "USB (USB reset, e.g. upload)";
    default: return "OTHER";
    }
}

void app_main(void)
{
    const esp_reset_reason_t reason = esp_reset_reason();
    ESP_LOGI(TAG, "FrostKern bridge (ESP-IDF): UART RX=GPIO%d -> Firebase", BRIDGE_RX_GPIO);
    ESP_LOGI(TAG, "[BOOT] reset_reason=%d %s", (int)reason, reset_reason_name(reason));

    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    s_lock = xSemaphoreCreateMutex();
    s_wifi_events = xEventGroupCreate();
    configASSERT(s_lock != NULL && s_wifi_events != NULL);

    xTaskCreate(uart_task, "uart", 4096, NULL, 6, NULL);
    console_start();
    wifi_start();
    xTaskCreate(upload_task, "upload", 8192, NULL, 5, &s_upload_task);
}
