/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * File Name          : app_freertos.c
 * Description        : FreeRTOS applicative file
 ******************************************************************************
 * @attention
 *
 * Copyright (c) 2025 STMicroelectronics.
 * All rights reserved.
 *
 * This software is licensed under terms that can be found in the LICENSE file
 * in the root directory of this software component.
 * If no LICENSE file comes with this software, it is provided AS-IS.
 *
 ******************************************************************************
 */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "app_freertos.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "app_common.h"
#include "fk_config.h"
#include "fk_rtos.h"
#include "fk_bridge.h"
#include "fk_master.h"
#include "fk_types.h"
#include "main.h"
#include "portmacrocommon.h"
#include "projdefs.h"
#include "log_module.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */
static const char *volatile fk_overflowTask;
EventGroupHandle_t evSystem;
fk_status_t gStatus[FK_MAX_SLAVES];
SemaphoreHandle_t gStatusMutex;
TaskHandle_t bridgeHandle;
/* USER CODE END Variables */
/* Definitions for defaultTask */
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
  .name = "defaultTask",
  .priority = (osPriority_t) osPriorityNormal,
  .stack_size = 128 * 4
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */
static void SupervisorTask(void *argument);
/* USER CODE END FunctionPrototypes */

/* USER CODE BEGIN 4 */
void vApplicationStackOverflowHook(xTaskHandle xTask, char *pcTaskName) {
  /* Run time stack overflow checking is performed if
  configCHECK_FOR_STACK_OVERFLOW is defined to 1 or 2. This hook function is
  called if a stack overflow is detected. */
  fk_overflowTask = pcTaskName;
  Error_Handler();
}
/* USER CODE END 4 */

/* USER CODE BEGIN VPORT_SUPPORT_TICKS_AND_SLEEP */
__weak void vPortSuppressTicksAndSleep(TickType_t xExpectedIdleTime) {
  // Generated when configUSE_TICKLESS_IDLE == 2.
  // Function called in tasks.c (in portTASK_FUNCTION).
  // TO BE COMPLETED or TO BE REPLACED by a user one, overriding that weak one.
}
/* USER CODE END VPORT_SUPPORT_TICKS_AND_SLEEP */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  gStatusMutex = xSemaphoreCreateMutex();
  if (gStatusMutex == NULL) {
    Error_Handler();
  }
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */
  /* creation of defaultTask */
  defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  if (xTaskCreate(SupervisorTask, "SupervisorTask",
                  FK_SUPERVISOR_TASK_STACK_BYTES / sizeof(StackType_t), NULL,
                  FK_SUPERVISOR_TASK_PRIO, NULL) != pdPASS) {
    Error_Handler();
  }

  fk_master_start();
  bridgeHandle = fk_bridge_start();
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  evSystem = xEventGroupCreate();
  if (evSystem == NULL) {
    Error_Handler();
  }
  /* USER CODE END RTOS_EVENTS */

}
/* USER CODE BEGIN Header_StartDefaultTask */
/**
 * @brief Function implementing the defaultTask thread.
 * @param argument: Not used
 * @retval None
 */
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void *argument)
{
  /* USER CODE BEGIN defaultTask */
  /* Unused. Blocks for good: osDelay(1) here would wake the CPU every tick. */
  for (;;) {
    vTaskSuspend(NULL);
  }
  /* USER CODE END defaultTask */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */
static void SupervisorTask(void *argument) {
  (void)argument;

  /* No LED heartbeat: it cost power for nothing. LD1 is active-low, so SET
     keeps it off; a solid LED now means Error_Handler (fault or overflow). */
  HAL_GPIO_WritePin(LD1_GPIO_Port, LD1_Pin, GPIO_PIN_SET);

  for (;;) {
    vTaskDelay(pdMS_TO_TICKS(FK_DIAG_PERIOD_MS));
    {
      UBaseType_t supFreeWords    = uxTaskGetStackHighWaterMark(NULL);
      UBaseType_t bridgeFreeWords = uxTaskGetStackHighWaterMark(bridgeHandle);
      size_t      heapMinFree     = xPortGetMinimumEverFreeHeapSize();

      LOG_INFO_APP("Diag: stack free sup=%u B bridge=%u B, heap min free=%u B",
                   (unsigned)(supFreeWords * sizeof(StackType_t)),
                   (unsigned)(bridgeFreeWords * sizeof(StackType_t)),
                   (unsigned)heapMinFree);
    }
  }
}

/* USER CODE END Application */

