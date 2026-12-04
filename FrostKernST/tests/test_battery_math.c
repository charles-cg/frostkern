#include <assert.h>
#include <stdio.h>
#include "app_battery.h"
int main(void)
{
    uint16_t mv=0U;uint8_t pct=0U;
    assert(AppBattery_FromRaw(0U,&mv)&&mv==0U);
    assert(AppBattery_FromRaw(1365U,&mv)&&mv==3300U);
    assert(AppBattery_FromRaw(2730U,&mv)&&mv==6600U);
    assert(AppBattery_FromRaw(4094U,&mv)&&mv==9898U);
    assert(!AppBattery_FromRaw(4095U,&mv)&&!AppBattery_FromRaw(UINT32_MAX,&mv));
    assert(!AppBattery_FromRaw(0U,NULL));
    assert(AppBattery_Percent(0U)==0U);
    assert(AppBattery_Percent(3600U)==0U);
    assert(AppBattery_Percent(5000U)==50U);
    assert(AppBattery_Percent(6400U)==100U&&AppBattery_Percent(6600U)==100U);
    AppSample s={.valid=APP_SAMPLE_VALID_BATTERY,.battery_mv=7500U,
        .battery_percent=50U,.timestamp_ms=100U};
    uint32_t packed=AppBatteryReport_Value(&s,5100U);
    assert(packed==UINT32_C(0x00321D4C));
    assert(AppBattery_Decode(packed,&mv,&pct)&&mv==7500U&&pct==50U);
    assert(AppBatteryReport_Value(&s,5101U)==UINT32_MAX);
    assert(!AppBattery_Decode(UINT32_MAX,&mv,&pct));
    assert(!AppBattery_Decode(UINT32_C(0x01641D4C),&mv,&pct));
    assert(!AppBattery_Decode(UINT32_C(0x00FE1D4C),&mv,&pct));
    s.battery_percent=255U;
    assert(AppBattery_Decode(AppBatteryReport_Value(&s,100U),&mv,&pct)&&pct==255U);
    s.timestamp_ms=UINT32_MAX-10U;
    assert(AppBatteryReport_Value(&s,10U)!=UINT32_MAX);
    s.valid=0U;assert(AppBatteryReport_Value(&s,10U)==UINT32_MAX);
    assert(AppBatteryReport_Value(NULL,0U)==UINT32_MAX);
    puts("PASS battery: divider arithmetic, saturation, alkaline endpoints/clamps, atomic ZCL packing, unknown/stale and clock rollover.");
}
