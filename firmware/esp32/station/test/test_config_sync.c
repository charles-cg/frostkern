/* Host test for config_sync.c: run with ./run.sh (no ESP-IDF needed). */
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "app_uart_protocol.h"
#include "config_sync.h"

#define VALID_JSON                                                                      \
    "{\"acOn\":true,\"autoOn\":true,\"minPct\":30,\"rev\":1764200000123,\"tFullC\":40.5," \
    "\"tOffC\":25,\"tOnC\":30}"

int main(void)
{
    FkConfig c;
    /* What the app writes (keys come back sorted from Firebase). */
    assert(config_parse_json(VALID_JSON, &c));
    assert(c.rev == 1764200000123LL && c.ac_on && c.auto_on && c.min_percent == 30);
    assert(c.t_off_centi == 2500 && c.t_on_centi == 3000 && c.t_full_centi == 4050);

    /* Spaces, other order, false, negative and 0.01 C rounding. */
    assert(config_parse_json("{ \"tOnC\": 12.3, \"tOffC\" : -5, \"tFullC\": 125, \"acOn\": false,"
                             " \"autoOn\": false, \"minPct\": 100, \"rev\": 7 }",
                             &c));
    assert(!c.ac_on && c.auto_on && c.rev == 7 /* always AUTO */ && c.min_percent == 100);
    assert(c.t_off_centi == -500 && c.t_on_centi == 1230 && c.t_full_centi == 12500);

    /* Rejected: missing key, wrong type, order, range, percent, not JSON. */
    const char *bad[] = {
        "{\"acOn\":true,\"autoOn\":true,\"minPct\":30,\"rev\":1,\"tFullC\":40,\"tOffC\":25}",
        "{\"acOn\":true,\"minPct\":30,\"tFullC\":40,\"tOffC\":25,\"tOnC\":30}", /* no rev */
        "{\"acOn\":1,\"autoOn\":true,\"minPct\":30,\"rev\":1,\"tFullC\":40,\"tOffC\":25,\"tOnC\":30}",
        "{\"acOn\":true,\"autoOn\":true,\"minPct\":30,\"rev\":1,\"tFullC\":40,\"tOffC\":30,\"tOnC\":30}",
        "{\"acOn\":true,\"autoOn\":true,\"minPct\":30,\"rev\":1,\"tFullC\":30,\"tOffC\":25,\"tOnC\":30}",
        "{\"acOn\":true,\"autoOn\":true,\"minPct\":30,\"rev\":1,\"tFullC\":125.01,\"tOffC\":25,\"tOnC\":30}",
        "{\"acOn\":true,\"autoOn\":true,\"minPct\":30,\"rev\":1,\"tFullC\":40,\"tOffC\":-40.01,\"tOnC\":30}",
        "{\"acOn\":true,\"autoOn\":true,\"minPct\":0,\"rev\":1,\"tFullC\":40,\"tOffC\":25,\"tOnC\":30}",
        "{\"acOn\":true,\"autoOn\":true,\"minPct\":101,\"rev\":1,\"tFullC\":40,\"tOffC\":25,\"tOnC\":30}",
        "{\"acOn\":true,\"autoOn\":true,\"minPct\":30.5,\"rev\":1,\"tFullC\":40,\"tOffC\":25,\"tOnC\":30}",
        "{\"acOn\":true,\"autoOn\":true,\"minPct\":30,\"rev\":1,\"tFullC\":\"40\",\"tOffC\":25,\"tOnC\":30}",
        "null",
        "",
    };
    for (size_t i = 0; i < sizeof bad / sizeof bad[0]; ++i) {
        assert(!config_parse_json(bad[i], &c));
    }
    assert(!config_parse_json(NULL, &c));

    /* SET_AC_FAN: enabled, 100 %. */
    assert(config_parse_json(VALID_JSON, &c));
    uint8_t ac[2];
    assert(config_encode_ac(&c, ac, sizeof ac) == 2 && ac[0] == 1 && ac[1] == 100);
    c.ac_on = false;
    assert(config_encode_ac(&c, ac, sizeof ac) == 2 && ac[0] == 0 && ac[1] == 100);
    assert(config_encode_ac(&c, ac, 1) == 0);

    /* SET_AUTO_FAN: the same 16 bytes as Ximena's "AUTO 2500 3000 4050 30". */
    uint8_t au[16];
    assert(config_encode_auto(&c, au, sizeof au) == 16);
    const uint8_t want[16] = {1,    0x00, 0x80, 0xE1, 0xFF, 0xFE, 0x32, 0xFC,
                              0x28, 0xC4, 0x09, 0xB8, 0x0B, 0xD2, 0x0F, 30};
    assert(memcmp(au, want, sizeof want) == 0);
    assert(config_encode_auto(&c, au, 15) == 0);

    /* The encoded frame decodes back through the shared codec. */
    uint8_t frame[APP_UART_MAX_FRAME];
    const size_t n = AppUart_Encode(APP_UART_SET_AUTO_FAN, 9, au, 16, frame, sizeof frame);
    AppUartParser parser;
    AppUartParser_Init(&parser);
    for (size_t i = 0; i < n; ++i) {
        AppUartParser_Push(&parser, frame[i]);
    }
    AppUartFrame f;
    assert(AppUartParser_Next(&parser, &f));
    assert(f.type == APP_UART_SET_AUTO_FAN && f.sequence == 9 && f.length == 16);

    /* FAN_STATUS as PublishMaster() builds it: AC on 100 %, AUTO 25/30/40.5 min 30. */
    uint8_t fs[33] = {APP_UART_PROTOCOL_VERSION, 1, 100, 100, 1, 55, 2, 0};
    memcpy(fs + 8, want + 1, 8);
    fs[22] = 0xC4; fs[23] = 0x09; fs[24] = 0xB8; fs[25] = 0x0B; fs[26] = 0xD2; fs[27] = 0x0F;
    fs[28] = 30;
    FkFanStatus s;
    assert(!config_decode_fan_status(fs, 32, &s));
    fs[0] = 2;
    assert(!config_decode_fan_status(fs, 33, &s));
    fs[0] = APP_UART_PROTOCOL_VERSION;
    assert(config_decode_fan_status(fs, 33, &s));
    assert(s.ac_enabled && s.ac_requested == 100 && s.auto_enabled && s.radiator_duty == 55);
    assert(s.radiator_reason == 2 && s.t_on_centi == 3000 && s.min_percent == 30);

    assert(config_parse_json(VALID_JSON, &c));
    assert(config_matches(&c, &s));
    c.ac_on = false;
    assert(!config_matches(&c, &s)); /* A/C differs. */
    c.ac_on = true;
    c.t_on_centi = 3100;
    assert(!config_matches(&c, &s)); /* Threshold differs while AUTO on. */
    c.t_on_centi = 3000;
    s.t_full_centi = 3500;
    assert(!config_matches(&c, &s)); /* Master still has old thresholds: resend. */
    s.t_full_centi = 4050;
    s.ac_requested = 40;
    assert(!config_matches(&c, &s)); /* Someone set another A/C %: resend 100. */

    /* Master just rebooted: everything off, zero thresholds. */
    memset(&s, 0, sizeof s);
    assert(config_parse_json(VALID_JSON, &c));
    assert(!config_matches(&c, &s));

    puts("config_sync: parse, reject, AC/AUTO encode, FAN_STATUS decode and match passed.");
    return 0;
}
