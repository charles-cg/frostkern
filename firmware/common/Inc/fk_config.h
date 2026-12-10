#ifndef FK_CONFIG_H
#define FK_CONFIG_H

/* TASKS */
// ZbAppTask
#define FK_ZB_APP_TASK_PRIO 24U
#define FK_ZB_APP_TASK_STACK_BYTES 3072U

// SupervisorTask
#define FK_SUPERVISOR_TASK_PRIO 16U
#define FK_SUPERVISOR_TASK_STACK_BYTES 1280U

// Bridge Task
#define FK_BRIDGE_TASK_PRIO 20U
#define FK_BRIDGE_TASK_STACK_BYTES 1536U

// Link Task
#define FK_LINK_TASK_PRIO 20U
#define FK_LINK_TASK_STACK_BYTES 1280U

// SensorTask (slave)
#define FK_SENSOR_TASK_PRIO 28U
#define FK_SENSOR_TASK_STACK_BYTES 1536U

// MasterControl and AirTemperature (master)
#define FK_CONTROL_TASK_PRIO 18U
#define FK_CONTROL_TASK_STACK_BYTES 1024U
#define FK_AIR_TASK_PRIO 16U
#define FK_AIR_TASK_STACK_BYTES 1024U

/* TIMING */
#define FK_DIAG_PERIOD_MS 10000U

/* GENERAL */
// Max Slaves
#define FK_MAX_SLAVES 2U

// Rejoin 
#define FK_REJOIN_BACKOFF_MIN_MS 1000U
#define FK_REJOIN_BACKOFF_MAX_MS 60000U
#define FK_REJOIN_TIMEOUT_MS 30000U
#define FK_REJOIN_MAX_ATTEMPTS 5U

/* SLAVE SENSING (freertos-plan.md §7) */
// Active when the loop is warm, Idle when it is cold.
#define FK_ACTIVE_ENTER_CENTI 2500   // >= 25.00 °C: Active
#define FK_ACTIVE_EXIT_CENTI 2300    // <  23.00 °C: back to Idle
#define FK_SAMPLE_ACTIVE_MS 2000U    // NTC + battery + flow every 2 s
#define FK_SAMPLE_IDLE_MS 30000U     // every 30 s
// Idle: 5 V boost and YF-B7 off, except a flow window every 5 min.
#define FK_FLOW_IDLE_EVERY_MS 300000U
#define FK_FLOW_WINDOW_MS 2000U
#define FK_BOOST_SETTLE_MS 50U       // BOOST_EN on, then this, then YFB7_EN
#define FK_YFB7_SETTLE_MS 100U       // YF-B7 powered, then start counting
#define FK_NTC_SETTLE_MS 20U         // NTC_BIAS on, then sample (as FrostKernST)

/* NTC CALIBRATION, one offset per slave board (0.01 °C, added to the raw
 * reading before the IIR filter). Single point, 2026-12-04: both boards in
 * the main container, reference thermometer 16.5 °C; inlet read 20.9 °C,
 * outlet 20.5 °C. A board not listed here gets no offset. */
#define FK_NTC_CAL_INLET_IEEE 0x0080E1FFFE32FC28ULL
#define FK_NTC_CAL_INLET_CENTI (-440)
#define FK_NTC_CAL_OUTLET_IEEE 0x0080E1FFFE32FD70ULL
#define FK_NTC_CAL_OUTLET_CENTI (-400)
// Report on change or at least this often. The Master forces the radiator
// to 100 % when its input is older than 90 s (APP_FAN_INPUT_MAX_AGE_MS),
// so this stays well below that, also in Idle.
#define FK_REPORT_MAX_MS 30000U
#define FK_REPORT_DELTA_CENTI 50     // 0.5 °C
#define FK_REPORT_DELTA_FLOW 50U     // 0.5 L/min
// Fail-safe (freertos-plan.md §10)
#define FK_OVERTEMP_CENTI 8000       // 80 °C
#define FK_OVERTEMP_HYST_CENTI 500
#define FK_NO_FLOW_MS 5000U          // Active, sensor powered, 0 L/min this long

/* MASTER */
#define FK_MASTER_BATTERY_MS 10000U  // PA6 sample period
#define FK_SLAVE_STALE_MS 180000U    // TEMP/FLOW frames say STALE after this

#endif /*FK_CONFIG_H*/
