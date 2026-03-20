#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
SmartBot UART 交互式测试工具
支持实时命令输入和数据监控
"""

import serial
import struct
import time
import sys
import threading
from datetime import datetime
import os

# 在文件开头添加 OPUS 解码相关导入
try:
    import opuslib
    OPUS_AVAILABLE = True
except ImportError:
    print("警告: opuslib 未安装，OPUS 解码功能不可用")
    print("安装命令: pip install opuslib")
    OPUS_AVAILABLE = False

from smartbot_uart_test import SmartBotUART, SubCommand, OperationResult

class InteractiveSmartBotTest:
    """交互式测试工具"""

    def __init__(self, uart: SmartBotUART):
        self.uart = uart
        self.running = False
        self.rx_thread = None
        self.audio_recording = False
        self.opus_decoder = None
        self.audio_frame_count = 0  # 用于控制打印频率
        self.show_first_frame_debug = False  # 是否显示第一帧调试信息
        self.frame_index = 0  # 全局帧索引计数器

        # 音频文件相关
        self.current_wav_file = None
        self.current_wav_filename = None
        self.current_pcm_filename = None
        self.current_opus_filename = None
        self.current_pcm_data = []
        self.current_opus_data = []  # 保存原始 OPUS 数据用于调试
        # 保存开关：默认仅保存 WAV，PCM/OPUS 保留但不写文件
        self.save_wav = True
        self.save_pcm = False
        self.save_opus = False

        # 获取脚本所在目录
        script_dir = os.path.dirname(os.path.abspath(__file__))
        self.wav_dir = os.path.join(script_dir, "wav")

        # 创建 wav 目录
        if not os.path.exists(self.wav_dir):
            os.makedirs(self.wav_dir)
            print(f"✓ 创建音频保存目录: {self.wav_dir}")

        # 初始化 OPUS 解码器
        if OPUS_AVAILABLE:
            try:
                self.opus_decoder = opuslib.Decoder(fs=16000, channels=1)
            except Exception as e:
                print(f"OPUS 解码器初始化失败: {e}")
                self.opus_decoder = None

    def start_rx_monitor(self):
        """启动接收监控线程"""
        self.running = True
        self.rx_thread = threading.Thread(target=self._rx_monitor_loop, daemon=True)
        self.rx_thread.start()
        print("✓ 接收监控已启动")

    def stop_rx_monitor(self):
        """停止接收监控线程"""
        self.running = False
        if self.rx_thread:
            self.rx_thread.join(timeout=2)
        print("✓ 接收监控已停止")

    def _rx_monitor_loop(self):
        """接收监控循环"""
        while self.running:
            result = self.uart.recv_frame()
            if result:
                sub_cmd, data = result
                # 如果正在录制音频且是音频数据,跳过详细打印
                # if not (self.audio_recording and sub_cmd == 0x05):
                self._print_received_frame(sub_cmd, data)
                self.process_received_frame(sub_cmd, data)
            else:
                # 只有在没有数据时才短暂休眠，避免 CPU 占用过高
                time.sleep(0.001)  # 1ms，大大减少延迟

    def _print_received_frame(self, sub_cmd: int, data: bytes):
        """打印接收到的帧"""
        # 递增帧索引
        self.frame_index += 1
        # 获取当前时间戳（毫秒级别）
        timestamp = datetime.now().strftime("%Y-%m-%d %H:%M:%S.%f")[:-3]  # 保留到毫秒
        print(f"\n[接收 #{self.frame_index} {timestamp}] 子命令: 0x{sub_cmd:02X}, 数据长度: {len(data)}")
        if len(data) > 0:
            hex_str = ' '.join(f'{b:02X}' for b in data[:32])
            if len(data) > 32:
                hex_str += f" ... (共 {len(data)} 字节)"
            print(f"       数据: {hex_str}")

    def cmd_help(self, args):
        """显示帮助信息"""
        help_text = """
╔════════════════════════════════════════════════════════════════╗
║           SmartBot UART 交互式测试工具 - 命令列表              ║
╚════════════════════════════════════════════════════════════════╝

基础命令:
  help              显示此帮助信息
  exit              退出程序
  status            显示连接状态

测试命令:
  version           查询 MCU 版本
  mic_param         设置 MIC 参数
  spk_param         设置 SPK 参数
  offline_voice     设置离线语音配置 (0x07)
  set_awake <value>  设置唤醒配置 (0xF8)

  awake <id>        发送唤醒事件 (默认 ID=100)
  timeout <id>      发送超时事件 (默认 ID=200)
  mic_data <size>   发送 MIC 数据 (默认 256 字节)

监控命令:
  monitor_on        启动接收监控
  monitor_off       停止接收监控
  buf_info          显示缓冲区信息

调试命令:
  debug_on          开启调试打印 (显示原始数据)
  debug_off         关闭调试打印
  show_frame        显示第一帧数据格式（调试用）

音频录制命令:
  audio_start       开启 3A 音频流录制
  audio_stop        停止录制并保存 WAV 文件

原始数据命令:
  send_raw <hex>    发送原始十六进制数据（不含空格）
                    例如: send_raw 55aa00920064...

示例:
  set_awake 0
  audio_start       开始录制音频
  audio_stop        停止录制并保存
  send_raw 55aa0092006411000000000000020000006500000349000001a4000000010ce5b08fe5a5bde5b08fe5a5bd10000e0026000b0025000e0026000b002500000066000003380000019c000000010ce5b08fe5a5bde5908ce5ada610000e0026000b002500060033000e0023e6
        """
        print(help_text)

    def cmd_status(self, args):
        """显示连接状态"""
        if self.uart.is_connected:
            print(f"✓ 已连接: {self.uart.port} @ {self.uart.baudrate} bps")
        else:
            print("✗ 未连接")

    def cmd_version(self, args):
        """查询版本"""
        print("发送版本查询...")
        self.uart.send_frame(SubCommand.GET_MCU_VERSION)

    def cmd_mic_param(self, args):
        """设置 MIC 参数"""
        print("发送 MIC 参数设置...")
        mic_param = struct.pack('>I', 16000)  # 采样率
        mic_param += struct.pack('B', 16)     # 位宽
        mic_param += struct.pack('B', 1)      # 通道数
        mic_param += struct.pack('B', 20)      # 增益
        mic_param += struct.pack('B', 2)      # 格式
        mic_param += struct.pack('>I', 1024)  # 最大接收长度
        self.uart.send_frame(SubCommand.SET_MIC_PARAM, mic_param)

    def cmd_spk_param(self, args):
        """设置 SPK 参数"""
        print("发送 SPK 参数设置...")
        spk_param = struct.pack('>I', 16000)  # 采样率
        spk_param += struct.pack('B', 16)     # 位宽
        spk_param += struct.pack('B', 100)    # 音量
        spk_param += struct.pack('B', 0)      # 格式
        spk_param += struct.pack('>I', 1024)  # 最大发送长度
        spk_param += struct.pack('B', 1)      # 版本
        spk_param += struct.pack('B', 0xFF)   # 静音脚
        spk_param += struct.pack('B', 0)      # 静音电平
        self.uart.send_frame(SubCommand.SET_SPK_PARAM, spk_param)

    def cmd_awake(self, args):
        """发送唤醒事件"""
        event_id = int(args[0]) if args else 100
        print(f"发送唤醒事件 (ID: {event_id})...")
        event_data = struct.pack('>I', event_id)
        self.uart.send_frame(SubCommand.SEND_AWAKE_EVENT, event_data)

    def cmd_timeout(self, args):
        """发送超时事件"""
        event_id = int(args[0]) if args else 200
        print(f"发送超时事件 (ID: {event_id})...")
        event_data = struct.pack('>I', event_id)
        self.uart.send_frame(SubCommand.SEND_TIMEOUT_EVENT, event_data)

    def cmd_offline_voice_config(self, args):
        print("发送离线语音配置设置...")
        # 配置项: TRANSPORT_CHANNEL_TYPE_SET (0x00)
        # 配置值: UART_CHANNEL (0x00)
        config_data = struct.pack('BB', 0x00, 0x00) # 使用串口
        self.uart.send_frame(SubCommand.SET_OFFLINE_VOICE, config_data)

        config_data = struct.pack('BB', 0x01, 0x01) # 打开mic
        self.uart.send_frame(SubCommand.SET_OFFLINE_VOICE, config_data)

        # config_data = struct.pack('BB', 0x02, 0x00) # 打开spk
        # self.uart.send_frame(SubCommand.SET_OFFLINE_VOICE, config_data)

        config_data = struct.pack('BB', 0x03, 0x01) # 打开唤醒
        self.uart.send_frame(SubCommand.SET_OFFLINE_VOICE, config_data)

        config_data = struct.pack('BB', 0x04, 0x00) # 关闭VAD
        self.uart.send_frame(SubCommand.SET_OFFLINE_VOICE, config_data)

        config_data = struct.pack('BBB', 0x09, 45, 65) # 设置vad阈值
        self.uart.send_frame(SubCommand.SET_OFFLINE_VOICE, config_data)

        config_data = struct.pack('BB', 0x0b, 6) # 设置asr增益
        self.uart.send_frame(SubCommand.SET_OFFLINE_VOICE, config_data)

    def cmd_set_awake_config(self, args):
        """设置离线语音唤醒配置 (0xF8)"""
        if not args:
            print("用法: set_awake <0|1|2>")
            return

        config_data = struct.pack('B', int(args[0]))
        self.uart.send_frame(SubCommand.SET_MAJOR_KWS_CMD, config_data)


    def cmd_mic_data(self, args):
        """发送 MIC 数据"""
        size = int(args[0]) if args else 256
        print(f"发送 MIC 数据 ({size} 字节)...")
        test_data = bytes(range(256)) * (size // 256 + 1)
        test_data = test_data[:size]
        self.uart.send_frame(SubCommand.SEND_MIC_DATA, test_data)

    def cmd_monitor_on(self, args):
        """启动监控"""
        if not self.running:
            self.start_rx_monitor()
        else:
            print("✓ 监控已在运行")

    def cmd_monitor_off(self, args):
        """停止监控"""
        if self.running:
            self.stop_rx_monitor()
        else:
            print("✓ 监控未运行")

    def cmd_buf_info(self, args):
        """显示缓冲区信息"""
        print("缓冲区信息:")
        print("  (此功能需要 MCU 端支持)")

    def cmd_debug_on(self, args):
        """开启调试打印"""
        self.uart.enable_raw_print = True
        print("✓ 调试打印已开启")

    def cmd_debug_off(self, args):
        """关闭调试打印"""
        self.uart.enable_raw_print = False
        print("✓ 调试打印已关闭")

    def cmd_show_frame(self, args):
        """显示第一帧数据格式（用于调试）"""
        self.show_first_frame_debug = True
        print("✓ 下次录制时将显示第一帧数据格式")

    def cmd_audio_start(self, args):
        """开启 3A 音频流"""
        if self.audio_recording:
            print("音频流已经在录制中...")
            return

        print("发送开启 3A 音频流命令...")

        # 发送开启命令 (SET_OFFLINE_VOICE_3A_AUDIO_CMD = 0x13)
        # 参数: 0x00 表示开启
        audio_cmd = struct.pack('B', 0x00)
        self.uart.send_frame(0x13, audio_cmd)

        # 设置录制状态
        self.audio_recording = True
        print("✓ 已发送开启命令，等待 MCU 发送 OPUS 数据...")
        print("   MCU 会自动发送: 0x00(开始) -> 0x01(数据帧) -> 0x02(结束)")
        print("   使用命令 '2' 可以手动停止")

    def cmd_audio_stop(self, args):
        """停止 3A 音频流"""
        if not self.audio_recording:
            print("当前没有在录制音频...")
            return

        print("发送停止 3A 音频流命令...")

        # 发送停止命令
        # 参数: 0x02 表示停止
        audio_cmd = struct.pack('B', 0x02)
        self.uart.send_frame(0x13, audio_cmd)

        # 停止录制状态
        self.audio_recording = False

        print("✓ 已发送停止命令")

    def cmd_vad_end(self, args):
        """发送 VAD 结束事件"""
        print("发送 VAD 结束事件...")
        config_data = struct.pack('BB', 0x04, 0x00)  # 打开VAD
        self.uart.send_frame(SubCommand.SET_OFFLINE_VOICE, config_data)

    def cmd_send_raw(self, args):
        """发送原始十六进制数据"""
        if not args:
            print("✗ 错误: 请提供十六进制数据")
            print("  用法: send_raw <hex_data>")
            print("  例如: send_raw 55aa0092006411000000...")
            return

        hex_str = ''.join(args)  # 合并所有参数（支持带空格或不带空格）
        hex_str = hex_str.replace(' ', '').replace('\n', '').replace('\r', '')  # 移除所有空白字符

        # 验证是否为有效的十六进制字符串
        if not all(c in '0123456789abcdefABCDEF' for c in hex_str):
            print("✗ 错误: 包含非十六进制字符")
            return

        # 检查长度是否为偶数
        if len(hex_str) % 2 != 0:
            print("✗ 错误: 十六进制字符串长度必须为偶数")
            return

        try:
            # 转换为字节数组
            raw_data = bytes.fromhex(hex_str)

            print(f"发送原始数据 ({len(raw_data)} 字节)...")
            print(f"  十六进制: {raw_data.hex()}")

            # 直接通过串口发送原始数据
            if self.uart.serial and self.uart.serial.is_open:
                self.uart.serial.write(raw_data)
                print(f"✓ 已发送 {len(raw_data)} 字节")
            else:
                print("✗ 错误: 串口未打开")

        except Exception as e:
            print(f"✗ 发送失败: {e}")

    def cmd_restore(self, args):
        """恢复默认设置"""
        restore_cmd = struct.pack('B', 0x00)
        restore_cmd += struct.pack('B', 0x00)
        restore_cmd += struct.pack('B', 0x00)
        restore_cmd += struct.pack('B', 0x00)
        restore_cmd += struct.pack('B', 0x00)
        restore_cmd += struct.pack('B', 0x00)
        restore_cmd += struct.pack('B', 0x00)
        self.uart.send_frame(SubCommand.SET_USER_KWS, restore_cmd)\

    def cmd_factory_test(self, args):
        """启动工厂测试"""
        print("发送工厂测试命令...")
        test_cmd = struct.pack('B', 0x64)  # 测试帧数 (100帧)
        self.uart.send_frame(SubCommand.FACTORY_TEST_AUDIO_PEAK_FREQ_CMD, test_cmd)


    def _write_wav_file(self, filename, pcm_data, sample_rate, channels, bits_per_sample):
        """写入 WAV 文件"""
        import wave
        import struct

        with wave.open(filename, 'wb') as wav_file:
            wav_file.setnchannels(channels)
            wav_file.setsampwidth(bits_per_sample // 8)
            wav_file.setframerate(sample_rate)

            # 将 PCM 数据转换为字节
            for sample in pcm_data:
                wav_file.writeframes(struct.pack('<h', int(sample)))

    def _write_pcm_file(self, filename, pcm_data):
        """写入 PCM 文件 (16-bit signed little-endian)"""
        import struct

        with open(filename, 'wb') as pcm_file:
            # 将 PCM 数据转换为字节 (16-bit signed little-endian)
            for sample in pcm_data:
                pcm_file.write(struct.pack('<h', int(sample)))

    def _write_opus_file(self, filename, opus_frames):
        """写入原始 OPUS 帧数据（用于调试）"""
        with open(filename, 'wb') as opus_file:
            for frame in opus_frames:
                # 写入每一帧的原始 OPUS 数据
                opus_file.write(bytes(frame))

    def process_received_frame(self, sub_cmd, data):
        """处理接收到的帧数据"""

        if sub_cmd == 0xEF:
            print("factory test data received")
            # print(f"data: {data.hex()}")
            mic_num = data[0]
            ref_num = data[1]
            # print(f"mic num: {mic_num}")
            # print(f"ref num: {ref_num}")
            for i in range(mic_num):
                level = int.from_bytes(data[2 + i * 8: 2 + i * 8 + 4], 'big', signed=True)
                freq = int.from_bytes(data[2 + i * 8 + 4: 2 + i * 8 + 8], 'big', signed=True)
                print(f"mic{i} - level: {level} dB, freq: {freq} Hz")

            for i in range(ref_num):
                level = int.from_bytes(data[2 + (mic_num + i) * 8: 2 + (mic_num + i) * 8 + 4], 'big', signed=True)
                freq = int.from_bytes(data[2 + (mic_num + i) * 8 + 4: 2 + (mic_num + i) * 8 + 8], 'big', signed=True)
                print(f"ref{i} - level: {level} dB, freq: {freq} Hz")


        if sub_cmd == 0x01:
            print("[调试] 收到版本查询响应")
            # print(f"  数据: {data.hex()}")
            print(f"  版本: {data[3:].decode('utf-8', errors='ignore')}")

        # 处理唤醒事件
        if sub_cmd == 0x08:
            print("[唤醒] 收到唤醒事件")
            print(f"  事件 ID: {int.from_bytes(data[1:5], 'big')}")
            # print(f"  数据: {data.hex()}")
            # 发送VAD配置: [VAD_PARAM_SET] [VAD值]
            # send_frame会自动添加子命令0x07(SET_OFFLINE_VOICE)
            config_data = struct.pack('BB', 0x04, 0x7d)  # 打开VAD
            self.uart.send_frame(SubCommand.SET_OFFLINE_VOICE, config_data)

        if sub_cmd == 0x14:
            print("[唤醒] 收到DOA事件")
            print(f"  方向: {int.from_bytes(data[1:5], 'big')}")

        # 如果正在录制音频且收到音频数据
        if sub_cmd == 0x05:  # SEND_MIC_DATA_CMD
            if len(data) < 1:
                return

            cmd_type = data[0]

            if cmd_type == 0x00:
                # OPUS 传输开始
                print("\n[OPUS] 传输开始，准备接收数据...")
                self.audio_frame_count = 0
                self.current_pcm_data = []
                self.current_opus_data = []

                # 重新创建 OPUS 解码器，确保状态干净
                if OPUS_AVAILABLE:
                    try:
                        self.opus_decoder = opuslib.Decoder(fs=16000, channels=1)
                        print("[调试] OPUS 解码器已重新初始化")
                    except Exception as e:
                        print(f"[错误] OPUS 解码器初始化失败: {e}")
                        self.opus_decoder = None

                # 生成时间戳文件名
                timestamp = datetime.now().strftime("%Y%m%d_%H%M%S")
                self.current_wav_filename = os.path.join(self.wav_dir, f"audio_{timestamp}.wav")
                self.current_pcm_filename = os.path.join(self.wav_dir, f"audio_{timestamp}.pcm")
                self.current_opus_filename = os.path.join(self.wav_dir, f"audio_{timestamp}.opus")

            elif cmd_type == 0x01:
                # OPUS 数据帧
                if len(data) < 2:
                    print(f"[警告] OPUS 数据帧长度不足: {len(data)} 字节")
                    return

                opus_data = data[1:]  # 跳过第1个字节标识

                # 保存原始 OPUS 数据用于调试
                self.current_opus_data.append(opus_data)

                # 第一帧打印详细调试信息
                if self.audio_frame_count == 0:
                    print(f"\n[调试] 第一帧详细信息:")
                    print(f"  原始数据长度: {len(data)} 字节")
                    print(f"  第一字节 (cmd_type): 0x{data[0]:02X}")
                    print(f"  OPUS 数据长度: {len(opus_data)} 字节")
                    hex_str = ' '.join(f'{b:02X}' for b in opus_data[:20])
                    print(f"  OPUS 前20字节: {hex_str}")

                # 实时解码 OPUS 数据
                if OPUS_AVAILABLE and self.opus_decoder:
                    try:
                        # 尝试不同的 frame_size
                        decoded = None
                        best_frame_size = None
                        last_error = None

                        for frame_size in [320, 160, 480, 640, 960, 1920]:
                            try:
                                decoded = self.opus_decoder.decode(opus_data, frame_size=frame_size, decode_fec=False)
                                best_frame_size = frame_size
                                break
                            except Exception as e:
                                last_error = e
                                continue

                        if decoded:
                            # 第一帧显示详细调试信息
                            if self.audio_frame_count == 0:
                                print(f"  ✓ 使用 frame_size={best_frame_size} 解码成功")
                                print(f"  ✓ decoded 类型: {type(decoded)}")
                                print(f"  ✓ decoded 长度: {len(decoded)} 字节")

                                # 将 bytes 转换为 16-bit PCM 采样点
                                pcm_samples = []
                                for i in range(0, len(decoded), 2):
                                    if i + 1 < len(decoded):
                                        sample = struct.unpack('<h', decoded[i:i+2])[0]
                                        pcm_samples.append(sample)

                                print(f"  ✓ PCM 采样点数: {len(pcm_samples)}")
                                samples_preview = pcm_samples[:10] if len(pcm_samples) >= 10 else pcm_samples
                                print(f"  ✓ 前10个采样值: {samples_preview}")

                            # opuslib.Decoder.decode() 返回的是 bytes，需要转换为 PCM 采样点
                            for i in range(0, len(decoded), 2):
                                if i + 1 < len(decoded):
                                    sample = struct.unpack('<h', decoded[i:i+2])[0]
                                    self.current_pcm_data.append(sample)

                            self.audio_frame_count += 1

                            if self.audio_frame_count % 50 == 0:
                                print(f"[OPUS] 已接收并解码 {self.audio_frame_count} 帧")
                        else:
                            if self.audio_frame_count < 3:
                                print(f"[错误] 帧 {self.audio_frame_count} 解码失败")
                                print(f"  OPUS 数据长度: {len(opus_data)} 字节")
                                print(f"  最后一个错误: {last_error}")

                    except Exception as e:
                        if self.audio_frame_count < 3:
                            print(f"[错误] 解码异常: {e}")
                            import traceback
                            traceback.print_exc()
                else:
                    if self.audio_frame_count == 0:
                        print("[错误] OPUS 解码器不可用")

            elif cmd_type == 0x02:
                # OPUS 传输结束，保存文件
                print(f"\n[OPUS] 传输结束，共接收 {self.audio_frame_count} 帧")
                print(f"[调试] PCM 数据总采样点: {len(self.current_pcm_data)}")
                print(f"[调试] OPUS 帧数: {len(self.current_opus_data)}")

                if self.current_pcm_data and self.current_wav_filename:
                    try:
                        duration = len(self.current_pcm_data) / 16000

                        if self.save_opus:
                            # 保存原始 OPUS 数据（用于调试）
                            self._write_opus_file(self.current_opus_filename, self.current_opus_data)
                            print(f"✓ OPUS 文件已保存: {self.current_opus_filename}")

                        if self.save_wav:
                            # 保存为 WAV 文件
                            self._write_wav_file(self.current_wav_filename, self.current_pcm_data, 16000, 1, 16)
                            print(f"✓ WAV 文件已保存: {self.current_wav_filename}")

                        if self.save_pcm:
                            # 保存为 PCM 文件
                            self._write_pcm_file(self.current_pcm_filename, self.current_pcm_data)
                            print(f"✓ PCM 文件已保存: {self.current_pcm_filename}")

                        print(f"  - 帧数: {self.audio_frame_count}")
                        print(f"  - 时长: {duration:.2f} 秒 ({len(self.current_pcm_data)} 采样点)")
                    except Exception as e:
                        print(f"✗ 保存文件失败: {e}")
                        import traceback
                        traceback.print_exc()
                else:
                    print("✗ 没有数据可保存")

                # 清理
                self.current_pcm_data = []
                self.current_opus_data = []
                self.current_wav_filename = None
                self.current_pcm_filename = None
                self.current_opus_filename = None

    def get_commands(self):
        """获取所有可用命令"""
        commands = {
            'help': self.cmd_help,
            'exit': lambda args: sys.exit(0),
            'status': self.cmd_status,
            'version': self.cmd_version,
            'mic_param': self.cmd_mic_param,
            'spk_param': self.cmd_spk_param,
            'offline_voice': self.cmd_offline_voice_config,
            'set_awake': self.cmd_set_awake_config,  # 新增：设置唤醒配置 (0xF8)
            'awake': self.cmd_awake,
            'timeout': self.cmd_timeout,
            'mic_data': self.cmd_mic_data,
            'monitor_on': self.cmd_monitor_on,
            'monitor_off': self.cmd_monitor_off,
            'buf_info': self.cmd_buf_info,
            'debug_on': self.cmd_debug_on,
            'debug_off': self.cmd_debug_off,
            'show_frame': self.cmd_show_frame,
            'send_raw': self.cmd_send_raw,
            '1': self.cmd_audio_start,
            '2': self.cmd_audio_stop,
            '3': self.cmd_vad_end,
            'a': self.cmd_restore,
            't': self.cmd_factory_test,
        }
        return commands

    def run_interactive(self):
        """运行交互式命令循环"""
        print("\n" + "="*60)
        print("SmartBot UART 交互式测试工具")
        print("="*60)
        print("输入 'help' 查看命令列表\n")

        commands = self.get_commands()

        try:
            while True:
                try:
                    user_input = input("\n> ").strip()
                    if not user_input:
                        continue

                    parts = user_input.split()
                    cmd = parts[0].lower()
                    args = parts[1:] if len(parts) > 1 else []

                    if cmd in commands:
                        commands[cmd](args)
                    else:
                        print(f"✗ 未知命令: {cmd}")
                        print("  输入 'help' 查看可用命令")

                except KeyboardInterrupt:
                    print("\n\n中断...")
                    break
                except Exception as e:
                    print(f"✗ 错误: {e}")

        finally:
            self.stop_rx_monitor()

def main():
    """主程序"""
    if len(sys.argv) < 2:
        print("用法: python smartbot_interactive_test.py <串口号> [波特率]")
        print("例如: python smartbot_interactive_test.py COM3 115200")
        sys.exit(1)

    port = sys.argv[1]
    baudrate = int(sys.argv[2]) if len(sys.argv) > 2 else 115200

    uart = SmartBotUART(port, baudrate)
    if not uart.connect():
        sys.exit(1)

    try:
        tester = InteractiveSmartBotTest(uart)
        tester.start_rx_monitor()
        tester.cmd_mic_param(0)
        tester.cmd_offline_voice_config(0)
        tester.run_interactive()
    finally:
        uart.disconnect()

if __name__ == '__main__':
    main()
