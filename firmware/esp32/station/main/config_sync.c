#include "config_sync.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "app_uart_protocol.h"

/* Slave whose temperature drives AUTO: FC28, the radiator inlet. Sent in
 * every SET_AUTO_FAN, so it overrides the Master default (FC18). Big-endian. */
static const uint8_t AUTO_TARGET_IEEE[8] = {0x00, 0x80, 0xE1, 0xFF, 0xFE, 0x32, 0xFC, 0x28};

/* Finds "key": in a flat JSON object and returns a pointer to its value,
 * skipping spaces. Firebase returns flat objects for /config, so a key
 * search is enough; no nested objects or escaped quotes are expected. */
static const char *find_value(const char *json, const char *key)
{
    char pattern[32];
    const size_t key_len = strlen(key);
    if (key_len + 3 > sizeof pattern) {
        return NULL;
    }
    pattern[0] = '"';
    memcpy(pattern + 1, key, key_len);
    pattern[key_len + 1] = '"';
    pattern[key_len + 2] = '\0';

    const char *p = strstr(json, pattern);
    if (p == NULL) {
        return NULL;
    }
    p += key_len + 2;
    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') {
        ++p;
    }
    if (*p != ':') {
        return NULL;
    }
    ++p;
    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') {
        ++p;
    }
    return p;
}

static bool read_number(const char *json, const char *key, double *out)
{
    const char *p = find_value(json, key);
    if (p == NULL) {
        return false;
    }
    char *end;
    const double v = strtod(p, &end);
    if (end == p || !isfinite(v)) {
        return false;
    }
    *out = v;
    return true;
}

/* A JSON number in degrees C -> hundredths, rounded (30.5 -> 3050). */
static bool read_celsius(const char *json, const char *key, int16_t *out)
{
    double c;
    if (!read_number(json, key, &c) || c < -300.0 || c > 300.0) {
        return false;
    }
    *out = (int16_t)lround(c * 100.0);
    return true;
}

static bool read_bool(const char *json, const char *key, bool *out)
{
    const char *p = find_value(json, key);
    if (p != NULL && strncmp(p, "true", 4) == 0) {
        *out = true;
        return true;
    }
    if (p != NULL && strncmp(p, "false", 5) == 0) {
        *out = false;
        return true;
    }
    return false;
}

static bool read_int64(const char *json, const char *key, int64_t *out)
{
    const char *p = find_value(json, key);
    if (p == NULL) {
        return false;
    }
    char *end;
    const long long v = strtoll(p, &end, 10);
    if (end == p) {
        return false;
    }
    *out = (int64_t)v;
    return true;
}

bool config_parse_json(const char *json, FkConfig *out)
{
    if (json == NULL || out == NULL) {
        return false;
    }
    FkConfig c;
    double min_pct;
    /* The radiator fan is always in AUTO; an old "autoOn":false is ignored. */
    c.auto_on = true;
    if (!read_int64(json, "rev", &c.rev) || !read_bool(json, "acOn", &c.ac_on) ||
        !read_celsius(json, "tOffC", &c.t_off_centi) ||
        !read_celsius(json, "tOnC", &c.t_on_centi) ||
        !read_celsius(json, "tFullC", &c.t_full_centi) ||
        !read_number(json, "minPct", &min_pct)) {
        return false;
    }
    if (min_pct < 1.0 || min_pct > 100.0 || min_pct != floor(min_pct) ||
        c.t_off_centi < FK_FAN_TEMP_LOWEST_CENTI || c.t_full_centi > FK_FAN_TEMP_HIGHEST_CENTI ||
        c.t_off_centi >= c.t_on_centi || c.t_on_centi >= c.t_full_centi) {
        return false;
    }
    c.min_percent = (uint8_t)min_pct;
    *out = c;
    return true;
}

static void put16(uint8_t *p, int16_t value)
{
    const uint16_t v = (uint16_t)value;
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
}

static int16_t get16(const uint8_t *p)
{
    return (int16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

size_t config_encode_ac(const FkConfig *config, uint8_t *out, size_t capacity)
{
    if (config == NULL || out == NULL || capacity < 2) {
        return 0;
    }
    out[0] = config->ac_on ? 1 : 0;
    out[1] = FK_AC_ON_PERCENT; /* Kept by the Master even while OFF. */
    return 2;
}

size_t config_encode_auto(const FkConfig *config, uint8_t *out, size_t capacity)
{
    if (config == NULL || out == NULL || capacity < 16) {
        return 0;
    }
    out[0] = config->auto_on ? 1 : 0;
    memcpy(out + 1, AUTO_TARGET_IEEE, sizeof AUTO_TARGET_IEEE);
    put16(out + 9, config->t_off_centi);
    put16(out + 11, config->t_on_centi);
    put16(out + 13, config->t_full_centi);
    out[15] = config->min_percent;
    return 16;
}

bool config_decode_fan_status(const uint8_t *p, size_t length, FkFanStatus *out)
{
    if (p == NULL || out == NULL || length != 33 || p[0] != APP_UART_PROTOCOL_VERSION) {
        return false;
    }
    out->ac_enabled = p[1] != 0;
    out->ac_requested = p[2];
    out->ac_applied = p[3];
    out->auto_enabled = p[4] != 0;
    out->radiator_duty = p[5];
    out->radiator_reason = p[6];
    out->t_off_centi = get16(p + 22);
    out->t_on_centi = get16(p + 24);
    out->t_full_centi = get16(p + 26);
    out->min_percent = p[28];
    return true;
}

bool config_matches(const FkConfig *c, const FkFanStatus *s)
{
    if (c == NULL || s == NULL || c->ac_on != s->ac_enabled ||
        s->ac_requested != FK_AC_ON_PERCENT || c->auto_on != s->auto_enabled) {
        return false;
    }
    /* Always compare thresholds. Skipping them while AUTO was off marked a new
     * rev "applied" without ever sending it, so threshold edits were lost. */
    return s->t_off_centi == c->t_off_centi && s->t_on_centi == c->t_on_centi &&
           s->t_full_centi == c->t_full_centi && s->min_percent == c->min_percent;
}
