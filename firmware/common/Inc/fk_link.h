#ifndef FK_LINK_H
#define FK_LINK_H

/* Slave -> Master report over Zigbee.
 *
 * Sent as one APS data frame from the slave's endpoint to the Master's
 * endpoint FK_LINK_ENDPOINT, Home Automation profile, cluster 0xFC00 (the
 * manufacturer-specific "Frostkern Status" cluster of freertos-plan.md §8).
 * The payload is our own fixed layout, not a ZCL frame, so the Master needs no
 * attribute reporting setup and the slave can sleep between reports.
 *
 * Payload, 20 bytes, little-endian:
 *   [0]      version (FK_LINK_VERSION)
 *   [1]      sequence, +1 per report
 *   [2..9]   slave IEEE address
 *   [10]     flags (FK_LINK_*_VALID)
 *   [11..12] temperature, int16, 0.01 °C
 *   [13..14] flow, uint16, 0.01 L/min
 *   [15..16] battery, uint16, mV
 *   [17..18] fault flags (FK_FAULT_* in fk_types.h)
 *   [19]     mode (fk_mode_t)
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define FK_LINK_ENDPOINT 20U
#define FK_LINK_PROFILE 0x0104U /* Home Automation */
#define FK_LINK_CLUSTER 0xFC00U
#define FK_LINK_VERSION 1U
#define FK_LINK_SIZE 20U

#define FK_LINK_TEMP_VALID (1U << 0)
#define FK_LINK_FLOW_VALID (1U << 1)
#define FK_LINK_BAT_VALID (1U << 2)

typedef struct {
    uint8_t sequence;
    uint64_t ieee;
    uint8_t flags;
    int16_t tempCentiC;
    uint16_t flowCentiLpm;
    uint16_t batteryMv;
    uint16_t faults;
    uint8_t mode;
} fk_link_report_t;

/* Returns FK_LINK_SIZE, or 0 if out is too small. */
size_t fk_link_encode(const fk_link_report_t *report, uint8_t *out, size_t capacity);

/* False if the length or version is wrong. */
bool fk_link_decode(const uint8_t *in, size_t length, fk_link_report_t *report);

#endif /* FK_LINK_H */
