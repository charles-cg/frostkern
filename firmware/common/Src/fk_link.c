#include "fk_link.h"

static void put16(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
}

static uint16_t get16(const uint8_t *p)
{
    return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}

size_t fk_link_encode(const fk_link_report_t *r, uint8_t *out, size_t capacity)
{
    if (r == NULL || out == NULL || capacity < FK_LINK_SIZE) {
        return 0U;
    }
    out[0] = FK_LINK_VERSION;
    out[1] = r->sequence;
    for (unsigned i = 0U; i < 8U; ++i) {
        out[2U + i] = (uint8_t)(r->ieee >> (8U * i));
    }
    out[10] = r->flags;
    put16(&out[11], (uint16_t)r->tempCentiC);
    put16(&out[13], r->flowCentiLpm);
    put16(&out[15], r->batteryMv);
    put16(&out[17], r->faults);
    out[19] = r->mode;
    return FK_LINK_SIZE;
}

bool fk_link_decode(const uint8_t *in, size_t length, fk_link_report_t *r)
{
    if (in == NULL || r == NULL || length != FK_LINK_SIZE || in[0] != FK_LINK_VERSION) {
        return false;
    }
    r->sequence = in[1];
    r->ieee = 0U;
    for (unsigned i = 0U; i < 8U; ++i) {
        r->ieee |= (uint64_t)in[2U + i] << (8U * i);
    }
    r->flags = in[10];
    r->tempCentiC = (int16_t)get16(&in[11]);
    r->flowCentiLpm = get16(&in[13]);
    r->batteryMv = get16(&in[15]);
    r->faults = get16(&in[17]);
    r->mode = in[19];
    return true;
}
