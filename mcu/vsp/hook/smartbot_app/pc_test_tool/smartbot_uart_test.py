#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
SmartBot UART Protocol Test Tool
用于测试 MCU 与模组之间的 UART 通信
"""

import serial
import struct
import time
import sys
from enum import IntEnum
from typing import Optional, Tuple

# ==================== 协议定义 ====================

class FrameHeader(IntEnum):
    """帧头定义"""
    FIRST = 0x55
    SECOND = 0xAA

class ProtocolVersion(IntEnum):
    """协议版本"""
    MCU_TX = 0x03      # MCU -> 模组
    MCU_RX = 0x00      # 模组 -> MCU

class CommandWord(IntEnum):
    """命令字"""
    VOICE_CMD = 0x92

class SubCommand(IntEnum):
    """子命令定义"""
    GET_MCU_VERSION = 0x01
    SET_MIC_PARAM = 0x02
    SET_SPK_PARAM = 0x03
    SET_AWAKE_GPIO = 0x04
    SEND_MIC_DATA = 0x05
    RECV_SPK_DATA = 0x06
    SET_OFFLINE_VOICE = 0x07
    SEND_AWAKE_EVENT = 0x08
    SEND_TIMEOUT_EVENT = 0x09
    GET_OFFLINE_VOICE_STATUS = 0x0A
    MCU_DATA_QUERY = 0xD7
    SET_USER_KWS = 0x11  # 设置自定义唤醒词
    FACTORY_TEST_AUDIO_PEAK_FREQ_CMD = 0xEF  # 工厂测试-音频频率峰值检测
    SET_MAJOR_KWS_CMD = 0xF8  # 设置主唤醒词

class OperationResult(IntEnum):
    """操作结果"""
    SUCCESS = 0x00
    FAILURE = 0x01

# ==================== SmartBot UART 协议类 ====================

class SmartBotUART:
    """SmartBot UART 协议处理类"""

    PROTOCOL_HEAD_LEN = 6

    def __init__(self, port: str, baudrate: int = 115200, timeout: float = 1.0):
        """
        初始化 UART 连接

        Args:
            port: 串口号 (如 'COM3' 或 '/dev/ttyUSB0')
            baudrate: 波特率，默认 115200
            timeout: 读取超时时间（秒）
        """
        self.port = port
        self.baudrate = baudrate
        self.timeout = timeout
        self.serial = None
        self.is_connected = False
        self.enable_raw_print = False  # 控制是否打印原始数据（默认关闭以提高性能）

    def connect(self) -> bool:
        """连接串口"""
        try:
            self.serial = serial.Serial(
                port=self.port,
                baudrate=self.baudrate,
                timeout=self.timeout,
                bytesize=serial.EIGHTBITS,
                parity=serial.PARITY_NONE,
                stopbits=serial.STOPBITS_ONE
            )
            self.is_connected = True
            print(f"✓ 串口连接成功: {self.port} @ {self.baudrate} bps")
            return True
        except Exception as e:
            print(f"✗ 串口连接失败: {e}")
            return False

    def disconnect(self):
        """断开串口连接"""
        if self.serial and self.serial.is_open:
            self.serial.close()
            self.is_connected = False
            print("✓ 串口已断开")

    def _calculate_checksum(self, data: bytes) -> int:
        """计算校验和"""
        return sum(data) % 256

    def _build_frame(self, sub_cmd: int, data: bytes = b'') -> bytes:
        """
        构建协议帧

        帧结构:
        [帧头1] [帧头2] [版本] [命令字] [数据长度H] [数据长度L] [子命令] [数据...] [校验和]
        """
        # 数据长度 = 子命令(1字节) + 数据
        data_len = 1 + len(data)

        # 构建帧头
        frame = bytearray()
        frame.append(FrameHeader.FIRST)
        frame.append(FrameHeader.SECOND)
        frame.append(ProtocolVersion.MCU_TX)
        frame.append(CommandWord.VOICE_CMD)

        # 数据长度（大端序）
        frame.append((data_len >> 8) & 0xFF)
        frame.append(data_len & 0xFF)

        # 子命令和数据
        frame.append(sub_cmd)
        frame.extend(data)

        # 计算校验和
        checksum = self._calculate_checksum(frame)
        frame.append(checksum)

        return bytes(frame)

    def send_frame(self, sub_cmd: int, data: bytes = b'') -> bool:
        """发送帧"""
        if not self.is_connected:
            print("✗ 串口未连接")
            return False

        frame = self._build_frame(sub_cmd, data)
        try:
            self.serial.write(frame)
            # if self.enable_raw_print:
            #     self._print_hex("TX", frame)
            return True
        except Exception as e:
            print(f"✗ 发送失败: {e}")
            return False

    def recv_frame(self) -> Optional[Tuple[int, bytes]]:
        """
        接收帧

        Returns:
            (sub_cmd, data) 或 None
        """
        if not self.is_connected:
            print("✗ 串口未连接")
            return None

        try:
            # 查找帧头
            while True:
                byte = self.serial.read(1)
                if not byte:
                    return None
                if byte[0] == FrameHeader.FIRST:
                    break

            # 读取第二个帧头
            byte = self.serial.read(1)
            if not byte or byte[0] != FrameHeader.SECOND:
                print("✗ 帧头错误")
                return None

            # 读取协议头剩余部分
            header = self.serial.read(4)
            if len(header) < 4:
                print("✗ 协议头不完整")
                return None

            version = header[0]
            cmd = header[1]
            data_len = (header[2] << 8) | header[3]

            # 读取数据和校验和
            frame_data = self.serial.read(data_len + 1)
            if len(frame_data) < data_len + 1:
                print("✗ 数据不完整")
                return None

            # 验证校验和
            full_frame = bytearray()
            full_frame.append(FrameHeader.FIRST)
            full_frame.append(FrameHeader.SECOND)
            full_frame.append(version)
            full_frame.append(cmd)
            full_frame.append(header[2])
            full_frame.append(header[3])
            full_frame.extend(frame_data[:-1])

            expected_checksum = self._calculate_checksum(full_frame)
            actual_checksum = frame_data[-1]

            if expected_checksum != actual_checksum:
                print(f"✗ 校验和错误: 期望 {expected_checksum:02X}, 实际 {actual_checksum:02X}")
                return None

            # 提取子命令和数据
            sub_cmd = frame_data[0]
            data = frame_data[1:-1]

            full_frame.append(actual_checksum)
            # if self.enable_raw_print:
            #     self._print_hex("RX", bytes(full_frame))

            return (sub_cmd, data)

        except Exception as e:
            print(f"✗ 接收失败: {e}")
            return None

    @staticmethod
    def _print_hex(prefix: str, data: bytes):
        """打印十六进制数据"""
        hex_str = ' '.join(f'{b:02X}' for b in data)
        print(f"[{prefix}] {hex_str}")

# ==================== 测试用例 ====================

class SmartBotTest:
    """测试用例集合"""

    def __init__(self, uart: SmartBotUART):
        self.uart = uart

    def test_query_version(self):
        """测试：查询 MCU 版本"""
        print("\n=== 测试：查询 MCU 版本 ===")
        self.uart.send_frame(SubCommand.GET_MCU_VERSION)

        result = self.uart.recv_frame()
        if result:
            sub_cmd, data = result
            print(f"✓ 收到版本响应: {data.decode('utf-8', errors='ignore')}")

    def test_set_mic_param(self):
        """测试：设置 MIC 参数"""
        print("\n=== 测试：设置 MIC 参数 ===")

        # MIC 参数: 采样率(4字节) + 位宽(1字节) + 通道数(1字节) + 增益(1字节) + 格式(1字节) + 最大接收长度(4字节)
        mic_param = struct.pack('>I', 16000)  # 采样率 16kHz
        mic_param += struct.pack('B', 16)     # 16 bit
        mic_param += struct.pack('B', 1)      # 单声道
        mic_param += struct.pack('B', 0)      # 增益
        mic_param += struct.pack('B', 0)      # PCM 格式
        mic_param += struct.pack('>I', 1024)  # 最大接收长度

        self.uart.send_frame(SubCommand.SET_MIC_PARAM, mic_param)

        result = self.uart.recv_frame()
        if result:
            sub_cmd, data = result
            if len(data) > 0:
                result_code = data[0]
                status = "成功" if result_code == OperationResult.SUCCESS else "失败"
                print(f"✓ MIC 参数设置{status}")

    def test_set_spk_param(self):
        """测试：设置 SPK 参数"""
        print("\n=== 测试：设置 SPK 参数 ===")

        # SPK 参数: 采样率(4字节) + 位宽(1字节) + 音量(1字节) + 格式(1字节) + 最大发送长度(4字节) + 版本(1字节) + 静音脚(1字节) + 静音电平(1字节)
        spk_param = struct.pack('>I', 16000)  # 采样率 16kHz
        spk_param += struct.pack('B', 16)     # 16 bit
        spk_param += struct.pack('B', 100)    # 音量 100%
        spk_param += struct.pack('B', 0)      # PCM 格式
        spk_param += struct.pack('>I', 1024)  # 最大发送长度
        spk_param += struct.pack('B', 1)      # 版本 V1
        spk_param += struct.pack('B', 0xFF)   # 静音脚
        spk_param += struct.pack('B', 0)      # 静音电平

        self.uart.send_frame(SubCommand.SET_SPK_PARAM, spk_param)

        result = self.uart.recv_frame()
        if result:
            sub_cmd, data = result
            if len(data) > 0:
                result_code = data[0]
                status = "成功" if result_code == OperationResult.SUCCESS else "失败"
                print(f"✓ SPK 参数设置{status}")

    def test_send_awake_event(self, event_id: int = 100):
        """测试：发送唤醒事件"""
        print(f"\n=== 测试：发送唤醒事件 (ID: {event_id}) ===")

        event_data = struct.pack('>I', event_id)
        self.uart.send_frame(SubCommand.SEND_AWAKE_EVENT, event_data)
        print(f"✓ 唤醒事件已发送")

    def test_send_timeout_event(self, event_id: int = 200):
        """测试：发送超时事件"""
        print(f"\n=== 测试：发送超时事件 (ID: {event_id}) ===")

        event_data = struct.pack('>I', event_id)
        self.uart.send_frame(SubCommand.SEND_TIMEOUT_EVENT, event_data)
        print(f"✓ 超时事件已发送")

    def test_set_offline_voice_config(self):
        """测试：设置离线语音配置 (0x07) ✨ 新增"""
        print("\n=== 测试：设置离线语音配置 (0x07) ===")

        # 配置项: TRANSPORT_CHANNEL_TYPE_SET (0x00)
        # 配置值: UART_CHANNEL (0x00)
        config_data = struct.pack('BB', 0x00, 0x00)  # config_cmd, config_value

        self.uart.send_frame(SubCommand.SET_OFFLINE_VOICE, config_data)

        result = self.uart.recv_frame()
        if result:
            sub_cmd, data = result
            if len(data) > 0:
                result_code = data[0]
                status = "成功" if result_code == OperationResult.SUCCESS else "失败"
                print(f"✓ 离线语音配置设置{status}")
        else:
            print(f"✓ 离线语音配置已发送")

    def test_send_mic_data(self, data_size: int = 256):
        """测试：发送 MIC 数据"""
        print(f"\n=== 测试：发送 MIC 数据 ({data_size} 字节) ===")

        # 构造测试数据
        test_data = bytes(range(256)) * (data_size // 256 + 1)
        test_data = test_data[:data_size]

        self.uart.send_frame(SubCommand.SEND_MIC_DATA, test_data)
        print(f"✓ MIC 数据已发送")

    def run_all_tests(self):
        """运行所有测试"""
        print("\n" + "="*50)
        print("SmartBot UART 协议测试")
        print("="*50)

        self.test_query_version()
        time.sleep(0.5)

        self.test_set_mic_param()
        time.sleep(0.5)

        self.test_set_spk_param()
        time.sleep(0.5)

        self.test_set_offline_voice_config()  # ✨ 新增测试
        time.sleep(0.5)

        self.test_send_awake_event(100)
        time.sleep(0.5)

        self.test_send_timeout_event(200)
        time.sleep(0.5)

        self.test_send_mic_data(256)

        print("\n" + "="*50)
        print("所有测试完成")
        print("="*50)

# ==================== 主程序 ====================

def main():
    """主程序"""
    if len(sys.argv) < 2:
        print("用法: python smartbot_uart_test.py <串口号> [波特率]")
        print("例如: python smartbot_uart_test.py COM3 115200")
        print("      python smartbot_uart_test.py /dev/ttyUSB0 115200")
        sys.exit(1)

    port = sys.argv[1]
    baudrate = int(sys.argv[2]) if len(sys.argv) > 2 else 115200

    uart = SmartBotUART(port, baudrate)

    if not uart.connect():
        sys.exit(1)

    try:
        tester = SmartBotTest(uart)
        tester.run_all_tests()
    finally:
        uart.disconnect()

if __name__ == '__main__':
    main()

