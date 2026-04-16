#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
STM32F407 ADS1256 采样率测试脚本
用于测试实际采样速率和数据吞吐量
"""

import serial
import time
import sys
from datetime import datetime

def test_sampling_rate(port='COM8', baudrate=115200, test_duration=10):
    """
    测试采样率
    
    参数:
        port: 串口名称 (Windows: COM8, Linux: /dev/ttyUSB0)
        baudrate: 波特率
        test_duration: 测试时长（秒）
    """
    
    print("=" * 70)
    print("STM32F407 ADS1256 采样率测试")
    print("=" * 70)
    print(f"串口: {port}")
    print(f"波特率: {baudrate}")
    print(f"测试时长: {test_duration}s")
    print("=" * 70)
    
    try:
        # 打开串口
        ser = serial.Serial(port, baudrate, timeout=1)
        time.sleep(2)  # 等待设备初始化
        print("✓ 串口已连接")
        
        # 清空缓冲区
        ser.reset_input_buffer()
        print("✓ 缓冲区已清空\n")
        
        # 统计变量
        sample_count = 0
        line_count = 0
        bytes_received = 0
        start_time = time.time()
        last_sample = 0
        
        print("开始接收数据...")
        print("-" * 70)
        
        while time.time() - start_time < test_duration:
            try:
                # 读取一行数据
                line = ser.readline()
                if not line:
                    continue
                
                bytes_received += len(line)
                line_str = line.decode('utf-8', errors='ignore').strip()
                
                # 解析数据行 (格式: "Sample 1000: Ch1 = -12345 (0x...")
                if "Sample" in line_str and "Ch1" in line_str:
                    line_count += 1
                    
                    # 提取采样数
                    try:
                        parts = line_str.split()
                        sample_num = int(parts[1].rstrip(':'))
                        
                        # 计算这批的采样数
                        if line_count == 1:
                            last_sample = sample_num
                        else:
                            batch_samples = sample_num - last_sample
                            sample_count += batch_samples
                            last_sample = sample_num
                        
                        # 显示进度
                        elapsed = time.time() - start_time
                        print(f"[{elapsed:.1f}s] {line_str}")
                    except (ValueError, IndexError):
                        pass
                
            except Exception as e:
                pass
        
        # 关闭串口
        ser.close()
        print("-" * 70)
        
        # 计算结果
        elapsed_time = time.time() - start_time
        
        # 加上最后一行的样本数（如果有）
        if line_count > 0:
            sample_count += 1000  # 最后一条消息代表 1000 个样本
        
        actual_sps = sample_count / elapsed_time if elapsed_time > 0 else 0
        throughput_kbps = (bytes_received * 8) / (elapsed_time * 1000)
        throughput_mbps = throughput_kbps / 1000
        
        print("\n" + "=" * 70)
        print("测试结果")
        print("=" * 70)
        print(f"测试时长:        {elapsed_time:.2f} s")
        print(f"接收数据行数:    {line_count} 行")
        print(f"接收总字节数:    {bytes_received} bytes")
        print(f"\n采集样本数:     {sample_count} 个")
        print(f"实际采样率:     {actual_sps:.2f} SPS")
        print(f"理论采样率:     30000 SPS")
        print(f"采样率效率:     {(actual_sps/30000)*100:.1f}%")
        
        print(f"\n串口吞吐量:     {throughput_kbps:.2f} kbps")
        print(f"                {throughput_mbps:.4f} Mbps")
        print(f"                {bytes_received/elapsed_time/1024:.2f} KB/s")
        
        print("\n" + "=" * 70)
        
        # 性能建议
        print("性能建议:")
        print("-" * 70)
        if actual_sps < 25000:
            print("⚠ 采样率偏低，检查：")
            print("  1. 通道切换时间")
            print("  2. DRDY 等待时间")
            print("  3. CPU 占用率")
        elif actual_sps > 29000:
            print("✓ 采样率接近理论值（30kSPS）")
        
        if throughput_kbps > 800:
            print("⚠ 串口吞吐量较大，检查：")
            print("  1. 串口波特率 (建议 ≥ 460800)")
            print("  2. 打印频率（当前每 1000 次采样打印一次）")
        
        if bytes_received > 0:
            avg_line_size = bytes_received / line_count if line_count > 0 else 0
            print(f"✓ 平均每行数据：{avg_line_size:.0f} bytes")
        
        print("=" * 70)
        
    except serial.SerialException as e:
        print(f"❌ 串口错误: {e}")
        print(f"\n可用串口列表 (Windows):")
        print("  COM1, COM2, COM3, COM4, ...")
        print(f"\n可用串口列表 (Linux/Mac):")
        print("  /dev/ttyUSB0, /dev/ttyUSB1, ...")
        sys.exit(1)
    except KeyboardInterrupt:
        print("\n\n测试被中断")
        sys.exit(0)


def main():
    """主函数"""
    import argparse
    
    parser = argparse.ArgumentParser(
        description='STM32F407 ADS1256 采样率测试脚本'
    )
    parser.add_argument(
        '-p', '--port',
        default='COM3',
        help='串口名称 (默认: COM3)'
    )
    parser.add_argument(
        '-b', '--baudrate',
        type=int,
        default=115200,
        help='波特率 (默认: 115200)'
    )
    parser.add_argument(
        '-d', '--duration',
        type=int,
        default=10,
        help='测试时长，秒 (默认: 10s)'
    )
    
    args = parser.parse_args()
    
    test_sampling_rate(
        port=args.port,
        baudrate=args.baudrate,
        test_duration=args.duration
    )


if __name__ == '__main__':
    main()
