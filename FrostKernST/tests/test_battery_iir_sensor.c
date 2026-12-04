/* Execute the production SensorTask across valid/invalid steps, not a copy
 * of the filtering implementation. No physical ADC or radio is exercised. */
#include <assert.h>
#include <setjmp.h>
#include <math.h>
#include <stdio.h>
#include "app_ipc.h"
#include "fake_rtos.h"
#include "main.h"
#include "../../Core/Src/sensor_task.c"
ADC_HandleTypeDef hadc4;
LPTIM_HandleTypeDef hlptim1;
static jmp_buf taskExit;
static unsigned index,rank,n;
static const struct {uint32_t ntc,battery;unsigned timeout;} steps[]={
    {2844U,3723U,0U}, {2600U,3500U,0U}, {0U,3300U,0U},
    {2600U,3000U,0U}, {4095U,2500U,0U}, {2844U,2000U,0U},
    {2700U,1000U,1U}, {2600U,4095U,0U}, {2600U,1234U,2U}
};
static AppSample samples[sizeof(steps)/sizeof(steps[0])];
static bool bias;
uint32_t HAL_GetTick(void){return Integration_TimeMs;}
void Error_Handler(void){assert(0);}
void MX_ADC4_Init(void){}
void MX_LPTIM1_Init(void){}
HAL_StatusTypeDef HAL_ADC_Init(ADC_HandleTypeDef *a){(void)a;return HAL_OK;}
HAL_StatusTypeDef HAL_ADCEx_Calibration_Start(ADC_HandleTypeDef *a){(void)a;return HAL_OK;}
HAL_StatusTypeDef HAL_ADC_Start(ADC_HandleTypeDef *a)
{assert(a==&hadc4&&bias&&index>0U);rank=0U;return HAL_OK;}
HAL_StatusTypeDef HAL_ADC_PollForConversion(ADC_HandleTypeDef *a,uint32_t timeout)
{assert(a==&hadc4&&timeout==10U);return ++rank==steps[index-1U].timeout?HAL_TIMEOUT:HAL_OK;}
uint32_t HAL_ADC_GetValue(ADC_HandleTypeDef *a)
{assert(a==&hadc4);return rank==1U?steps[index-1U].ntc:steps[index-1U].battery;}
HAL_StatusTypeDef HAL_ADC_Stop(ADC_HandleTypeDef *a){(void)a;return HAL_OK;}
uint32_t HAL_LPTIM_ReadCounter(LPTIM_HandleTypeDef *a){(void)a;return 0U;}
HAL_StatusTypeDef HAL_LPTIM_Counter_Start(LPTIM_HandleTypeDef *a){(void)a;return HAL_OK;}
void HAL_GPIO_WritePin(void *port,uint16_t pin,int value)
{(void)port;if(pin==NTC_BIAS_Pin)bias=value==GPIO_PIN_SET;}
void vTaskDelete(TaskHandle_t t){(void)t;assert(0);}
void vTaskDelay(TickType_t ticks)
{
    if(ticks==pdMS_TO_TICKS(1000U)){
        if(index>0U){AppStatus s;assert(AppIpc_ReadLocalStatus(&s));samples[index-1U]=s.latest_sample;}
        if(index==n)longjmp(taskExit,1);
        ++index;
    }
    Integration_TimeMs+=ticks*portTICK_PERIOD_MS;
}
static void Run(unsigned count)
{index=0U;n=count;if(setjmp(taskExit)==0)SensorTask(NULL);assert(!bias);}
int main(void)
{
    AppIpc_Init();Run(sizeof(steps)/sizeof(steps[0]));
    /* Independent reference recurrence uses unrounded double state. */
    double filtered=0.;bool initialized=false;
    for(unsigned i=0;i<n;++i){
        bool valid=steps[i].ntc>0U&&steps[i].ntc<4095U&&steps[i].timeout!=1U;
        assert(((samples[i].valid&APP_SAMPLE_VALID_TEMP)!=0U)==valid);
        if(valid){
            float resistance=22000.0f*(float)steps[i].ntc/(4095.0f-(float)steps[i].ntc);
            long measured=lroundf((1.0f/(1.0f/298.15f+logf(resistance/50000.0f)/3950.0f)-273.15f)*100.0f);
            filtered=initialized?filtered+0.25*((double)measured-filtered):(double)measured;
            initialized=true;
            assert(samples[i].temperature_centi_c==lround(filtered));
        }
        bool batteryValid=steps[i].timeout==0U&&steps[i].battery<4095U;
        assert(((samples[i].valid&APP_SAMPLE_VALID_BATTERY)!=0U)==batteryValid);
        if(batteryValid){
            uint16_t expected;assert(AppBattery_FromRaw(steps[i].battery,&expected));
            assert(samples[i].battery_mv==expected);
        }else assert(samples[i].battery_percent==APP_BATTERY_PERCENT_UNKNOWN);
        if(i>0U)assert(samples[i].timestamp_ms-samples[i-1U].timestamp_ms==1020U);
    }
    assert(samples[0].temperature_centi_c==2499);
    assert(samples[1].temperature_centi_c>samples[0].temperature_centi_c);
    assert(samples[3].temperature_centi_c>samples[1].temperature_centi_c);
    /* Restarting a task emulates a different board: first sample is not
     * contaminated by the preceding board's accumulator. */
    Run(1U);assert(samples[0].temperature_centi_c==2499);
    Integration_FreeObjects();
    puts("PASS actual SensorTask: IIR steps, retained state across bad readings, independent restart, partial ADC failures, battery conversion, unchanged 1020 ms steady cadence.");
}
