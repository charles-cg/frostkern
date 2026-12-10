#ifndef FK_SENSOR_H
#define FK_SENSOR_H

#include <stdbool.h>
#include "fk_link.h"

/* Creates SensorTask. Call once from MX_FREERTOS_Init. */
void fk_sensor_start(void);

/* In app_zigbee_endpoint.c. Fills in the IEEE address and sends the report to
 * the Master. False if the network is not up or the stack refused it. */
bool fk_zb_send_report(fk_link_report_t *report);

/* In app_zigbee_endpoint.c. This board's IEEE address; false until the
 * Zigbee stack exists. Works before the network is up. */
bool fk_zb_own_ieee(uint64_t *ieee);

/* In app_zigbee_endpoint.c. LinkTask calls it after a successful rejoin
 * (a rejoin does not run APP_ZIGBEE_ApplicationStart again). */
void fk_zb_set_link_up(bool up);

#endif /* FK_SENSOR_H */
