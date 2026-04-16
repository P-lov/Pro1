/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    spi.c
  * @brief   This file provides code for the configuration
  *          of the SPI instances.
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
#include "spi.h"

/* USER CODE BEGIN 0 */

/* 延迟宏定义 */
#define delay_ms(ms)  HAL_Delay(ms)

#include "cmsis_os.h"
extern osThreadId_t ADC_TaskHandle;
// 声明外部 UART 句柄（在 usart.c 中定义）
extern UART_HandleTypeDef huart1;

// DWT 初始化标记
static volatile uint8_t dwt_initialized = 0;

/**
  * @brief  基于 DWT 的精确微秒延迟（硬件级别） - 带溢出处理
  * @param  us: 微秒数
  * @retval 无
  * @note   安全处理计数器溢出情况
  */
void delay_us(uint32_t us)
{
    if (!dwt_initialized) {
        // 如果还没初始化，降级为 HAL_Delay（毫秒级）
        HAL_Delay((us + 999) / 1000);  // 向上取整
        return;
    }
    
    uint32_t ticks = us * (SystemCoreClock / 1000000);
    uint32_t start = DWT->CYCCNT;
    uint32_t end = start + ticks;
    
    // 处理两种情况：正常情况和溢出情况
    if (end > start) {
        // 正常情况（无溢出）
        while (DWT->CYCCNT < end && DWT->CYCCNT >= start);
    } else {
        // 溢出情况
        while (DWT->CYCCNT >= start || DWT->CYCCNT < end);
    }
}

/**
  * @brief  初始化 DWT 计时器（在系统启动时调用一次）
  * @param  无
  * @retval 无
  */
void DWT_Init(void)
{
    if (dwt_initialized) {
        return;  // 已经初始化过，不重复初始化
    }
    
    // 启用 DWT
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    // 启用计数器
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
    // 重置计数器
    DWT->CYCCNT = 0;
    
    // 标记为已初始化
    dwt_initialized = 1;
}

/* USER CODE END 0 */

SPI_HandleTypeDef hspi1;
DMA_HandleTypeDef hdma_spi1_tx;
DMA_HandleTypeDef hdma_spi1_rx;

/* SPI1 init function */
void MX_SPI1_Init(void)
{

  /* USER CODE BEGIN SPI1_Init 0 */

  /* USER CODE END SPI1_Init 0 */

  /* USER CODE BEGIN SPI1_Init 1 */

  /* USER CODE END SPI1_Init 1 */
  hspi1.Instance = SPI1;
  hspi1.Init.Mode = SPI_MODE_MASTER;
  hspi1.Init.Direction = SPI_DIRECTION_2LINES;
  hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi1.Init.CLKPhase = SPI_PHASE_2EDGE;
  hspi1.Init.NSS = SPI_NSS_SOFT;
  hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_32;
  hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi1.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi1.Init.CRCPolynomial = 10;
  if (HAL_SPI_Init(&hspi1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI1_Init 2 */

  /* USER CODE END SPI1_Init 2 */

}

void HAL_SPI_MspInit(SPI_HandleTypeDef* spiHandle)
{

  GPIO_InitTypeDef GPIO_InitStruct = {0};
  if(spiHandle->Instance==SPI1)
  {
  /* USER CODE BEGIN SPI1_MspInit 0 */

  /* USER CODE END SPI1_MspInit 0 */
    /* SPI1 clock enable */
    __HAL_RCC_SPI1_CLK_ENABLE();

    __HAL_RCC_GPIOA_CLK_ENABLE();
    /**SPI1 GPIO Configuration
    PA5     ------> SPI1_SCK
    PA6     ------> SPI1_MISO
    PA7     ------> SPI1_MOSI
    */
    GPIO_InitStruct.Pin = GPIO_PIN_5|GPIO_PIN_6|GPIO_PIN_7;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF5_SPI1;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    /* SPI1 DMA Init */
    /* SPI1_TX Init */
    hdma_spi1_tx.Instance = DMA2_Stream3;
    hdma_spi1_tx.Init.Channel = DMA_CHANNEL_3;
    hdma_spi1_tx.Init.Direction = DMA_MEMORY_TO_PERIPH;
    hdma_spi1_tx.Init.PeriphInc = DMA_PINC_DISABLE;
    hdma_spi1_tx.Init.MemInc = DMA_MINC_ENABLE;
    hdma_spi1_tx.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
    hdma_spi1_tx.Init.MemDataAlignment = DMA_MDATAALIGN_BYTE;
    hdma_spi1_tx.Init.Mode = DMA_NORMAL;
    hdma_spi1_tx.Init.Priority = DMA_PRIORITY_MEDIUM;
    hdma_spi1_tx.Init.FIFOMode = DMA_FIFOMODE_DISABLE;
    if (HAL_DMA_Init(&hdma_spi1_tx) != HAL_OK)
    {
      Error_Handler();
    }

    __HAL_LINKDMA(spiHandle,hdmatx,hdma_spi1_tx);

    /* SPI1_RX Init */
    hdma_spi1_rx.Instance = DMA2_Stream0;
    hdma_spi1_rx.Init.Channel = DMA_CHANNEL_3;
    hdma_spi1_rx.Init.Direction = DMA_PERIPH_TO_MEMORY;
    hdma_spi1_rx.Init.PeriphInc = DMA_PINC_DISABLE;
    hdma_spi1_rx.Init.MemInc = DMA_MINC_ENABLE;
    hdma_spi1_rx.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
    hdma_spi1_rx.Init.MemDataAlignment = DMA_MDATAALIGN_BYTE;
    hdma_spi1_rx.Init.Mode = DMA_NORMAL;
    hdma_spi1_rx.Init.Priority = DMA_PRIORITY_HIGH;
    hdma_spi1_rx.Init.FIFOMode = DMA_FIFOMODE_DISABLE;
    if (HAL_DMA_Init(&hdma_spi1_rx) != HAL_OK)
    {
      Error_Handler();
    }

    __HAL_LINKDMA(spiHandle,hdmarx,hdma_spi1_rx);

    /* SPI1 interrupt Init */
    HAL_NVIC_SetPriority(SPI1_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(SPI1_IRQn);
  /* USER CODE BEGIN SPI1_MspInit 1 */

  /* USER CODE END SPI1_MspInit 1 */
  }
}

void HAL_SPI_MspDeInit(SPI_HandleTypeDef* spiHandle)
{

  if(spiHandle->Instance==SPI1)
  {
  /* USER CODE BEGIN SPI1_MspDeInit 0 */

  /* USER CODE END SPI1_MspDeInit 0 */
    /* Peripheral clock disable */
    __HAL_RCC_SPI1_CLK_DISABLE();

    /**SPI1 GPIO Configuration
    PA5     ------> SPI1_SCK
    PA6     ------> SPI1_MISO
    PA7     ------> SPI1_MOSI
    */
    HAL_GPIO_DeInit(GPIOA, GPIO_PIN_5|GPIO_PIN_6|GPIO_PIN_7);

    /* SPI1 DMA DeInit */
    HAL_DMA_DeInit(spiHandle->hdmatx);
    HAL_DMA_DeInit(spiHandle->hdmarx);

    /* SPI1 interrupt Deinit */
    HAL_NVIC_DisableIRQ(SPI1_IRQn);
  /* USER CODE BEGIN SPI1_MspDeInit 1 */

  /* USER CODE END SPI1_MspDeInit 1 */
  }
}

/* USER CODE BEGIN 1 */

/* 全局变量 */
uint8_t ScanMode = 0;           // 扫描模式：0=单端8路，1=差分4路
int32_t AdcNow[8] = {0};        // 8路ADC采集结果
uint8_t Channel = 0;            // 当前通道
char adc_flag = 0;              // ADC标志


uint8_t spi_dummy_tx[3] = {0xFF, 0xFF, 0xFF}; 
uint8_t spi_rx_buf[3]   = {0};                // 接收ADC数据的缓冲区
// 在 spi.c 的全局变量区加上这个计数器
volatile uint32_t isr_sample_count = 0; 
/**
  * @brief  SPI1 单字节读写
  * @param  dat: 待发送的数据
  * @retval 接收的数据
  */
uint8_t SPI1_ReadWrite_Data(uint8_t dat)
{
    uint8_t rxdat;
    HAL_SPI_TransmitReceive(&hspi1, &dat, &rxdat, 1, 1000);
    return rxdat;
}

/**
  * @brief  向ADS1256发送8bit数据
  * @param  data: 待发送的数据
  * @retval 无
  */
void ADS1256_Send8Bit(uint8_t data)
{
    SPI1_ReadWrite_Data(data);
}

/**
  * @brief  从ADS1256接收8bit数据
  * @param  无
  * @retval 读取的数据
  */
uint8_t ADS1256_Recive8Bit(void)
{
    return SPI1_ReadWrite_Data(0xFF);
}

/**
  * @brief  写ADS1256寄存器
  * @param  RegID: 寄存器地址
  * @param  RegValue: 寄存器值
  * @retval 无
  */
void ADS1256_WriteReg(uint8_t RegID, uint8_t RegValue)
{
    ADS1256_CS_L;                              // 片选 = 0
    ADS1256_Send8Bit(CMD_WREG | RegID);       // 写寄存器命令
    ADS1256_Send8Bit(0x00);                   // 寄存器个数 - 1
    ADS1256_Send8Bit(RegValue);               // 发送寄存器值
    ADS1256_CS_H;                              // 片选 = 1
}

/**
  * @brief  读ADS1256寄存器
  * @param  RegID: 寄存器地址
  * @retval 寄存器值
  */
uint8_t ADS1256_ReadReg(uint8_t RegID)
{
    uint8_t RegValue;
    
    ADS1256_CS_L;                              // 片选 = 0
    ADS1256_Send8Bit(CMD_RREG | RegID);       // 读寄存器命令
    ADS1256_Send8Bit(0x00);                   // 寄存器个数 - 1
    delay_us(1);
    RegValue = ADS1256_Recive8Bit();          // 读取值
    ADS1256_CS_H;                              // 片选 = 1
    
    return RegValue;
}

/**
  * @brief  发送ADS1256命令
  * @param  cmd: 命令字节
  * @retval 无
  */
void ADS1256_WriteCmd(uint8_t cmd)
{
    ADS1256_CS_L;
    ADS1256_Send8Bit(cmd);
    ADS1256_CS_H;
}

/**
  * @brief  等待DRDY信号（低电平表示数据准备好）
  * @param  无
  * @retval 0=成功，其他=超时失败
  * @note   添加超时保护，防止无限等待
  */
uint32_t ADS1256_WaitDRDY_Timeout(uint32_t timeout_ms)
{
    uint32_t start_time = HAL_GetTick();
    
    while (ADS1256_DRDY != GPIO_PIN_RESET)
    {
        if ((HAL_GetTick() - start_time) > timeout_ms)
        {
            return 1;  // 超时
        }
    }
    return 0;  // 成功
}

/**
  * @brief  等待DRDY信号（不推荐 - 可能卡死）
  * @param  无
  * @retval 无
  */
void ADS1256_WaitDRDY(void)
{
    ADS1256_WaitDRDY_Timeout(1000);  // 1秒超时
}

/**
  * @brief  硬件复位ADS1256
  * @param  无
  * @retval 无
  */
void ADS1256_ResetHard(void)
{
    ADS1256_RST_L;
    delay_us(5);
    ADS1256_RST_H;
    delay_us(5);
}

/**
  * @brief  读取ADC原始数据（24位）
  * @param  无
  * @retval 采样结果（转换为32位有符号数）
  */
int32_t ADS1256_ReadData(void)
{
    uint32_t read = 0;
    
    ADS1256_CS_L;                              // 片选 = 0
    ADS1256_Send8Bit(CMD_RDATA);              // 读数据命令
    delay_us(1);
    
    // 读3个字节（24位），高字节在前
    read = ADS1256_Recive8Bit() << 16;
    read += (ADS1256_Recive8Bit() << 8);
    read += ADS1256_Recive8Bit();
    ADS1256_CS_H;                              // 片选 = 1
    
    // 24位有符号数扩展为32位有符号数
    if (read & 0x800000)
    {
        read -= 0x800000;
        read += 0x80000000;
    }
    
    return (int32_t)read;
}


/* =================== 极限速度：连续读模式专区 =================== */

/**
  * @brief  进入连续读取模式 (RDATAC)
  */
void ADS1256_Start_RDATAC(void)
{
    ADS1256_WaitDRDY_Timeout(100);  // 等待DRDY就绪
    ADS1256_CS_L;
    ADS1256_Send8Bit(CMD_RDATAC);   // 发送连续读命令 (0x03)
    delay_us(2);                    // 满足时序要求
    ADS1256_CS_H;
}

/**
  * @brief  退出连续读取模式 (SDATAC)
  * @note   如果要切换通道或修改寄存器，必须先调用此函数退出连续读模式！
  */
void ADS1256_Stop_RDATAC(void)
{
    ADS1256_WaitDRDY_Timeout(100);
    ADS1256_CS_L;
    ADS1256_Send8Bit(CMD_SDATAC);   // 发送停止连续读命令 (0x0F)
    ADS1256_CS_H;
}

/**
  * @brief  极限速度读取24位数据 (仅限在 RDATAC 模式下调用)
  * @note   不发命令，纯硬件寄存器直写，榨干最后一滴性能
  */
int32_t ADS1256_ReadData_RDATAC_Fast(void)
{
    uint8_t buf[3];
    uint32_t read = 0;
    
    ADS1256_CS_L;
    
    /* 绕过 HAL 库，直接操作 STM32F4 的 SPI1 寄存器 */
    for(int i = 0; i < 3; i++)
    {
        // 1. 等待发送缓冲区空
        while (!(SPI1->SR & SPI_SR_TXE)); 
        // 2. 写入伪数据(0xFF)产生时钟
        SPI1->DR = 0xFF;                  
        // 3. 等待接收缓冲区非空
        while (!(SPI1->SR & SPI_SR_RXNE));
        // 4. 读取接收到的数据
        buf[i] = SPI1->DR;                
    }
    
    ADS1256_CS_H;
    
    // 拼接 24 位数据
    read = (buf[0] << 16) | (buf[1] << 8) | buf[2];
    
    // 有符号数扩展为 32 位
    if (read & 0x800000)
    {
        read -= 0x800000;
        read += 0x80000000;
    }
    
    return (int32_t)read;
}
/**
  * @brief  设置单端通道（0-7）
  * @param  ch: 通道号
  * @retval 无
  */
void ADS1256_SetChannal(uint8_t ch)
{
    if (ch > 7)
        return;
    
    // AINP = ch, AINN = AINCOM (0x08)
    ADS1256_WriteReg(REG_MUX, (ch << 4) | 0x08);
}

/**
  * @brief  设置差分通道（0-3）
  * @param  ch: 通道号
  * @retval 无
  */
void ADS1256_SetDiffChannal(uint8_t ch)
{
    if (ch == 0)
    {
        ADS1256_WriteReg(REG_MUX, (0 << 4) | 1);     // AIN0 - AIN1
    }
    else if (ch == 1)
    {
        ADS1256_WriteReg(REG_MUX, (2 << 4) | 3);     // AIN2 - AIN3
    }
    else if (ch == 2)
    {
        ADS1256_WriteReg(REG_MUX, (4 << 4) | 5);     // AIN4 - AIN5
    }
    else if (ch == 3)
    {
        ADS1256_WriteReg(REG_MUX, (6 << 4) | 7);     // AIN6 - AIN7
    }
}

/**
  * @brief  ADS1256初始化
  * @param  无
  * @retval 无
  */
void ADS1256_Init(void)
{
    GPIO_InitTypeDef GPIO_Initure = {0};
    
    // 启用GPIOA时钟
    __HAL_RCC_GPIOA_CLK_ENABLE();
    
    // DRDY: PA11 - 输入，下拉
    GPIO_Initure.Pin = GPIO_PIN_11;
    GPIO_Initure.Mode = GPIO_MODE_INPUT;
    GPIO_Initure.Pull = GPIO_PULLDOWN;
    GPIO_Initure.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOA, &GPIO_Initure);
    
    // RST: PA12 - 输出推挽
    GPIO_Initure.Pin = GPIO_PIN_12;
    GPIO_Initure.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_Initure.Pull = GPIO_PULLUP;
    GPIO_Initure.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOA, &GPIO_Initure);
    
    // CS: PA15 - 输出推挽
    GPIO_Initure.Pin = GPIO_PIN_15;
    GPIO_Initure.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_Initure.Pull = GPIO_PULLUP;
    GPIO_Initure.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOA, &GPIO_Initure);
    
    char init_msg[64];
    snprintf(init_msg, sizeof(init_msg), "[INIT] GPIO pins configured\r\n");
    HAL_UART_Transmit(&huart1, (uint8_t*)init_msg, strlen(init_msg), 500);
    
    // 硬件复位
    ADS1256_ResetHard();
    delay_ms(10);
    snprintf(init_msg, sizeof(init_msg), "[INIT] Hardware reset done\r\n");
    HAL_UART_Transmit(&huart1, (uint8_t*)init_msg, strlen(init_msg), 500);
    
    // 写状态寄存器：启用自动校准
    ADS1256_WriteReg(REG_STATUS, 0xF4);
    delay_ms(5);
    snprintf(init_msg, sizeof(init_msg), "[INIT] Status register written\r\n");
    HAL_UART_Transmit(&huart1, (uint8_t*)init_msg, strlen(init_msg), 500);
    
    // 自校准
    ADS1256_WriteCmd(CMD_SELFCAL);
    if (ADS1256_WaitDRDY_Timeout(1000) == 0) {
        snprintf(init_msg, sizeof(init_msg), "[INIT] Self-calibration completed\r\n");
    } else {
        snprintf(init_msg, sizeof(init_msg), "[INIT] ERROR - Self-calibration timeout!\r\n");
    }
    HAL_UART_Transmit(&huart1, (uint8_t*)init_msg, strlen(init_msg), 500);
    
    // 配置ADC参数
    uint8_t buf[4];
    buf[0] = 0x04;                  // 状态寄存器：自动校准启用
    buf[1] = 0x08;                  // MUX: AINP=AIN0, AINN=AINCOM
    buf[2] = 0x00;                  // ADCON: 增益 = 1
    buf[3] = DATARATE_30K;          // DRATE: 30000 SPS (最快速率)
    
    ADS1256_CS_L;
    ADS1256_Send8Bit(CMD_WREG | 0);             // 写寄存器
    ADS1256_Send8Bit(0x03);                     // 写4个寄存器
    ADS1256_Send8Bit(buf[0]);
    ADS1256_Send8Bit(buf[1]);
    ADS1256_Send8Bit(buf[2]);
    ADS1256_Send8Bit(buf[3]);
    ADS1256_CS_H;
    
    delay_ms(5);
    snprintf(init_msg, sizeof(init_msg), "[INIT] ADC parameters configured - 30K SPS\r\n");
    HAL_UART_Transmit(&huart1, (uint8_t*)init_msg, strlen(init_msg), 500);
   // ADS1256_WriteCmd(CMD_RDATAC); 
}

/**
  * @brief  采集指定通道的单次数据
  * @param  ch: 通道号 (0-7)
  * @retval ADC采集结果
  */
// int32_t ADS1256_ReadAdc(uint8_t ch)
// {
//     int32_t read = 0;
//     uint32_t timeout_start;
//     uint32_t timeout_ms = 100;  // 100ms 超时
    
//     // 等待DRDY变高（首先检查当前状态）
//     timeout_start = HAL_GetTick();
//     while (ADS1256_DRDY == GPIO_PIN_RESET)
//     {
//         if ((HAL_GetTick() - timeout_start) > timeout_ms) {
//             return 0;  // 超时，返回0
//         }
//     }
    
//     // 等待DRDY变低（数据准备好）
//     timeout_start = HAL_GetTick();
//     while (ADS1256_DRDY == GPIO_PIN_SET)
//     {
//         if ((HAL_GetTick() - timeout_start) > timeout_ms) {
//             return 0;  // 超时，返回0
//         }
//     }
    
//     // 切换通道
//     ADS1256_SetChannal(ch);
//     delay_us(10); 
    
//     // 同步转换
//     ADS1256_WriteCmd(CMD_SYNC);
//     delay_us(10);
    
//     // 唤醒
//     ADS1256_WriteCmd(CMD_WAKEUP);
//     delay_us(20);              // 20 μs
    
//     // 等待DRDY变高
//     timeout_start = HAL_GetTick();
//     while (ADS1256_DRDY == GPIO_PIN_RESET)
//     {
//         if ((HAL_GetTick() - timeout_start) > timeout_ms) {
//             return 0;  // 超时，返回0
//         }
//     }
    
//     // 等待DRDY变低（数据准备好）
//     timeout_start = HAL_GetTick();
//     while (ADS1256_DRDY == GPIO_PIN_SET)
//     {
//         if ((HAL_GetTick() - timeout_start) > timeout_ms) {
//             return 0;  // 超时，返回0
//         }
//     }
    
//     // 读取数据
//     read = ADS1256_ReadData();
    
//     return read;
// }
int32_t ADS1256_ReadAdc(uint8_t ch)
{
    // 1. 等待 DRDY 变低（数据就绪）
    uint32_t timeout = HAL_GetTick() + 100;
    while (ADS1256_DRDY == GPIO_PIN_SET) {
        if (HAL_GetTick() > timeout) return 0;
    }
    
    // 2. 读取当前数据（注意：第一次调用时可能读到无效数据，但后续正常）
    int32_t read = ADS1256_ReadData();  // 内部包含 CS 和命令
    
    // 3. 更新通道（仅在通道改变时写 MUX，但这里简单起见每次都写）
    ADS1256_SetChannal(ch);
    
    // 4. 发送 SYNC 和 WAKEUP 启动下一次转换
    ADS1256_WriteCmd(CMD_SYNC);
    delay_us(1);  // 满足 t11
    ADS1256_WriteCmd(CMD_WAKEUP);
    // 不需要额外延时，下一次循环会等待 DRDY
    
    return read;
}

/**
  * @brief  从缓冲区读取ADC采样结果
  * @param  ch: 通道号 (0-7)
  * @retval ADC采集结果
  */
int32_t ADS1256_GetAdc(uint8_t ch)
{
    int32_t iTemp;
    
    if (ch > 7)
        return 0;
    
    ADS1256_StopScan();
    iTemp = AdcNow[ch];
    ADS1256_StartScan();
    
    return iTemp;
}

/**
  * @brief  启用DRDY外部中断扫描模式
  * @param  无
  * @retval 无
  */
void ADS1256_StartScan(void)
{
    GPIO_InitTypeDef GPIO_Initure = {0};
    __HAL_RCC_GPIOA_CLK_ENABLE();
    
    GPIO_Initure.Pin = GPIO_PIN_11;
    GPIO_Initure.Mode = GPIO_MODE_IT_FALLING;  // 下降沿触发
    GPIO_Initure.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(GPIOA, &GPIO_Initure);
    
    HAL_NVIC_SetPriority(EXTI15_10_IRQn, 8, 0);
    HAL_NVIC_EnableIRQ(EXTI15_10_IRQn);
}

/**
  * @brief  禁用DRDY外部中断
  * @param  无
  * @retval 无
  */
void ADS1256_StopScan(void)
{
    GPIO_InitTypeDef GPIO_Initure = {0};
    __HAL_RCC_GPIOA_CLK_ENABLE();
    
    HAL_NVIC_DisableIRQ(EXTI15_10_IRQn);
    
    GPIO_Initure.Pin = GPIO_PIN_11;
    GPIO_Initure.Mode = GPIO_MODE_INPUT;
    GPIO_Initure.Pull = GPIO_PULLUP;
    GPIO_Initure.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOA, &GPIO_Initure);
}

/**
  * @brief  中断服务程序内的处理
  * @param  无
  * @retval 无
  */
void ADS1256_ISR(void)
{
    if (ScanMode == 0)  // 单端模式
    {
        if (adc_flag == 1)
        {
            ADS1256_SetChannal(Channel);
            delay_us(10);
            ADS1256_WriteCmd(CMD_SYNC);
            delay_us(10);
            ADS1256_WriteCmd(CMD_WAKEUP);
            delay_us(10);
            adc_flag = 0;
        }
        AdcNow[Channel] = ADS1256_ReadData();
    }
}

/**
  * @brief  ADS1256延时函数（软件延时）
  * @param  t: 延时计数值
  * @retval 无
  */
void ADS1256_Delay(uint16_t t)
{
    do {
        ;
    } while (--t);
}

/**
  * @brief  单通道持续采集（推荐在FreeRTOS任务中调用）
  * @param  channel: 要采集的通道号 (0-7)
  * @retval 无
  */
void ADS1256_ContinuousRead(uint8_t channel)
{
    if (channel > 7)
        return;
    
    AdcNow[channel] = ADS1256_ReadAdc(channel);
}

/**
  * @brief  GPIO 外部中断回调函数
  * @param  GPIO_Pin: 触发中断的引脚号
  * @retval 无
  * @note   由 HAL_GPIO_EXTI_IRQHandler 调用
  */
// void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
// {
//     if (GPIO_Pin == GPIO_PIN_11)  // PA11 = DRDY
//     {
//         ADS1256_ISR();  // 调用 ADS1256 中断处理函数
//     }
// }
// void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
// {
//     if (GPIO_Pin == GPIO_PIN_11)  // PA11 = DRDY 
//     {
//         if (ADC_TaskHandle != NULL) {
//             // 中断绝不碰 SPI，只喊 Task 起床干活！
//             osThreadFlagsSet(ADC_TaskHandle, 0x0001); 
//         }
//     }
// }

// /**
//   * @brief  GPIO 外部中断回调函数
//   * @note   DRDY 下降沿触发。只负责拉低片选并启动 DMA，绝不阻塞 CPU！
//   */
// void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
// {
//     if (GPIO_Pin == GPIO_PIN_11)  // PA11 = DRDY 
//     {
//         // 确保 SPI 当前空闲，防止上一个数据还没搬完就触发下一次
//         if (hspi1.State == HAL_SPI_STATE_READY) 
//         {
//             ADS1256_CS_L; // 拉低片选，准备接收数据
            
//             // 启动 DMA 收发：发送 3 个 0xFF，同时接收 3 个字节到 spi_rx_buf
//             HAL_SPI_TransmitReceive_DMA(&hspi1, spi_dummy_tx, spi_rx_buf, 3);
//         }
//     }
// }



/**
  * @brief  GPIO 外部中断回调函数
  */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == GPIO_PIN_11)  // PA11 = DRDY 
    {
        // 1. 纯裸机寄存器速度，瞬间把 3 个字节数据“吸”进数组，大约只要 10 us
        AdcNow[1] = ADS1256_ReadData_RDATAC_Fast(); 
        
        isr_sample_count++;
        
        // 2. 【核心魔法】每采集 1000 个点，才去唤醒一次 RTOS 任务！
        // 这样 RTOS 任务一秒钟只会醒来 30 次，CPU 负荷瞬间暴降！
        if (isr_sample_count >= 1000) 
        {
            isr_sample_count = 0;
            if (ADC_TaskHandle != NULL) {
                osThreadFlagsSet(ADC_TaskHandle, 0x0001); 
            }
        }
    }
}

void HAL_SPI_TxRxCpltCallback(SPI_HandleTypeDef *hspi)
{
    if (hspi->Instance == SPI1)
    {
        ADS1256_CS_H;  // 3 个字节接收完毕，拉高片选结束本次 SPI 通信

        // 把 DMA 搬回来的 3 个字节拼成 32 位有符号整数
        uint32_t read = (spi_rx_buf[0] << 16) | (spi_rx_buf[1] << 8) | spi_rx_buf[2];
        
        if (read & 0x800000)
        {
            read -= 0x800000;
            read += 0x80000000;
        }
        
        // 存入全局数组（假设固定采集通道 1）
        AdcNow[1] = (int32_t)read;

        // 数据彻底准备好了，唤醒 FreeRTOS 的 ADC_Task 去处理/打印
        if (ADC_TaskHandle != NULL) {
            osThreadFlagsSet(ADC_TaskHandle, 0x0001); 
        }
    }
}
/* USER CODE END 1 */

