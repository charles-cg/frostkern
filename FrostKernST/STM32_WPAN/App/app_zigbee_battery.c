/* Atomic voltage + estimated alkaline capacity. See app_battery.h wire contract. */
#include <stdint.h>
#include <stdbool.h>
#include "app_common.h"
#include "main.h"
#include "app_zigbee.h"
#include "app_ipc.h"
#include "app_network_config.h"
#include "app_battery.h"
#include "app_zb_report_retry.h"
#include "log_module.h"
#include "task.h"
#include "zigbee.aps.h"
#include "zigbee.nwk.h"
#include "zcl/zcl.h"
#define APP_ZIGBEE_ENDPOINT APP_NETWORK_ENDPOINT
#if APP_IS_MASTER

_Static_assert(APP_SLAVE_COUNT == APP_ZB_REPORT_RETRY_PEERS,
               "Report retry slots must match the Slave count");
_Static_assert(sizeof(uintptr_t) >= sizeof(uint32_t),
               "Callback ticket must fit in uintptr_t");

typedef struct
{
    uint32_t token;
    uint32_t aps_status;
    uint32_t zcl_status;
    uint8_t attribute_status;
    bool accepted;
} AppBatteryReportConfigResult;

static AppZbReportRetry batteryReportRetries;
static QueueHandle_t batteryReportResults = NULL;

#endif

#if APP_IS_MASTER
static void APP_ZIGBEE_BatteryReport(struct ZbZclClusterT *cluster,
    struct ZbZclHeaderT *header, struct ZbApsdeDataIndT *data_ind,
    uint16_t attribute_id, enum ZclDataTypeT data_type,
    const uint8_t *payload, uint16_t length, bool *discard)
{
    (void)cluster; (void)header; (void)discard;
    if (data_ind == NULL || payload == NULL || qZbCommand == NULL ||
        data_ind->src.endpoint != APP_NETWORK_ENDPOINT ||
        data_ind->dst.endpoint != APP_NETWORK_ENDPOINT ||
        attribute_id != APP_ZB_BATTERY_ATTRIBUTE_ID ||
        data_type != ZCL_DATATYPE_UNSIGNED_32BIT || length < 4U) {
        return;
    }
    /* in_len can include subsequent records, as in the temperature fix. */
    uint32_t value = (uint32_t)payload[0] | ((uint32_t)payload[1] << 8U) |
        ((uint32_t)payload[2] << 16U) | ((uint32_t)payload[3] << 24U);
    AppZbCommand command = {0};
    command.type = APP_ZB_COMMAND_BATTERY_RECEIVED;
    command.battery_percent = APP_BATTERY_PERCENT_UNKNOWN;
    command.battery_valid = AppBattery_Decode(value, &command.battery_mv,
                                              &command.battery_percent);
    command.short_address = 0xFFFFU;
    if (data_ind->src.mode == ZB_APSDE_ADDRMODE_EXT) {
        command.ieee_address = data_ind->src.extAddr;
    } else if (data_ind->src.mode == ZB_APSDE_ADDRMODE_SHORT) {
        command.short_address = data_ind->src.nwkAddr;
    } else { return; }
    if (xQueueSend(qZbCommand, &command, 0U) != pdPASS) {
        LOG_ERROR_APP("Battery report dropped: command queue full");
    }
}
#endif

void APP_ZIGBEE_ConfigBatteryEndpoint(void)
{
#if APP_IS_MASTER
    enum ZbZclDirectionT direction = ZCL_DIRECTION_TO_CLIENT;
#else
    enum ZbZclDirectionT direction = ZCL_DIRECTION_TO_SERVER;
#endif
    struct ZbZclClusterT *cluster = ZbZclClusterAlloc(
        stZigbeeAppInfo.pstZigbee, sizeof(struct ZbZclClusterT),
        (enum ZbZclClusterIdT)APP_ZB_BATTERY_CLUSTER_ID, APP_NETWORK_ENDPOINT, direction);
    if (cluster == NULL) { Error_Handler(); return; }
    stZigbeeAppInfo.batteryCluster = cluster;
#if APP_IS_SLAVE
    /* Static lifetime: ZbZclAttrAppendList retains this descriptor. The measured
     * value is reportable but not persistable: never wear Flash per sample. */
    static const struct ZbZclAttrT attrs[] = {{
        .attributeId = APP_ZB_BATTERY_ATTRIBUTE_ID,
        .dataType = ZCL_DATATYPE_UNSIGNED_32BIT,
        .flags = ZCL_ATTR_FLAG_REPORTABLE,
        .reporting = {.interval_min = 2U, .interval_max = 10U}
    }};
    if (ZbZclAttrAppendList(cluster, attrs, ZCL_ATTR_LIST_LEN(attrs)) != ZCL_STATUS_SUCCESS ||
        ZbZclAttrIntegerWrite(cluster, APP_ZB_BATTERY_ATTRIBUTE_ID,
                             APP_ZB_BATTERY_UNKNOWN) != ZCL_STATUS_SUCCESS) {
        ZbZclClusterFree(cluster); stZigbeeAppInfo.batteryCluster = NULL;
        Error_Handler(); return;
    }
#else
    cluster->report = APP_ZIGBEE_BatteryReport;
#endif
    if (ZbZclClusterAttach(cluster) != ZCL_STATUS_SUCCESS ||
        !ZbZclClusterEndpointRegister(cluster)) {
        ZbZclClusterFree(cluster); stZigbeeAppInfo.batteryCluster = NULL;
        Error_Handler(); return;
    }
    LOG_INFO_APP("FrostKern battery cluster 0xFC11 on endpoint %u (mV + estimated percent)",
                 (unsigned int)APP_NETWORK_ENDPOINT);
}

bool APP_ZIGBEE_UpdateBattery(void)
{
#if APP_IS_SLAVE
    AppStatus localStatus;
    if (stZigbeeAppInfo.batteryCluster == NULL || !AppIpc_ReadLocalStatus(&localStatus)) {
        return false;
    }
    uint32_t value = AppBatteryReport_Value(&localStatus.latest_sample, HAL_GetTick());
    enum ZclStatusCodeT status = ZbZclAttrIntegerWrite(
        stZigbeeAppInfo.batteryCluster, APP_ZB_BATTERY_ATTRIBUTE_ID, value);
    if (status != ZCL_STATUS_SUCCESS) {
        LOG_ERROR_APP("Battery attribute update failed: 0x%02X", (unsigned int)status);
    }
    static bool logged;
    static uint32_t lastLog;
    uint32_t now = HAL_GetTick();
    if (!logged || (uint32_t)(now - lastLog) >= 10000U) {
        logged = true; lastLog = now;
        unsigned int bindings = ZbApsBindSrcCount(stZigbeeAppInfo.pstZigbee,
            APP_NETWORK_ENDPOINT, APP_ZB_BATTERY_CLUSTER_ID);
        if (value == APP_ZB_BATTERY_UNKNOWN) {
            LOG_INFO_APP("[ZB-BATTERY SLAVE] V=unavailable bindings=%u", bindings);
        } else {
            LOG_INFO_APP("[ZB-BATTERY SLAVE] V=%u mV percent_code=%u bindings=%u (255=unknown)",
                (unsigned int)(uint16_t)value, (unsigned int)(uint8_t)(value >> 16U), bindings);
        }
    }
    return status == ZCL_STATUS_SUCCESS;
#else
    return false;
#endif
}

#if APP_IS_MASTER

static uint32_t APP_ZIGBEE_ReportRetryNowMs(void)
{
    return (uint32_t)xTaskGetTickCount() * (uint32_t)portTICK_PERIOD_MS;
}

static void APP_ZIGBEE_BatteryReportConfigCallback(
    struct ZbZclCommandRspT *response,
    void *argument)
{
    /* The argument is a request ticket, never a pointer to a stack variable. */
    AppBatteryReportConfigResult result = {0};
    result.token = (uint32_t)(uintptr_t)argument;
    result.aps_status = response != NULL
        ? (uint32_t)response->aps_status : UINT32_MAX;
    result.zcl_status = response != NULL
        ? (uint32_t)response->status : UINT32_MAX;
    result.attribute_status = 0xFFU;

    if (response != NULL && response->payload != NULL && response->length > 0U)
    {
        result.attribute_status = response->payload[0];
    }

    result.accepted =
        response != NULL &&
        response->aps_status == ZB_STATUS_SUCCESS &&
        response->status == ZCL_STATUS_SUCCESS &&
        response->hdr.cmdId == ZCL_COMMAND_CONFIG_REPORTING_RESPONSE &&
        response->payload != NULL &&
        response->length == 1U &&
        response->payload[0] == ZCL_STATUS_SUCCESS;

    /* Callback runs in the ST stack task. Do not call Zigbee APIs or wait here. */
    if (batteryReportResults == NULL ||
        xQueueSend(batteryReportResults, &result, 0U) != pdPASS)
    {
        LOG_ERROR_APP("Battery config response queue full; deadline will recover");
    }
}

static enum ZclStatusCodeT APP_ZIGBEE_SendBatteryReportConfig(
    uint16_t shortAddress,
    uint32_t token)
{
    if (stZigbeeAppInfo.batteryCluster == NULL)
    {
        return ZCL_STATUS_FAILURE;
    }

    struct ZbZclAttrReportConfigT config = {0};
    config.dst.mode = ZB_APSDE_ADDRMODE_SHORT;
    config.dst.endpoint = APP_ZIGBEE_ENDPOINT;
    config.dst.nwkAddr = shortAddress;
    config.num_records = 1U;
    config.record_list[0].direction = ZCL_REPORT_DIRECTION_NORMAL;
    config.record_list[0].attr_id = APP_ZB_BATTERY_ATTRIBUTE_ID;
    config.record_list[0].attr_type = ZCL_DATATYPE_UNSIGNED_32BIT;
    config.record_list[0].min = 2U;
    config.record_list[0].max = 10U;
    config.record_list[0].change = 1.0;

    return ZbZclAttrReportConfigReq(
        stZigbeeAppInfo.batteryCluster,
        &config,
        APP_ZIGBEE_BatteryReportConfigCallback,
        (void *)(uintptr_t)token);
}

#endif

void APP_ZIGBEE_ConfigureBatteryReports(
    uint8_t nodeId,
    uint16_t shortAddress)
{
#if APP_IS_MASTER
    if (nodeId == 0U || nodeId > APP_SLAVE_COUNT ||
        shortAddress == 0U || shortAddress >= 0xFFF8U)
    {
        LOG_ERROR_APP("Invalid battery report config destination");
        return;
    }

    if (batteryReportResults == NULL)
    {
        batteryReportResults = xQueueCreate(
            8U, sizeof(AppBatteryReportConfigResult));
        if (batteryReportResults == NULL)
        {
            Error_Handler();
            return;
        }
        AppZbReportRetry_Init(&batteryReportRetries);
    }

    if (AppZbReportRetry_Schedule(&batteryReportRetries,
            nodeId, shortAddress, APP_ZIGBEE_ReportRetryNowMs()))
    {
        LOG_INFO_APP("Slave %u: battery report config scheduled in 20 s",
                     (unsigned int)nodeId);
    }
#else
    (void)nodeId;
    (void)shortAddress;
#endif
}

void APP_ZIGBEE_ProcessBatteryReportRetries(void)
{
#if APP_IS_MASTER
    if (batteryReportResults == NULL)
    {
        return;
    }

    AppBatteryReportConfigResult result;
    while (xQueueReceive(batteryReportResults, &result, 0U) == pdPASS)
    {
        uint8_t nodeId = AppZbReportRetry_Complete(
            &batteryReportRetries, result.token, result.accepted,
            APP_ZIGBEE_ReportRetryNowMs());
        if (nodeId == 0U)
        {
            continue; /* Old response from a previous attempt or network address. */
        }
        if (result.accepted)
        {
            LOG_INFO_APP("Slave %u: battery report configuration accepted",
                         (unsigned int)nodeId);
        }
        else
        {
            LOG_ERROR_APP("Slave %u: battery report config response failed, APS=%lu ZCL=%lu Attr=%u",
                          (unsigned int)nodeId, (unsigned long)result.aps_status,
                          (unsigned long)result.zcl_status,
                          (unsigned int)result.attribute_status);
        }
    }

    AppZbReportRetryAction action;
    while (AppZbReportRetry_Next(&batteryReportRetries,
                                APP_ZIGBEE_ReportRetryNowMs(), &action))
    {
        if (action.type == APP_ZB_REPORT_ACTION_TIMEOUT)
        {
            LOG_ERROR_APP("Slave %u: battery report config attempt %u timed out",
                          (unsigned int)action.node_id,
                          (unsigned int)action.attempt);
        }
        else if (action.type == APP_ZB_REPORT_ACTION_EXHAUSTED)
        {
            LOG_ERROR_APP("Slave %u: battery report config stopped after 3 attempts",
                          (unsigned int)action.node_id);
        }
        else
        {
            LOG_INFO_APP("Slave %u: battery report config attempt %u/3 to 0x%04X",
                         (unsigned int)action.node_id,
                         (unsigned int)action.attempt,
                         (unsigned int)action.short_address);

            enum ZclStatusCodeT status = APP_ZIGBEE_SendBatteryReportConfig(
                action.short_address, action.token);

            if (status != ZCL_STATUS_SUCCESS)
            {
                LOG_ERROR_APP("Slave %u: battery report config could not be sent, status=%u",
                              (unsigned int)action.node_id,
                              (unsigned int)status);
                (void)AppZbReportRetry_Complete(&batteryReportRetries,
                    action.token, false, APP_ZIGBEE_ReportRetryNowMs());
            }
        }
    }
#endif
}

