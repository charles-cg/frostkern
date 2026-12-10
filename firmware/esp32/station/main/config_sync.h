/* App settings (Firebase /config) <-> Ximena's fan frames on the Master.
 *
 *   /config  --SET_AC_FAN (0x22)--->  A/C fan (ENA): on/off, sent at 100 %
 *           --SET_AUTO_FAN (0x23)->  radiator fan (ENB): AUTO from FC18's temp
 *   FAN_STATUS (0x14), every 1 s  ->  what the Master is really applying
 *
 * Pure logic, no ESP-IDF calls, so it builds and is tested on the host
 * (test/run.sh). frostkern_main.c does the HTTP and UART parts.
 */
#ifndef FROSTKERN_CONFIG_SYNC_H
#define FROSTKERN_CONFIG_SYNC_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Same rules as AppFanConfig_Valid() in FrostKernST/Core/Src/app_fan_policy.c. */
#define FK_FAN_TEMP_LOWEST_CENTI (-4000)
#define FK_FAN_TEMP_HIGHEST_CENTI 12500
/* The A/C fan is on/off only; ON is sent as 100 % duty. */
#define FK_AC_ON_PERCENT 100

typedef struct {
    int64_t rev;          /* Changes on every app write (server timestamp). */
    bool ac_on;           /* A/C fan (ENA). */
    bool auto_on;         /* Radiator fan AUTO (ENB). */
    int16_t t_off_centi;  /* AUTO: fan stops at or below this. */
    int16_t t_on_centi;   /* AUTO: fan starts (from stopped) at this. */
    int16_t t_full_centi; /* AUTO: 100 % at or above this. */
    uint8_t min_percent;  /* AUTO: duty at T_ON, 1..100. */
} FkConfig;

/* The parts of FAN_STATUS (0x14, LEN=33) that config sync compares. */
typedef struct {
    bool ac_enabled;
    uint8_t ac_requested;
    uint8_t ac_applied;
    bool auto_enabled;
    uint8_t radiator_duty;
    uint8_t radiator_reason; /* AppFanReason: 0 off, 1 cool, 2 regulating, 3 no input, 4 bench. */
    int16_t t_off_centi, t_on_centi, t_full_centi;
    uint8_t min_percent;
} FkFanStatus;

/* Parses the /config JSON the app writes, e.g.
 *   {"acOn":true,"autoOn":true,"minPct":30,"rev":1764200000000,
 *    "tOffC":25,"tOnC":30,"tFullC":40.5}
 * autoOn is ignored: the radiator fan is always AUTO (auto_on = true).
 * Returns false if a key is missing, a value has the wrong type, or the
 * thresholds break the Master's rules (off < on < full, -40..125 C, 1..100 %). */
bool config_parse_json(const char *json, FkConfig *out);

/* SET_AC_FAN payload, 2 bytes: enabled, percent. Returns 2. */
size_t config_encode_ac(const FkConfig *config, uint8_t *out, size_t capacity);

/* SET_AUTO_FAN payload, 16 bytes: enabled, target IEEE (FC28), off, on, full, min.
 * Returns 16. */
size_t config_encode_auto(const FkConfig *config, uint8_t *out, size_t capacity);

/* Decodes a FAN_STATUS payload. False on a wrong length or version. */
bool config_decode_fan_status(const uint8_t *payload, size_t length, FkFanStatus *out);

/* True when the Master already applies everything in config. */
bool config_matches(const FkConfig *config, const FkFanStatus *status);

#endif
