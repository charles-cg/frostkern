#ifndef FK_MASTER_H
#define FK_MASTER_H

/* Master state: slave reports from Zigbee, the rig fans (A/C on ENA, radiator
 * on ENB in AUTO from the FC18 loop temperature), the A/C air DS18B20 and the
 * Master's own battery. Fan logic ported from FrostKernST app_master_control.c. */

#include <stdbool.h>
#include <stdint.h>

#include "app_fan_policy.h"
#include "fk_link.h"

typedef struct {
    bool used;
    uint8_t nodeId;          /* 1.. in order of first report; the ESP32 keys by IEEE */
    fk_link_report_t last;   /* Latest report */
    uint32_t reportAtMs;     /* When it arrived */
    uint32_t reports;
} fk_slave_t;

typedef struct {
    bool air_seen, air_valid;
    int16_t air_centi;
    uint32_t air_updated_ms;
    bool ac_enabled;
    uint8_t ac_requested, ac_applied;
    AppFanConfig automatic;
    AppFanResult radiator;
    int16_t input_centi;
    uint32_t input_age_ms;
    uint8_t bench_mode;
    bool battery_valid;
    uint16_t battery_mv;
    uint32_t battery_at_ms;
} fk_master_snapshot_t;

/* Creates MasterControl and AirTemperature. Call once from MX_FREERTOS_Init. */
void fk_master_start(void);

/* From the Zigbee stack (APS indication). Copies the report into the table. */
void fk_master_on_report(const fk_link_report_t *report);

/* Network formed (APP_ZIGBEE_ApplicationStart). */
void fk_master_set_network(bool started);
bool fk_master_network_started(void);

/* Slot 0..FK_MAX_SLAVES-1. False if empty. */
bool fk_master_slave(unsigned slot, fk_slave_t *out);

/* SET_AC_FAN / SET_AUTO_FAN / FAN_BENCH payloads. Returns an APP_UART_* code;
 * OK means queued, the applied state shows in FAN_STATUS. */
uint8_t fk_master_queue_command(uint8_t type, const uint8_t *payload, uint8_t length);

bool fk_master_read(fk_master_snapshot_t *out);

uint32_t fk_now_ms(void);

#endif /* FK_MASTER_H */
