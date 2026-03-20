#!/usr/bin/env python3
# -*- coding: utf-8 -*-

"""
package_firmware.py
VSP固件打包工具
功能：将MCU和DSP固件合并成单个bin文件，并打包成zip
"""

import os
import sys
import struct
import zipfile
import re
from datetime import datetime
from pathlib import Path

def print_image_table(total_size, items):
    """
    total_size: int
    items: list of (addr:int, filename:str)
    """
    addr_width = 10  # "0x" + 8 hex
    file_width = max(len(f) for _, f in items)

    print(f"Total Size: 0x{total_size:08X}")

    line = f"+{'-' * addr_width}+{'-' * (file_width + 2)}+"
    print(line)
    print(f"|{'Address':^{addr_width}}| {'File':<{file_width}} |")
    print(line)

    for addr, name in items:
        print(f"|0x{addr:08X}| {name:<{file_width}} |")

    print(line)

def get_file_size(file_path):
    """获取文件大小（字节）"""
    return os.path.getsize(file_path)


def check_size(file_path, start_addr, end_addr):
    """
    检查文件大小是否超出分配的存储空间

    Args:
        file_path: 文件路径
        start_addr: 起始地址
        end_addr: 结束地址

    Raises:
        ValueError: 如果文件大小超出分配空间
    """
    file_size = get_file_size(file_path)
    available_space = end_addr - start_addr

    if file_size > available_space:
        raise ValueError(f"{file_path} image too large!!! "
                        f"Size: {file_size} bytes, Available: {available_space} bytes")


def hex_to_dec(hex_str):
    """将十六进制字符串转换为十进制整数"""
    return int(hex_str, 16)


def create_blank_bin(output_file, total_size):
    """
    创建指定大小的空白bin文件（填充0）

    Args:
        output_file: 输出文件路径
        total_size: 文件总大小（字节）
    """
    with open(output_file, 'wb') as f:
        # 写入全0数据
        f.write(b'\x00' * total_size)


def write_firmware_to_bin(output_file, firmware_file, offset):
    """
    将固件文件写入bin文件的指定偏移位置

    Args:
        output_file: 输出bin文件路径
        firmware_file: 固件文件路径
        offset: 写入偏移地址
    """
    with open(firmware_file, 'rb') as src:
        firmware_data = src.read()

    # 使用 r+b 模式打开文件（如果文件不存在会报错，需要先创建）
    # 如果文件不存在，先创建一个空文件
    if not os.path.exists(output_file):
        open(output_file, 'wb').close()

    with open(output_file, 'r+b') as dst:
        # 获取当前文件大小
        dst.seek(0, 2)  # 移动到文件末尾
        current_size = dst.tell()

        # 如果需要写入的位置超过当前文件大小，需要填充0
        if offset > current_size:
            dst.write(b'\x00' * (offset - current_size))

        # 移动到指定偏移位置并写入数据
        dst.seek(offset)
        dst.write(firmware_data)


def parse_config_value(config_file, config_name):
    """
    从配置文件中解析配置项的值

    Args:
        config_file: 配置文件路径
        config_name: 配置项名称（如 CONFIG_SMARTBOT_APP_USER_KWS_DSP_FW_FLASH_ADDR）

    Returns:
        配置项的值（整数），如果未找到则返回 None
    """
    if not os.path.exists(config_file):
        return None

    try:
        with open(config_file, 'r', encoding='utf-8') as f:
            content = f.read()
            # 匹配 #define CONFIG_NAME 0x123456 或 #define CONFIG_NAME 123456
            pattern = rf'#define\s+{config_name}\s+(0x[0-9a-fA-F]+|\d+)'
            match = re.search(pattern, content)
            if match:
                value_str = match.group(1)
                # 自动识别十六进制或十进制
                if value_str.startswith('0x') or value_str.startswith('0X'):
                    return int(value_str, 16)
                else:
                    return int(value_str, 10)
    except Exception as e:
        print(f"Warning: Failed to parse {config_name} from {config_file}: {e}")

    return None


def parse_config_string(config_file, config_name):
    """
    从配置文件中解析字符串类型的配置项

    Args:
        config_file: 配置文件路径
        config_name: 配置项名称（如 CONFIG_SMARTBOT_APP_PROJECT_NAME）

    Returns:
        配置项的字符串值，如果未找到则返回 None
    """
    if not os.path.exists(config_file):
        return None

    try:
        with open(config_file, 'r', encoding='utf-8') as f:
            content = f.read()
            # 匹配 #define CONFIG_NAME "value"
            pattern = rf'#define\s+{config_name}\s+"([^"]+)"'
            match = re.search(pattern, content)
            if match:
                return match.group(1)
    except Exception as e:
        print(f"Warning: Failed to parse {config_name} from {config_file}: {e}")

    return None


def check_config_defined(config_file, config_name):
    """
    检查配置文件中是否定义了某个宏

    Args:
        config_file: 配置文件路径
        config_name: 配置项名称（如 CONFIG_SMARTBOT_APP_FUNC_ENABLE_USER_KWS）

    Returns:
        True 如果宏已定义，否则返回 False
    """
    if not os.path.exists(config_file):
        return False

    try:
        with open(config_file, 'r', encoding='utf-8') as f:
            content = f.read()
            # 匹配 #define CONFIG_NAME (可能后面没有值)
            pattern = rf'#define\s+{config_name}(\s|$)'
            return re.search(pattern, content) is not None
    except Exception as e:
        print(f"Warning: Failed to check {config_name} from {config_file}: {e}")

    return False


def create_zip_package(zip_name, files_to_pack):
    """
    创建zip压缩包

    Args:
        zip_name: zip文件名
        files_to_pack: 要打包的文件列表
    """
    import time
    import stat
    with zipfile.ZipFile(zip_name, 'w', zipfile.ZIP_DEFLATED) as zipf:
        for file_path in files_to_pack:
            if os.path.exists(file_path):
                # 只保存文件名，不保存路径
                zipf.write(file_path, os.path.basename(file_path))
            else:
                print(f"Warning: {file_path} not found, skipping...")

        print("zipinfo:")
        for info in zipf.infolist():
            # 文件类型 & 权限
            mode = info.external_attr >> 16
            perm = stat.filemode(mode) if mode else '-rw-r--r--'

            # ZIP 版本
            version = f"{info.create_version / 10:.1f}"

            # 平台
            os_type = "unx" if info.create_system == 3 else "fat"

            # 大小
            size = info.file_size

            # 压缩方式
            method = "defN" if info.compress_type == zipfile.ZIP_DEFLATED else "stor"

            # 时间
            date_time = time.strftime(
                "%d-%b-%y %H:%M",
                info.date_time + (0, 0, -1)
            )

            print(f"{perm}  {version} {os_type:3} "
                  f"{size:8} b- {method} {date_time} {info.filename}")


def main():
    """主函数"""
    # 检查命令行参数
    if len(sys.argv) > 2:
        print(f"Usage: {sys.argv[0]} [f_dir]")
        sys.exit(1)

    # 获取参数
    firmware_dir = sys.argv[1] if len(sys.argv) == 2 else "output"

    # 从配置文件读取项目名称
    config_file = "include/autoconf.h"
    output_name = parse_config_string(config_file, "CONFIG_SMARTBOT_APP_PROJECT_NAME")
    soft_version = parse_config_string(config_file, "CONFIG_SMARTBOT_APP_SOFT_VERSION")

    print(f"output_name: {output_name}")
    print(f"soft_version: {soft_version}")

    if output_name is None:
        print(f"Warning: Could not find CONFIG_SMARTBOT_APP_PROJECT_NAME in {config_file}")
        print(f"Using default project name: default")
        output_name = "smartbot"

    # 设置输出文件名和地址
    out_bin = "vsp.bin"

    # 固件文件路径
    f_mcu = os.path.join(firmware_dir, "mcu_nor.bin")
    f_dsp = os.path.join(firmware_dir, "dsp.fw")
    f_user_kws_dsp = os.path.join(firmware_dir, "user_kws_dsp.fw")

    # 地址配置（十六进制）
    F_MCU_ADDR = 0x000000
    F_DSP_ADDR = 0x020000
    TOTAL_IMAGE_SIZE = 0x200000

    # 检查是否启用 user_kws 功能
    enable_user_kws = check_config_defined(config_file, "CONFIG_SMARTBOT_APP_FUNC_ENABLE_USER_KWS")

    # 从头文件中读取 user_kws_dsp.fw 的地址
    config_file = "include/autoconf.h"

    F_USER_KWS_DSP_ADDR = 0x120000

    # 打印配置信息
    items = [
        (F_MCU_ADDR, f_mcu),
        (F_DSP_ADDR, f_dsp),
    ]
    if enable_user_kws:
        F_USER_KWS_DSP_ADDR = parse_config_value(config_file, "CONFIG_SMARTBOT_APP_USER_KWS_DSP_FW_FLASH_ADDR")

        if F_USER_KWS_DSP_ADDR is None:
            print(f"Warning: Could not find CONFIG_SMARTBOT_APP_USER_KWS_DSP_FW_FLASH_ADDR in {config_file}")
            print(f"Using default address: 0x120000")
        items.append((F_USER_KWS_DSP_ADDR, f_user_kws_dsp))
    print_image_table(TOTAL_IMAGE_SIZE, items)

    # 检查固件文件是否存在
    if not os.path.exists(f_mcu):
        print(f"Error: {f_mcu} not found!")
        sys.exit(1)

    if not os.path.exists(f_dsp):
        print(f"Error: {f_dsp} not found!")
        sys.exit(1)

    try:
        # 检测文件存储空间
        if enable_user_kws:
            check_size(f_mcu, F_MCU_ADDR, F_DSP_ADDR)
            check_size(f_dsp, F_DSP_ADDR, F_USER_KWS_DSP_ADDR)
            check_size(f_user_kws_dsp, F_USER_KWS_DSP_ADDR, TOTAL_IMAGE_SIZE)
        else:
            check_size(f_mcu, F_MCU_ADDR, F_DSP_ADDR)
            check_size(f_dsp, F_DSP_ADDR, TOTAL_IMAGE_SIZE)
        print("Checked image size")

        # 删除旧的输出文件（如果存在）
        if os.path.exists(out_bin):
            os.remove(out_bin)

        # 把对应固件写入bin
        write_firmware_to_bin(out_bin, f_mcu, F_MCU_ADDR)
        write_firmware_to_bin(out_bin, f_dsp, F_DSP_ADDR)

        # 根据宏定义决定是否写入 user_kws_dsp.fw
        if enable_user_kws:
            if os.path.exists(f_user_kws_dsp):
                write_firmware_to_bin(out_bin, f_user_kws_dsp, F_USER_KWS_DSP_ADDR)
                print(f"Writed to {out_bin} (including user_kws_dsp.fw)")
            else:
                print(f"Warning: CONFIG_SMARTBOT_APP_FUNC_ENABLE_USER_KWS is defined but {f_user_kws_dsp} not found!")
                print(f"Writed to {out_bin}")
        else:
            print(f"Writed to {out_bin}")

        # 获取当前时间，并格式化为 YYYYMMDDHHMM 的形式
        timestamp = datetime.now().strftime("%Y%m%d%H%M")
        print(f"Date: {timestamp}")

        # 打包
        output_zip = f"{timestamp}_vsp_{output_name}_v{soft_version}.zip"
        files_to_pack = [f_mcu, f_dsp, out_bin, ".config"]

        # 如果启用了 user_kws 且文件存在，也加入打包列表
        if enable_user_kws and os.path.exists(f_user_kws_dsp):
            files_to_pack.append(f_user_kws_dsp)

        create_zip_package(output_zip, files_to_pack)

        print(f"Finished generating {output_zip}")

    except Exception as e:
        print(f"Error: {e}")
        sys.exit(1)


if __name__ == "__main__":
    main()

