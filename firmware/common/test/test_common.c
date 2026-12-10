/* Host tests for the pure modules in common/. Run: sh test/run.sh */
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "app_fan_policy.h"
#include "app_uart_protocol.h"
#include "fk_link.h"
#include "fk_sensor_math.h"

static void test_link(void)
{
    fk_link_report_t in = {.sequence = 7, .ieee = 0x0080E1FFFE32FC18ULL, .flags = 7,
                           .tempCentiC = -1234, .flowCentiLpm = 1050, .batteryMv = 3700,
                           .faults = 0x0102, .mode = 1};
    uint8_t buf[FK_LINK_SIZE];
    assert(fk_link_encode(&in, buf, sizeof buf - 1) == 0);
    assert(fk_link_encode(&in, buf, sizeof buf) == FK_LINK_SIZE);
    fk_link_report_t out;
    assert(fk_link_decode(buf, sizeof buf, &out));
    assert(out.sequence == 7 && out.ieee == in.ieee && out.flags == 7);
    assert(out.tempCentiC == -1234 && out.flowCentiLpm == 1050 && out.batteryMv == 3700);
    assert(out.faults == 0x0102 && out.mode == 1);
    assert(!fk_link_decode(buf, sizeof buf - 1, &out));
    buf[0] = 2;
    assert(!fk_link_decode(buf, sizeof buf, &out));
}

static void test_ntc(void)
{
    int16_t c = 0;
    assert(!fk_ntc_centi_celsius(0, &c));
    assert(!fk_ntc_centi_celsius(4095, &c));
    /* 25 °C: R = 50 k, raw = 4095 × 50 / 72 = 2844. */
    assert(fk_ntc_centi_celsius(2844, &c));
    assert(c > 2490 && c < 2510);
    /* Hotter means lower resistance, so a lower reading. */
    int16_t hot = 0;
    assert(fk_ntc_centi_celsius(1500, &hot) && hot > c);
}

static void test_battery(void)
{
    assert(fk_battery_mv(0) == 0);
    assert(fk_battery_mv(4095) == 9900);
    /* 3.7 V cell: 1233 mV at the pin = raw 1530. */
    uint16_t mv = fk_battery_mv(1530);
    assert(mv > 3690 && mv < 3710);
}

static void test_battery_percent(void)
{
    assert(fk_battery_percent_4aa(6600) == 100); /* fresh, above the top */
    assert(fk_battery_percent_4aa(6320) == 100);
    assert(fk_battery_percent_4aa(6000) == 80);
    assert(fk_battery_percent_4aa(5800) == 68);  /* halfway 80..55, rounded */
    assert(fk_battery_percent_4aa(4400) == 5);
    assert(fk_battery_percent_4aa(4000) == 0);
    assert(fk_battery_percent_4aa(0) == 0);
    for (uint16_t mv = 3900; mv < 6500; mv += 10) { /* never rises as mV falls */
        assert(fk_battery_percent_4aa(mv) <= fk_battery_percent_4aa(mv + 10));
    }
}

static void test_ntc_offset(void)
{
    assert(fk_ntc_offset_centi(0x0080E1FFFE32FC28ULL) == -440); /* inlet */
    assert(fk_ntc_offset_centi(0x0080E1FFFE32FD70ULL) == -400); /* outlet */
    assert(fk_ntc_offset_centi(0x0080E1FFFE32FC18ULL) == 0);    /* not calibrated */
    assert(fk_ntc_offset_centi(0) == 0);
}

static void test_iir(void)
{
    fk_iir_t f = {0};
    assert(fk_iir_step(&f, 2000) == 2000); /* first reading seeds the filter */
    assert(fk_iir_step(&f, 2400) == 2100); /* 2000 + 0.25 * 400 */
    assert(fk_iir_step(&f, 2400) == 2175); /* 2100 + 0.25 * 300 */
    for (int i = 0; i < 60; ++i) {
        (void)fk_iir_step(&f, 2400);
    }
    assert(fk_iir_step(&f, 2400) == 2400); /* settles on a steady input */
    fk_iir_t n = {0};
    assert(fk_iir_step(&n, -500) == -500);
    assert(fk_iir_step(&n, -100) == -400); /* negative temperatures too */
}

static void test_flow(void)
{
    assert(fk_flow_centi_lpm(10, 0) == 0);
    assert(fk_flow_centi_lpm(0, 2000) == 0);
    /* 11 Hz = 1 L/min: 22 pulses in 2 s. */
    assert(fk_flow_centi_lpm(22, 2000) == 100);
    assert(fk_flow_centi_lpm(231, 2000) == 1050);
    assert(fk_flow_centi_lpm(10000000, 1) == UINT16_MAX);
}

static void test_uart_roundtrip(void)
{
    uint8_t payload[22] = {1, 0}; /* BATTERY 0x15 */
    uint8_t frame[APP_UART_MAX_FRAME];
    size_t n = AppUart_Encode(APP_UART_TELEMETRY_BATTERY, 9, payload, sizeof payload, frame, sizeof frame);
    assert(n == sizeof payload + 6U);
    AppUartParser p;
    AppUartParser_Init(&p);
    AppUartParser_Push(&p, 0x00); /* noise */
    for (size_t i = 0; i < n; ++i) {
        AppUartParser_Push(&p, frame[i]);
    }
    AppUartFrame f;
    assert(AppUartParser_Next(&p, &f));
    assert(f.type == APP_UART_TELEMETRY_BATTERY && f.sequence == 9 && f.length == sizeof payload);
}

static void test_fan_policy(void)
{
    AppFanConfig c = {true, 1, 2500, 3000, 4000, 40};
    assert(AppFanConfig_Valid(&c));
    AppFanResult r = AppFan_Evaluate(&c, false, true, 2900, 0);
    assert(!r.running && r.reason == APP_FAN_COOL);
    r = AppFan_Evaluate(&c, false, true, 3500, 0);
    assert(r.running && r.duty == 70);
    r = AppFan_Evaluate(&c, true, true, 3500, APP_FAN_INPUT_MAX_AGE_MS + 1);
    assert(r.duty == 100 && r.reason == APP_FAN_NO_FRESH_INPUT);
}

int main(void)
{
    test_link();
    test_ntc();
    test_battery();
    test_battery_percent();
    test_iir();
    test_ntc_offset();
    test_flow();
    test_uart_roundtrip();
    test_fan_policy();
    puts("common: all tests passed");
    return 0;
}
