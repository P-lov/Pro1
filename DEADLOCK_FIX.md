# 代码卡死问题诊断与修复

## 问题分析

### 1. **根本原因**：delay_us() 死循环

```c
// 原始（有问题）的实现
while ((DWT->CYCCNT - start_ticks) < ticks);  // ❌ 无符号溢出处理不正确
```

**问题**：
- DWT->CYCCNT 是 32 位计数器，会从 0xFFFFFFFF 溢出到 0x00000000
- 无符号减法在溢出时行为不可预测，可能导致退出条件永不满足
- 如果 DWT 计数器没有正确初始化，CYCCNT 不递增，导致永久卡死

### 2. **次要原因**：无超时保护的 DRDY 等待

```c
// 在 ADS1256_ReadAdc() 中
while (ADS1256_DRDY == GPIO_PIN_RESET);  // ❌ 可能永远卡死
while (ADS1256_DRDY == GPIO_PIN_SET);    // ❌ 可能永远卡死
```

**问题**：
- 如果 DRDY 信号异常（硬件故障、配置错误），循环永不退出
- 无法诊断问题原因

### 3. **初始化问题**：重复初始化 DWT 和 ADS1256

```c
// main.c 中
DWT_Init();
ADS1256_Init();

// 同时 freertos.c 的 vADC_Task 中也调用了
DWT_Init();
ADS1256_Init();
```

**问题**：
- 不必要的重复初始化
- ADS1256_Init() 调用多次会多次执行延迟，可能加重问题

---

## 修复方案

### 修复 1：改进 delay_us() 实现 - 处理溢出

**文件**：`Core/Src/spi.c` (行 28-60)

```c
// 新版本 - 带初始化标记和溢出处理
static volatile uint8_t dwt_initialized = 0;

static inline void delay_us(uint32_t us)
{
    if (!dwt_initialized) {
        // DWT 未初始化，降级为毫秒级延迟
        HAL_Delay((us + 999) / 1000);
        return;
    }
    
    uint32_t ticks = us * (SystemCoreClock / 1000000);
    uint32_t start = DWT->CYCCNT;
    uint32_t end = start + ticks;
    
    if (end > start) {
        // 正常情况（无溢出）
        while (DWT->CYCCNT < end && DWT->CYCCNT >= start);
    } else {
        // 溢出情况 - 计数器跨越 0xFFFFFFFF -> 0x00000000
        while (DWT->CYCCNT >= start || DWT->CYCCNT < end);
    }
}
```

**改进点**：
- ✅ 安全处理计数器溢出
- ✅ DWT 未初始化时自动降级到 HAL_Delay（毫秒级）
- ✅ 避免无限等待

### 修复 2：DWT_Init() - 防止重复初始化

**文件**：`Core/Src/spi.c` (行 62-75)

```c
void DWT_Init(void)
{
    if (dwt_initialized) {
        return;  // ✅ 防止重复初始化
    }
    
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
    DWT->CYCCNT = 0;
    
    dwt_initialized = 1;
}
```

**改进点**：
- ✅ 幂等性：多次调用只初始化一次
- ✅ 标记计数器初始化状态，delay_us() 可用

### 修复 3：ADS1256_WaitDRDY() - 添加超时保护

**文件**：`Core/Src/spi.c` (行 384-406)

```c
uint32_t ADS1256_WaitDRDY_Timeout(uint32_t timeout_ms)
{
    uint32_t start_time = HAL_GetTick();
    
    while (ADS1256_DRDY != GPIO_PIN_RESET)
    {
        if ((HAL_GetTick() - start_time) > timeout_ms)
        {
            return 1;  // ❌ 超时失败
        }
    }
    return 0;  // ✅ 成功
}

void ADS1256_WaitDRDY(void)
{
    ADS1256_WaitDRDY_Timeout(1000);  // 1 秒超时
}
```

**改进点**：
- ✅ 基于 HAL_GetTick() 的可靠超时
- ✅ 返回状态码，调用者可检查
- ✅ 可配置的超时时间

### 修复 4：ADS1256_ReadAdc() - 全面超时保护

**文件**：`Core/Src/spi.c` (行 497-550)

```c
int32_t ADS1256_ReadAdc(uint8_t ch)
{
    int32_t read = 0;
    uint32_t timeout_start;
    uint32_t timeout_ms = 100;  // ✅ 100ms 超时
    
    // 等待DRDY变高
    timeout_start = HAL_GetTick();
    while (ADS1256_DRDY == GPIO_PIN_RESET)
    {
        if ((HAL_GetTick() - timeout_start) > timeout_ms) {
            return 0;  // ❌ 超时，返回0
        }
    }
    
    // 等待DRDY变低
    timeout_start = HAL_GetTick();
    while (ADS1256_DRDY == GPIO_PIN_SET)
    {
        if ((HAL_GetTick() - timeout_start) > timeout_ms) {
            return 0;  // ❌ 超时，返回0
        }
    }
    
    ADS1256_SetChannal(ch);
    delay_ms(1);  // ✅ 用 delay_ms（毫秒级），更可靠
    
    ADS1256_WriteCmd(CMD_SYNC);
    delay_ms(1);
    
    ADS1256_WriteCmd(CMD_WAKEUP);
    delay_ms(2);  // 原来是 delay_us(25)，现在改为 2ms
    
    // ... (更多超时保护的等待) ...
    
    read = ADS1256_ReadData();
    return read;
}
```

**改进点**：
- ✅ **关键**：所有等待都有超时保护
- ✅ 改用 delay_ms() 代替 delay_us()（初始化时 delay_us 不可靠）
- ✅ 检测硬件故障（DRDY 不动作）

### 修复 5：ADS1256_Init() - 添加调试和超时

**文件**：`Core/Src/spi.c` (行 431-493)

```c
void ADS1256_Init(void)
{
    // ... GPIO 初始化 ...
    log_puts("ADS1256: GPIO pins configured\r\n");
    
    ADS1256_ResetHard();
    delay_ms(10);
    log_puts("ADS1256: Hardware reset done\r\n");
    
    ADS1256_WriteReg(REG_STATUS, 0xF4);
    delay_ms(5);
    log_puts("ADS1256: Status register written\r\n");
    
    ADS1256_WriteCmd(CMD_SELFCAL);
    if (ADS1256_WaitDRDY_Timeout(1000) == 0) {
        log_puts("ADS1256: Self-calibration completed\r\n");
    } else {
        log_puts("ADS1256: ERROR - Self-calibration timeout!\r\n");  // ❌ 诊断
    }
    
    // ... 参数配置 ...
    
    delay_ms(5);  // ✅ 改用 delay_ms 替代 delay_us(50)
    log_puts("ADS1256: ADC parameters configured - 30K SPS\r\n");
}
```

**改进点**：
- ✅ 逐步的调试日志输出
- ✅ 超时检测和错误报告
- ✅ 改用 delay_ms() 确保可靠

### 修复 6：freertos.c - 移除重复初始化

**文件**：`Core/Src/freertos.c` (vADC_Task)

```c
// 原来的（有问题）
void vADC_Task(void *argument)
{
    DWT_Init();          // ❌ 移除：已在 main() 中调用
    ADS1256_Init();      // ❌ 移除：已在 main() 中调用
    
    // ... 采集循环 ...
}

// 修复后
void vADC_Task(void *argument)
{
    log_puts("ADC_Task started - ready to sample Ch1\r\n");
    
    for(;;)
    {
        adc_data = ADS1256_ReadAdc(1);  // ✅ 只做采集，不做初始化
        // ...
    }
}
```

**改进点**：
- ✅ 清晰的初始化分离
- ✅ main() 负责硬件初始化
- ✅ vADC_Task 只负责采集

### 新增函数声明 (spi.h)

```c
uint32_t ADS1256_WaitDRDY_Timeout(uint32_t timeout_ms);  // 带超时的等待
```

---

## 测试步骤

### 步骤 1：编译
```bash
# VS Code 中
Ctrl+Shift+B  # 构建
```

### 步骤 2：烧录
```bash
# 使用 STLink 烧录固件到 STM32F407
```

### 步骤 3：查看调试输出
```
ADS1256: GPIO pins configured
ADS1256: Hardware reset done
ADS1256: Status register written
ADS1256: Self-calibration completed
ADS1256: ADC parameters configured - 30K SPS
ADC_Task started - ready to sample Ch1
Sample 1000: Ch1 = 123456 (0x0001E240)
Sample 2000: Ch1 = 123489 (0x0001E261)
...
```

### 步骤 4：运行测试脚本
```bash
python test_sampling_rate.py -p COM8 -b 115200 -d 10
```

**预期结果**（修复后）：
- ✅ 收到大量数据
- ✅ SPS 显示 ~28000-30000（不再是 0）
- ✅ 无卡死现象

---

## 故障排查

### 症状：仍然卡死在初始化

**可能原因**：
1. 代码未重新编译
2. 未烧录到设备
3. SystemCoreClock 配置错误

**解决方案**：
```c
// 在 delay_us() 中添加调试
log_puts("delay_us: DWT enabled\r\n");  // 检查是否执行
```

### 症状：收到错误信息 "Self-calibration timeout"

**可能原因**：
1. ADS1256 硬件连接不正确
2. DRDY 信号线未连接或故障
3. SPI 时钟频率过高

**解决方案**：
```c
// 检查 DRDY 状态
log_puts("DRDY pin status: %d\r\n", ADS1256_DRDY);
```

### 症状：采样率为 0

**可能原因**：
1. vADC_Task 没有执行
2. log_puts() 无法发送
3. USART1 未初始化

**解决方案**：
- 检查 main() 中 osKernelStart() 是否被调用
- 检查 USART1 的波特率（应为 115200）

---

## 总结

这些修复确保了：

| 原问题 | 修复方案 | 结果 |
|-------|---------|------|
| delay_us() 死循环 | 溢出处理 + 初始化检查 | 安全的微秒级延迟 |
| DRDY 等待卡死 | 超时保护 | 检测硬件故障 |
| 重复初始化 | 幂等性检查 | 清晰的初始化流程 |
| 无调试信息 | 添加 log_puts() | 诊断能力增强 |
| delay_us 不可靠 | 用 delay_ms 替代 | 初始化更稳定 |

**预期改进**：系统应该正常启动完成初始化，vADC_Task 开始采集数据，每秒打印采样进度，测试脚本能收到数据并计算 SPS。

