/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : freertos.c
  * Description        : Code for freertos applications
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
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
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "usart.h"
#include <string.h>

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
typedef struct
{
  char text[128];
} logMessage_t;

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define LOG_QUEUE_DEPTH 16U

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */
osMessageQueueId_t logQueueHandle;

/* USER CODE END Variables */
/* Definitions for LogTask */
osThreadId_t LogTaskHandle;
const osThreadAttr_t LogTask_attributes = {
  .name = "LogTask",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityBelowNormal,
};
/* Definitions for LED_1Task */
osThreadId_t LED_1TaskHandle;
const osThreadAttr_t LED_1Task_attributes = {
  .name = "LED_1Task",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for LED_2Task */
osThreadId_t LED_2TaskHandle;
const osThreadAttr_t LED_2Task_attributes = {
  .name = "LED_2Task",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityLow,
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */
void vLogTask(void *argument);

/* USER CODE END FunctionPrototypes */

void vLED_1Task(void *argument);
void VLED_2Task(void *argument);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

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
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
  logQueueHandle = osMessageQueueNew(LOG_QUEUE_DEPTH, sizeof(logMessage_t), NULL);
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of LogTask */
  LogTaskHandle = osThreadNew(vLogTask, NULL, &LogTask_attributes);

  /* creation of LED_1Task */
  LED_1TaskHandle = osThreadNew(vLED_1Task, NULL, &LED_1Task_attributes);

  /* creation of LED_2Task */
  LED_2TaskHandle = osThreadNew(VLED_2Task, NULL, &LED_2Task_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

}

/* USER CODE BEGIN Header_vLED_1Task */
/**
  * @brief  Function implementing the LED_1Task thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_vLED_1Task */
void vLED_1Task(void *argument)
{
  /* USER CODE BEGIN vLED_1Task */
  /* Infinite loop */
  for(;;)
  {
    log_puts("LED_1Task toggle PF10\r\n");
    HAL_GPIO_TogglePin(GPIOF, GPIO_PIN_10);
    osDelay(500);
  }
  /* USER CODE END vLED_1Task */
}

/* USER CODE BEGIN Header_VLED_2Task */
/**
* @brief Function implementing the LED_2Task thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_VLED_2Task */
void VLED_2Task(void *argument)
{
  /* USER CODE BEGIN VLED_2Task */
  /* Infinite loop */
  for(;;)
  {
    log_puts("LED_2Task toggle PF9\r\n");
    HAL_GPIO_TogglePin(GPIOF, GPIO_PIN_9);
    osDelay(1000);
  }
  /* USER CODE END VLED_2Task */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */
osStatus_t log_puts(const char *text)
{
  logMessage_t message;
  size_t text_len;

  if ((text == NULL) || (logQueueHandle == NULL))
  {
    return osErrorParameter;
  }

  text_len = strlen(text);
  if (text_len >= sizeof(message.text))
  {
    text_len = sizeof(message.text) - 1U;
  }

  memcpy(message.text, text, text_len);
  message.text[text_len] = '\0';

  return osMessageQueuePut(logQueueHandle, &message, 0U, 0U);
}

void vLogTask(void *argument)
{
  logMessage_t message;

  (void)argument;

  for(;;)
  {
    if (osMessageQueueGet(logQueueHandle, &message, NULL, osWaitForever) == osOK)
    {
      uart_write_string(message.text);
    }
  }
}

void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
  (void)xTask;
  (void)pcTaskName;

  __disable_irq();
  while (1)
  {
  }
}

/* USER CODE END Application */

