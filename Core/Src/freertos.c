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
#include "spi.h"
#include "gpio.h"
#include "dma.h"
#include <string.h>
#include <stdio.h>

/* 外设初始化函数声明 */
extern void MX_GPIO_Init(void);
extern void MX_DMA_Init(void);
extern void MX_USART1_UART_Init(void);
extern void MX_SPI1_Init(void);

extern void ADS1256_ContinuousRead(uint8_t channel);
extern void ADS1256_StartScan(void);
extern int32_t AdcNow[8];

extern int32_t RingBuffer[];
extern volatile uint32_t rb_head;
extern volatile uint32_t rb_tail;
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
#define BATCH_SIZE 1024
#define RB_SIZE 8192 
#define RB_MASK (RB_SIZE - 1)

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */
osMessageQueueId_t logQueueHandle;
osThreadId_t LogTaskHandle;
const osThreadAttr_t LogTask_attributes = {
  .name = "LogTask",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};

osThreadId_t ADC_TaskHandle;                    // ADC 任务句柄
const osThreadAttr_t ADC_Task_attributes = {    // ADC 任务属性
    .name = "ADC_Task",
    .stack_size = 128 * 4,
    .priority = osPriorityNormal,
};
/* USER CODE END Variables */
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
void vADC_Task(void *argument);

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
  /* creation of LED_1Task */
  LED_1TaskHandle = osThreadNew(vLED_1Task, NULL, &LED_1Task_attributes);

  /* creation of LED_2Task */
  LED_2TaskHandle = osThreadNew(VLED_2Task, NULL, &LED_2Task_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  LogTaskHandle = osThreadNew(vLogTask, NULL, &LogTask_attributes);
  
  /* 创建 ADC 采集任务 */
  ADC_TaskHandle = osThreadNew(vADC_Task, NULL, &ADC_Task_attributes);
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
    //log_puts("LED_1Task toggle PF10\r\n");
    //HAL_GPIO_TogglePin(GPIOF, GPIO_PIN_10);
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
    //log_puts("LED_2Task toggle PF999\r\n");
    //HAL_GPIO_TogglePin(GPIOF, GPIO_PIN_9);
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

/* USER CODE BEGIN Header_vADC_Task */
/**
  * @brief  Function implementing the ADC_Task thread.
  * @param  argument: Not used
  * @retval None
  * @note   高速采集通道1数据，通过DMA搬运，串口打印
  */
/* USER CODE END Header_vADC_Task */
// void vADC_Task(void *argument)
// {
//   (void)argument;
//   char msg[100];
//   uint32_t sample_count = 0;
  
//   log_puts("ADC_Task started - Preparing RDATAC Mode for Ch1...\r\n");
  
//   /* --- 准备工作：锁定通道并开启连续读 --- */
  
//   // 1. 锁定通道 1 (注意：后续不再切换通道)
//   ADS1256_SetChannal(1);
//   osDelay(1); // 给内部多路复用器一点稳定时间
  
//   // 2. 发送一次同步和唤醒，确保通道切换生效
//   ADS1256_WriteCmd(CMD_SYNC);
//   delay_us(5);
//   ADS1256_WriteCmd(CMD_WAKEUP);
//   delay_us(5);
  
//   // 3. 给芯片下达进入“连续读模式”的指令
//   ADS1256_Start_RDATAC();
//   log_puts("RDATAC Mode Activated!\r\n");
  
//   // 4. 开启 DRDY 外部中断引脚
//   ADS1256_StartScan();
  
//   /* --- 狂奔循环：只管收数据 --- */
//   for(;;)
//   {
//     // A. 极速休眠：等待 EXTI 发来的标志位 (耗时约 3~5 微秒)
//     osThreadFlagsWait(0x0001, osFlagsWaitAny, osWaitForever);
    
//     // B. 极限读取：不发命令，纯底层寄存器狂吸数据 (耗时不到 5 微秒)
//     AdcNow[1] = ADS1256_ReadData_RDATAC_Fast(); 
    
//     // C. 数据处理与打印
//     sample_count++;
//     if (sample_count % 1000 == 0)
//     {
//       snprintf(msg, sizeof(msg), "Sample %lu: Ch1 = %ld\r\n", sample_count, AdcNow[1]);
//       log_puts(msg);
//     }
//   }
// }
/* USER CODE BEGIN Header_vADC_Task */


// void vADC_Task(void *argument)
// {
//   (void)argument;
//   char msg[100];
//   uint32_t print_count = 0;
  
//   log_puts("ADC_Task started - RDATAC Bare-Metal EXTI Mode\r\n");
  
//   /* --- 准备工作：锁定通道并开启连续读 --- */
//   ADS1256_SetChannal(1);
//   osDelay(1); 
  
//   ADS1256_WriteCmd(CMD_SYNC);
//   delay_us(5);
//   ADS1256_WriteCmd(CMD_WAKEUP);
//   delay_us(5);
  
//   ADS1256_Start_RDATAC();
//   log_puts("RDATAC Activated! Waiting for batches...\r\n");
  
//   // 开启中断
//   ADS1256_StartScan();
  
//   for(;;)
//   {
//     // 这里等待的不再是 1 个数据，而是 1000 个数据采集完成的信号！
//     osThreadFlagsWait(0x0001, osFlagsWaitAny, osWaitForever);
    
//     // 醒来后，直接拿走当前最新的 AdcNow[1] 打印
//     print_count += 1000; 
    
//     snprintf(msg, sizeof(msg), "Sample %lu: Ch1 = %ld\r\n", print_count, AdcNow[1]);
//     log_puts(msg);
//   }
// }
/* 在 freertos.c 中 */

void vADC_Task(void *argument)
{
    static int32_t linear_batch[BATCH_SIZE]; 
    uint32_t batch_count = 0;
    
    // log_puts("ADC Task Started - 1k SPS RingBuffer Test\r\n"); // 注释掉！

    // 1. 锁定通道 1
    ADS1256_SetChannal(1);
    osDelay(5); // 多给一点稳定时间
    
    // 2. 同步并唤醒，使通道切换生效
    ADS1256_WriteCmd(CMD_SYNC);
    delay_us(5);
    ADS1256_WriteCmd(CMD_WAKEUP);
    delay_us(5);
    
    // --- 关键清理步骤 ---
    // 在开启中断前，强制清空环形缓冲区的指针，防止有脏数据
    rb_head = 0;
    rb_tail = 0;
    // 清除可能堆积的任务标志位
    osThreadFlagsClear(0x01); 
    
    // 3. 开启外部中断
    ADS1256_StartScan(); 

    // 4. 下达连续读模式指令
    ADS1256_Start_RDATAC();

    for(;;)
    {
        // 1. 等待至少 BATCH_SIZE (1024) 个点就绪的信号
        osThreadFlagsWait(0x01, osFlagsWaitAny, osWaitForever);
        
        // 2. 从环形缓冲区“拉直”数据
        for (int i = 0; i < BATCH_SIZE; i++)
        {
            linear_batch[i] = RingBuffer[rb_tail & RB_MASK];
            rb_tail++;
        }
        
        // 3. 检查上一次 DMA 串口是否发完！
        while (huart1.gState != HAL_UART_STATE_READY)
        {
            osDelay(1); 
        }

        // 4. 触发 DMA 发送
        HAL_UART_Transmit_DMA(&huart1, (uint8_t*)linear_batch, BATCH_SIZE * 4);
    }
}



// 重写 HAL 库的串口发送完成回调函数
void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1)
    {

        // 向 ADC 任务发送 0x02 标志位，叫它起床
        if (ADC_TaskHandle != NULL) {
            osThreadFlagsSet(ADC_TaskHandle, 0x02); 
        }
    }
}
/* USER CODE END Application */

