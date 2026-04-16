/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    spi.h
  * @brief   This file contains all the function prototypes for
  *          the spi.c file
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
/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __SPI_H__
#define __SPI_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* USER CODE BEGIN Includes */
#include <stdio.h>
#include <string.h>
/* USER CODE END Includes */

extern SPI_HandleTypeDef hspi1;

/* USER CODE BEGIN Private defines */

/* 寄存器地址定义 */
#define REG_STATUS  (0)
#define REG_MUX     (1)
#define REG_ADCON   (2)
#define REG_DRATE   (3)
#define REG_IO      (4)
#define REG_OFC0    (5)
#define REG_OFC1    (6)
#define REG_OFC2    (7)
#define REG_FSC0    (8)
#define REG_FSC1    (9)
#define REG_FSC2    (10)

/* 命令定义 */
#define CMD_WAKEUP   (0x00)
#define CMD_RDATA    (0x01)
#define CMD_RDATAC   (0x03)
#define CMD_SDATAC   (0x0F)
#define CMD_RREG     (0x10)
#define CMD_WREG     (0x50)
#define CMD_SELFCAL  (0xF0)
#define CMD_SELFOCAL (0xF1)
#define CMD_SELFGCAL (0xF2)
#define CMD_SYSOCAL  (0xF3)
#define CMD_SYSGCAL  (0xF4)
#define CMD_SYNC     (0xFC)
#define CMD_STANDBY  (0xFD)
#define CMD_RESET    (0xFE)

/* PGA增益 */
#define PGA_1  0x00
#define PGA_2  0x01
#define PGA_4  0x02
#define PGA_8  0x03
#define PGA_16 0x04
#define PGA_32 0x05
#define PGA_64 0x06

/* 数据速率 */
#define DATARATE_30K    0xF0
#define DATARATE_15K    0xE0
#define DATARATE_1K     0xA0
#define DATARATE_500    0x92
#define DATARATE_100    0x82

/* GPIO宏定义 */
#define ADS1256_RST_L   HAL_GPIO_WritePin(GPIOA, GPIO_PIN_12, GPIO_PIN_RESET)
#define ADS1256_RST_H   HAL_GPIO_WritePin(GPIOA, GPIO_PIN_12, GPIO_PIN_SET)
#define ADS1256_CS_L    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_15, GPIO_PIN_RESET)
#define ADS1256_CS_H    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_15, GPIO_PIN_SET)
#define ADS1256_DRDY    HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_11)

/* USER CODE END Private defines */

void MX_SPI1_Init(void);

/* USER CODE BEGIN Prototypes */
void delay_us(uint32_t us);
/* DWT 初始化（硬件延迟计时器） */
void DWT_Init(void);

/* ADS1256 初始化和配置 */
void ADS1256_Init(void);
void ADS1256_CfgADC(uint8_t gain, uint8_t drate);
void ADS1256_ResetHard(void);

/* 寄存器和命令操作 */
void ADS1256_WriteReg(uint8_t RegID, uint8_t RegValue);
uint8_t ADS1256_ReadReg(uint8_t RegID);
void ADS1256_WriteCmd(uint8_t cmd);

/* 通道配置 */
void ADS1256_SetChannal(uint8_t ch);
void ADS1256_SetDiffChannal(uint8_t ch);

/* 数据读取 */
int32_t ADS1256_ReadData(void);
int32_t ADS1256_ReadAdc(uint8_t ch);
int32_t ADS1256_GetAdc(uint8_t ch);
void ADS1256_Start_RDATAC(void);
void ADS1256_Stop_RDATAC(void);
int32_t ADS1256_ReadData_RDATAC_Fast(void);
/* 扫描和中断 */
void ADS1256_StartScan(void);
void ADS1256_StopScan(void);
void ADS1256_ISR(void);

/* 工具函数 */
void ADS1256_WaitDRDY(void);
uint32_t ADS1256_WaitDRDY_Timeout(uint32_t timeout_ms);  // 带超时的等待
void ADS1256_Delay(uint16_t t);
uint8_t SPI1_ReadWrite_Data(uint8_t dat);
void ADS1256_Send8Bit(uint8_t data);
uint8_t ADS1256_Recive8Bit(void);
void ADS1256_ContinuousRead(uint8_t channel);

/* 中断回调（由硬件中断调用） */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin);

/* USER CODE END Prototypes */

#ifdef __cplusplus
}
#endif

#endif /* __SPI_H__ */

