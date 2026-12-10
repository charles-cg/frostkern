/* BridgeTask: binary frames to and from the ESP32 on USART2 (PA12 TX,
 * PA11 RX, 115200 8N1). Frame format and payloads are FrostKernST's
 * (app_uart_bridge.c), so the ESP32 station parses them unchanged. New here:
 * APP_UART_TELEMETRY_BATTERY (0x15), one per node. */

#include "fk_bridge.h"

#include <string.h>

#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"

#include "app_conf.h"
#include "app_uart_protocol.h"
#include "app_zigbee.h"
#include "fk_config.h"
#include "fk_master.h"
#include "fk_sensor_math.h"
#include "log_module.h"
#include "main.h"

#if (CFG_LPM_LEVEL != 0)
#error "The UART bridge needs CFG_LPM_LEVEL 0 on the Master (no Stop-mode UART wakeup)."
#endif
#if (USE_HAL_UART_REGISTER_CALLBACKS != 1)
#error "The UART bridge needs USE_HAL_UART_REGISTER_CALLBACKS 1."
#endif

#define RX_QUEUE_LENGTH 256U
#define PUBLICATION_MS 1000U
#define RX_FRAME_GAP_MS 100U
#define TX_TIMEOUT_MS 100U
#define AIR_STALE_MS 5000U

/* USART2 is not in the .ioc yet: set up here (clock, pins, IRQ handler). */
UART_HandleTypeDef huart2;

static QueueHandle_t rxQueue;
static TaskHandle_t bridgeTask;
static uint8_t rxByte;
static uint8_t txBuffer[APP_UART_MAX_FRAME];
static volatile bool rxRestart;
static volatile uint32_t rxDropped;
static volatile uint32_t uartErrors;
static uint32_t txErrors;
static uint8_t txSequence;
static uint64_t announced[FK_MAX_SLAVES];
static AppUartParser parser;

void USART2_IRQHandler(void)
{
    HAL_UART_IRQHandler(&huart2);
}

static void Put16(uint8_t *out, uint16_t v)
{
    out[0] = (uint8_t)v;
    out[1] = (uint8_t)(v >> 8U);
}

static void Put32(uint8_t *out, uint32_t v)
{
    for (unsigned i = 0U; i < 4U; ++i) {
        out[i] = (uint8_t)(v >> (8U * i));
    }
}

/* IEEE goes big-endian on the wire: the ESP32 prints the bytes in order. */
static void PutIeee(uint8_t *out, uint64_t ieee)
{
    for (unsigned i = 0U; i < 8U; ++i) {
        out[i] = (uint8_t)(ieee >> (56U - 8U * i));
    }
}

static bool Usart2Init(void)
{
    RCC_PeriphCLKInitTypeDef clk = {0};
    clk.PeriphClockSelection = RCC_PERIPHCLK_USART2;
    clk.Usart2ClockSelection = RCC_USART2CLKSOURCE_PCLK1;
    if (HAL_RCCEx_PeriphCLKConfig(&clk) != HAL_OK) {
        return false;
    }
    __HAL_RCC_USART2_CLK_ENABLE();
    __HAL_RCC_GPIOA_CLK_ENABLE();
    GPIO_InitTypeDef gpio = {0};
    gpio.Pin = GPIO_PIN_11 | GPIO_PIN_12;
    gpio.Mode = GPIO_MODE_AF_PP;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    gpio.Alternate = GPIO_AF3_USART2;
    HAL_GPIO_Init(GPIOA, &gpio);

    huart2.Instance = USART2;
    huart2.Init.BaudRate = 115200;
    huart2.Init.WordLength = UART_WORDLENGTH_8B;
    huart2.Init.StopBits = UART_STOPBITS_1;
    huart2.Init.Parity = UART_PARITY_NONE;
    huart2.Init.Mode = UART_MODE_TX_RX;
    huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart2.Init.OverSampling = UART_OVERSAMPLING_16;
    huart2.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
    huart2.Init.ClockPrescaler = UART_PRESCALER_DIV1;
    huart2.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
    if (HAL_UART_Init(&huart2) != HAL_OK ||
        HAL_UARTEx_SetTxFifoThreshold(&huart2, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK ||
        HAL_UARTEx_SetRxFifoThreshold(&huart2, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK ||
        HAL_UARTEx_DisableFifoMode(&huart2) != HAL_OK) {
        return false;
    }
    /* IRQ 8: may call FreeRTOS FromISR APIs (max syscall priority 5). */
    HAL_NVIC_SetPriority(USART2_IRQn, 8U, 0U);
    HAL_NVIC_EnableIRQ(USART2_IRQn);
    return true;
}

static void RxComplete(UART_HandleTypeDef *uart)
{
    BaseType_t woken = pdFALSE;
    if (uart != &huart2) {
        return;
    }
    if (xQueueSendFromISR(rxQueue, &rxByte, &woken) != pdPASS) {
        ++rxDropped;
        rxRestart = true;
    }
    if (HAL_UART_Receive_IT(&huart2, &rxByte, 1U) != HAL_OK) {
        rxRestart = true;
    }
    portYIELD_FROM_ISR(woken);
}

static void TxComplete(UART_HandleTypeDef *uart)
{
    BaseType_t woken = pdFALSE;
    if (uart == &huart2 && bridgeTask != NULL) {
        vTaskNotifyGiveFromISR(bridgeTask, &woken);
    }
    portYIELD_FROM_ISR(woken);
}

static void UartError(UART_HandleTypeDef *uart)
{
    if (uart == &huart2) {
        ++uartErrors;
        rxRestart = true;
    }
}

static void RestartReception(void)
{
    HAL_NVIC_DisableIRQ(USART2_IRQn);
    rxRestart = false;
    (void)HAL_UART_AbortReceive(&huart2);
    __HAL_UART_CLEAR_FLAG(&huart2, UART_CLEAR_PEF | UART_CLEAR_FEF | UART_CLEAR_NEF | UART_CLEAR_OREF);
    __HAL_UART_SEND_REQ(&huart2, UART_RXDATA_FLUSH_REQUEST);
    (void)xQueueReset(rxQueue);
    AppUartParser_Reset(&parser);
    if (HAL_UART_Receive_IT(&huart2, &rxByte, 1U) != HAL_OK) {
        rxRestart = true;
    }
    HAL_NVIC_EnableIRQ(USART2_IRQn);
}

static bool SendFrame(uint8_t type, uint8_t sequence, const uint8_t *payload, size_t length)
{
    const size_t size = AppUart_Encode(type, sequence, payload, length, txBuffer, sizeof txBuffer);
    if (size == 0U) {
        ++txErrors;
        return false;
    }
    (void)ulTaskNotifyTake(pdTRUE, 0U);
    if (HAL_UART_Transmit_IT(&huart2, txBuffer, (uint16_t)size) != HAL_OK) {
        ++txErrors;
        return false;
    }
    if (ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(TX_TIMEOUT_MS)) == 0U) {
        (void)HAL_UART_AbortTransmit(&huart2);
        ++txErrors;
        return false;
    }
    return true;
}

static void Reply(const AppUartFrame *request, uint8_t error)
{
    const uint8_t payload[2] = {request->type, error};
    (void)SendFrame(error == APP_UART_OK_QUEUED ? APP_UART_ACK : APP_UART_NACK, request->sequence,
                    payload, sizeof payload);
}

static void HandleFrame(const AppUartFrame *frame)
{
    if (frame->type == APP_UART_ACK || frame->type == APP_UART_NACK) {
        return; /* Never acknowledge an acknowledgement. */
    }
    if (frame->type == APP_UART_PING) {
        if (frame->length != 0U) {
            Reply(frame, APP_UART_ERR_LENGTH);
            return;
        }
        uint8_t payload[6] = {APP_UART_PROTOCOL_VERSION, 0U};
        payload[1] = fk_master_network_started() ? 1U : 0U;
        Put32(&payload[2], fk_now_ms());
        (void)SendFrame(APP_UART_PONG, frame->sequence, payload, sizeof payload);
        return;
    }
    if (frame->type == APP_UART_PERMIT_JOIN) {
        if (frame->length != 1U) {
            Reply(frame, APP_UART_ERR_LENGTH);
        } else if (frame->payload[0] == 255U) {
            Reply(frame, APP_UART_ERR_VALUE); /* 255 = forever: not allowed */
        } else if (!fk_master_network_started()) {
            Reply(frame, APP_UART_ERR_NOT_READY);
        } else {
            LOG_INFO_APP("Bridge: permit join %u s", (unsigned)frame->payload[0]);
            APP_ZIGBEE_PermitJoin(frame->payload[0]);
            Reply(frame, APP_UART_OK_QUEUED);
        }
        return;
    }
    if (frame->type == APP_UART_SET_AC_FAN || frame->type == APP_UART_SET_AUTO_FAN ||
        frame->type == APP_UART_FAN_BENCH) {
        Reply(frame, fk_master_queue_command(frame->type, frame->payload, frame->length));
        return;
    }
    /* SET_SETPOINT: the rig fans live on the Master, nothing to forward. */
    Reply(frame, APP_UART_ERR_UNSUPPORTED);
}

static void PublishHeartbeat(void)
{
    uint8_t payload[22] = {APP_UART_PROTOCOL_VERSION, 0U};
    payload[1] = fk_master_network_started() ? 1U : 0U;
    Put32(&payload[2], fk_now_ms());
    Put32(&payload[6], rxDropped);
    Put32(&payload[10], uartErrors);
    Put32(&payload[14], parser.crc_errors);
    Put32(&payload[18], txErrors);
    (void)SendFrame(APP_UART_HEARTBEAT, txSequence++, payload, sizeof payload);
}

static uint8_t ReadingFlags(bool seen, bool stale, bool valid)
{
    return (uint8_t)((valid ? APP_UART_TEMP_VALID : 0U) | (stale ? APP_UART_TEMP_STALE : 0U) |
                     (seen ? APP_UART_TEMP_REPORT_SEEN : 0U));
}

/* BATTERY 0x15, 22 bytes, the layout the ESP32 station expects:
 * version, node_id (0 = Master), IEEE (8, BE), flags, mV (LE), percent,
 * updated_at_ms (LE), age_ms (LE). Percent assumes 4 alkaline AA in series;
 * APP_UART_BATTERY_PERCENT_UNKNOWN when the reading is not valid. */
static void PublishBattery(uint8_t nodeId, uint64_t ieee, bool stale, bool valid, uint16_t mv,
                           uint32_t updatedMs, uint32_t ageMs)
{
    uint8_t payload[22] = {APP_UART_PROTOCOL_VERSION, nodeId};
    PutIeee(&payload[2], ieee);
    payload[10] = ReadingFlags(true, stale, valid);
    Put16(&payload[11], valid ? mv : 0U);
    payload[13] = valid ? fk_battery_percent_4aa(mv) : APP_UART_BATTERY_PERCENT_UNKNOWN;
    Put32(&payload[14], updatedMs);
    Put32(&payload[18], ageMs);
    (void)SendFrame(APP_UART_TELEMETRY_BATTERY, txSequence++, payload, sizeof payload);
}

static void PublishSlave(unsigned slot)
{
    fk_slave_t s;
    if (!fk_master_slave(slot, &s)) {
        return;
    }
    const uint64_t ieee = s.last.ieee;
    if (announced[slot] != ieee) {
        uint8_t joined[10] = {APP_UART_PROTOCOL_VERSION, s.nodeId};
        PutIeee(&joined[2], ieee);
        if (SendFrame(APP_UART_DEVICE_JOINED, txSequence++, joined, sizeof joined)) {
            announced[slot] = ieee;
        }
    }

    const uint32_t age = fk_now_ms() - s.reportAtMs;
    const bool stale = age > FK_SLAVE_STALE_MS;

    /* TEMP 0x10, 21 bytes */
    uint8_t temp[21] = {APP_UART_PROTOCOL_VERSION, s.nodeId};
    PutIeee(&temp[2], ieee);
    const bool tempValid = !stale && (s.last.flags & FK_LINK_TEMP_VALID) != 0U;
    temp[10] = ReadingFlags(true, stale, tempValid);
    Put16(&temp[11], tempValid ? (uint16_t)s.last.tempCentiC : 0U);
    Put32(&temp[13], s.reportAtMs);
    Put32(&temp[17], age);
    (void)SendFrame(APP_UART_TELEMETRY_TEMP, txSequence++, temp, sizeof temp);

    /* FLOW 0x12, 23 bytes, mL/min */
    uint8_t flow[23] = {APP_UART_PROTOCOL_VERSION, s.nodeId};
    PutIeee(&flow[2], ieee);
    const bool flowValid = !stale && (s.last.flags & FK_LINK_FLOW_VALID) != 0U;
    flow[10] = ReadingFlags(true, stale, flowValid);
    Put32(&flow[11], flowValid ? (uint32_t)s.last.flowCentiLpm * 10U : 0U);
    Put32(&flow[15], s.reportAtMs);
    Put32(&flow[19], age);
    (void)SendFrame(APP_UART_TELEMETRY_FLOW, txSequence++, flow, sizeof flow);

    PublishBattery(s.nodeId, ieee, stale, !stale && (s.last.flags & FK_LINK_BAT_VALID) != 0U,
                   s.last.batteryMv, s.reportAtMs, age);
}

static void PublishMaster(void)
{
    fk_master_snapshot_t s;
    if (!fk_master_read(&s)) {
        return;
    }
    const uint32_t now = fk_now_ms();

    /* MASTER_AIR 0x13, 12 bytes */
    const uint32_t age = s.air_seen ? now - s.air_updated_ms : UINT32_MAX;
    const bool airValid = s.air_seen && s.air_valid && age <= AIR_STALE_MS;
    uint8_t air[12] = {APP_UART_PROTOCOL_VERSION, 0U};
    air[1] = ReadingFlags(s.air_seen, s.air_seen && age > AIR_STALE_MS, airValid);
    Put16(air + 2, airValid ? (uint16_t)s.air_centi : 0U);
    Put32(air + 4, s.air_updated_ms);
    Put32(air + 8, age);
    (void)SendFrame(APP_UART_MASTER_AIR, txSequence++, air, sizeof air);

    /* FAN_STATUS 0x14, 33 bytes */
    uint8_t fans[33] = {APP_UART_PROTOCOL_VERSION};
    fans[1] = s.ac_enabled;
    fans[2] = s.ac_requested;
    fans[3] = s.ac_applied;
    fans[4] = s.automatic.enabled;
    fans[5] = s.radiator.duty;
    fans[6] = (uint8_t)s.radiator.reason;
    fans[7] = s.bench_mode;
    PutIeee(fans + 8, s.automatic.target_ieee);
    Put16(fans + 16, (uint16_t)s.input_centi);
    Put32(fans + 18, s.input_age_ms);
    Put16(fans + 22, (uint16_t)s.automatic.off_centi);
    Put16(fans + 24, (uint16_t)s.automatic.on_centi);
    Put16(fans + 26, (uint16_t)s.automatic.full_centi);
    fans[28] = s.automatic.minimum_percent;
    Put32(fans + 29, APP_FAN_PWM_HZ);
    (void)SendFrame(APP_UART_FAN_STATUS, txSequence++, fans, sizeof fans);

    /* BATTERY 0x15 for the Master itself: node 0 */
    PublishBattery(0U, stZigbeeAppInfo.dlExtendedAddress, false, s.battery_valid, s.battery_mv,
                   s.battery_at_ms, now - s.battery_at_ms);
}

static void BridgeTask(void *argument)
{
    (void)argument;
    AppUartParser_Init(&parser);
    if (!Usart2Init() ||
        HAL_UART_RegisterCallback(&huart2, HAL_UART_RX_COMPLETE_CB_ID, RxComplete) != HAL_OK ||
        HAL_UART_RegisterCallback(&huart2, HAL_UART_TX_COMPLETE_CB_ID, TxComplete) != HAL_OK ||
        HAL_UART_RegisterCallback(&huart2, HAL_UART_ERROR_CB_ID, UartError) != HAL_OK) {
        LOG_ERROR_APP("Bridge: USART2 init failed");
        Error_Handler();
    }
    RestartReception();

    /* ESP32 power: 5 V boost first, then its TPS22918 load switch on PB7. */
    HAL_GPIO_WritePin(BOOST_EN_GPIO_Port, BOOST_EN_Pin, GPIO_PIN_SET);
    vTaskDelay(pdMS_TO_TICKS(50U));
    HAL_GPIO_WritePin(ESP32_EN_GPIO_Port, ESP32_EN_Pin, GPIO_PIN_SET);

    TickType_t lastPublication = xTaskGetTickCount();
    TickType_t lastByte = lastPublication;
    for (;;) {
        if (rxRestart) {
            RestartReception();
        }
        uint8_t byte;
        if (xQueueReceive(rxQueue, &byte, pdMS_TO_TICKS(10U)) == pdPASS) {
            const TickType_t now = xTaskGetTickCount();
            if ((TickType_t)(now - lastByte) >= pdMS_TO_TICKS(RX_FRAME_GAP_MS)) {
                AppUartParser_Reset(&parser);
            }
            lastByte = now;
            AppUartParser_Push(&parser, byte);
            AppUartFrame frame;
            while (AppUartParser_Next(&parser, &frame)) {
                HandleFrame(&frame);
            }
        }
        const TickType_t now = xTaskGetTickCount();
        if ((TickType_t)(now - lastPublication) >= pdMS_TO_TICKS(PUBLICATION_MS)) {
            lastPublication = now;
            PublishHeartbeat();
            PublishMaster();
            for (unsigned slot = 0U; slot < FK_MAX_SLAVES; ++slot) {
                PublishSlave(slot);
            }
        }
    }
}

TaskHandle_t fk_bridge_start(void)
{
    rxQueue = xQueueCreate(RX_QUEUE_LENGTH, sizeof(uint8_t));
    if (rxQueue == NULL ||
        xTaskCreate(BridgeTask, "BridgeTask", FK_BRIDGE_TASK_STACK_BYTES / sizeof(StackType_t), NULL,
                    FK_BRIDGE_TASK_PRIO, &bridgeTask) != pdPASS) {
        Error_Handler();
    }
    return bridgeTask;
}
