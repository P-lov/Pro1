#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
STM32F407 ADS1256 诊断测试脚本 - 简化版
只关注核心问题：接收数据大小和发送间隔
"""

import serial
import struct
import time
import sys

EXPECTED_BATCH_SIZE = 1024  # 应该打包的样本数
EXPECTED_BYTES = EXPECTED_BATCH_SIZE * 4  # 4096 字节
SAMPLE_RATE = 1000  # 1000 SPS
EXPECTED_INTERVAL_MS = (EXPECTED_BATCH_SIZE / SAMPLE_RATE) * 1000  # 应该 1024ms

def test_adc(port='COM8', baudrate=115200, duration=60):
    """
    简单的 ADC 数据接收测试
    关键关注：
    1. 每批接收多少字节？
    2. 批次间隔是多少？
    3. 数据是否越界？
    """
    
    print("=" * 90)
    print("STM32F407 ADS1256 诊断测试 (1024点/批模式)")
    print("=" * 90)
    print(f"串口: {port}")
    print(f"波特率: {baudrate}")
    print(f"采样率: {SAMPLE_RATE} SPS")
    print(f"目标批大小: {EXPECTED_BATCH_SIZE} 样本 = {EXPECTED_BYTES} 字节")
    print(f"预期间隔: {EXPECTED_INTERVAL_MS:.0f}ms (={EXPECTED_BATCH_SIZE}/{SAMPLE_RATE}*1000)")
    print("=" * 90 + "\n")
    
    try:
        ser = serial.Serial(port, baudrate, timeout=1)
        time.sleep(2)
        ser.reset_input_buffer()
        print("✓ 串口连接成功\n")
        
        # 统计
        batch_num = 0
        last_time = time.time()
        start_time = last_time
        buffer = b''
        intervals = []
        batch_sizes = []
        data_issues = []
        
        print(f"{'时间':<8} {'批号':<6} {'字节数':<8} {'样本数':<8} {'间隔(ms)':<10} {'状态':<20}")
        print("-" * 90)
        
        while time.time() - start_time < duration:
            # 接收数据
            chunk = ser.read(4096)
            if chunk:
                buffer += chunk
            
            # 尝试从缓冲区提取完整的批
            while len(buffer) >= EXPECTED_BYTES:
                batch_data = buffer[:EXPECTED_BYTES]
                buffer = buffer[EXPECTED_BYTES:]
                
                batch_num += 1
                current_time = time.time()
                interval = (current_time - last_time) * 1000
                last_time = current_time
                
                # 解析样本数
                samples = struct.unpack('<' + 'i' * EXPECTED_BATCH_SIZE, batch_data)
                
                # 检查数据有效性
                max_val = max(samples)
                min_val = min(samples)
                status = "✓ 正常"
                
                if max_val > 8388607 or min_val < -8388608:
                    status = "⚠️ 越界"
                    data_issues.append((batch_num, max_val, min_val))
                
                if batch_num > 1:
                    intervals.append(interval)
                
                batch_sizes.append(len(batch_data) // 4)
                
                # 判断间隔是否正常
                if batch_num > 1:
                    if abs(interval - EXPECTED_INTERVAL_MS) > 200:
                        status += " | ⚠️ 间隔异常"
                
                elapsed = current_time - start_time
                print(f"{elapsed:7.2f}s #{batch_num:<4} {len(batch_data):<7} "
                      f"{len(batch_data)//4:<7} {interval:9.1f}  {status:<20}")
            
            time.sleep(0.01)
        
        ser.close()
        print("-" * 90)
        
        # 统计分析
        print("\n" + "=" * 90)
        print("测试结果分析")
        print("=" * 90)
        
        print(f"\n【接收统计】")
        print(f"  总批次: {batch_num}")
        print(f"  总字节: {sum(batch_sizes) * 4}")
        print(f"  总样本: {sum(batch_sizes)}")
        print(f"  测试时长: {time.time() - start_time:.1f}s")
        
        # 批大小检查
        print(f"\n【批大小检查】")
        if batch_sizes:
            min_size = min(batch_sizes)
            max_size = max(batch_sizes)
            avg_size = sum(batch_sizes) / len(batch_sizes)
            
            print(f"  预期大小: {EXPECTED_BATCH_SIZE} 样本")
            print(f"  最小批: {min_size} 样本")
            print(f"  最大批: {max_size} 样本")
            print(f"  平均批: {avg_size:.1f} 样本")
            
            if min_size == max_size == EXPECTED_BATCH_SIZE:
                print(f"  ✓ 所有批次大小一致！")
            else:
                print(f"  ⚠️ 批次大小不一致！（应该每批都是 {EXPECTED_BATCH_SIZE}）")
        
        # 间隔检查
        print(f"\n【发送间隔检查】")
        if intervals:
            min_interval = min(intervals)
            max_interval = max(intervals)
            avg_interval = sum(intervals) / len(intervals)
            
            print(f"  预期间隔: {EXPECTED_INTERVAL_MS:.0f}ms")
            print(f"  最小间隔: {min_interval:.1f}ms")
            print(f"  最大间隔: {max_interval:.1f}ms")
            print(f"  平均间隔: {avg_interval:.1f}ms")
            
            tolerance = 100  # 容差100ms
            if abs(avg_interval - EXPECTED_INTERVAL_MS) < tolerance:
                print(f"  ✓ 间隔正常！")
            else:
                print(f"  ✗ 间隔异常！偏差 {avg_interval - EXPECTED_INTERVAL_MS:+.0f}ms")
        
        # 数据质量检查
        print(f"\n【数据质量检查】")
        if data_issues:
            print(f"  ⚠️ 检测到 {len(data_issues)} 批数据越界：")
            for batch_id, max_val, min_val in data_issues[:5]:  # 只显示前5个
                print(f"     批次 #{batch_id}: max={max_val}, min={min_val}")
        else:
            print(f"  ✓ 所有数据都在有效范围内")
        
        # 最终诊断
        print(f"\n【诊断结论】")
        if (min_size == max_size == EXPECTED_BATCH_SIZE and 
            abs(avg_interval - EXPECTED_INTERVAL_MS) < 100 and
            len(data_issues) == 0):
            print(f"  ✅ 系统运行正常！所有指标都达标。")
        elif batch_sizes and min_size != max_size:
            print(f"  ⚠️ 批次大小不一致，可能是缓冲区问题")
        elif intervals and abs(avg_interval - EXPECTED_INTERVAL_MS) > 100:
            print(f"  ⚠️ 间隔不稳定，可能是采样率设置错误或信号机制问题")
        elif len(data_issues) > 0:
            print(f"  ⚠️ 数据越界，可能是电气问题或 ADC 配置问题")
        
        print("=" * 90)
        
    except serial.SerialException as e:
        print(f"✗ 串口错误: {e}")
        print(f"  请检查: 1. 设备连接  2. 串口号({port})  3. 波特率({baudrate})")
        sys.exit(1)
    except KeyboardInterrupt:
        print("\n\n用户中止测试")
        ser.close()
        sys.exit(0)
    except Exception as e:
        print(f"✗ 错误: {e}")
        import traceback
        traceback.print_exc()
        sys.exit(1)


if __name__ == '__main__':
    import argparse
    
    parser = argparse.ArgumentParser(description='STM32F407 ADS1256 诊断测试')
    parser.add_argument('--port', '-p', default='COM8', help='串口 (默认: COM8)')
    parser.add_argument('--baud', '-b', type=int, default=115200, help='波特率 (默认: 115200)')
    parser.add_argument('--time', '-t', type=int, default=60, help='测试时长秒数 (默认: 60)')
    
    args = parser.parse_args()
    
    test_adc(port=args.port, baudrate=args.baud, duration=args.time)
