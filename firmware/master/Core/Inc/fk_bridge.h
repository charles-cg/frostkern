#ifndef FK_BRIDGE_H
#define FK_BRIDGE_H

#include "FreeRTOS.h"
#include "task.h"

/* Creates BridgeTask (USART2 to the ESP32). Call once from MX_FREERTOS_Init. */
TaskHandle_t fk_bridge_start(void);

#endif /* FK_BRIDGE_H */
