#!/usr/bin/env python
# -*- coding: utf-8 -*-

import traceback
import sys
import os

class TtsPlay:
    out_tts_data_bin    = "tts_data.bin"    # tts_data_bin输出位置
    out_tts_info_bin    = "tts_info.bin"    # tts_info_bin输出位置
    out_bin             = "tts.bin"        # 最后的bin输出位置
    out_tts_dir         = "output_tts"     # 音频输出目录
    tts_info            = {}               # 保存 音频信息, 包含音频的唯一id、其在out_tts_data_bin中的偏移和长度
    tts_id_dict         = {}               # 保存 音频的唯一id 与 播报文本 对应关系
    tts_kv_dict         = {}               # 保存 kws_kv值 和 播报音频文本 对应关系
    kv_id_dict          = {}               # 保存 音频的唯一id 与 kws_kv值 的对应关系，一个id可能对应多个kv值

    def generate_out_bin(self, out_bin_path:str):
        print ("generate_out_bin: ", out_bin_path)
        with open(out_bin_path, "wb") as fd:
            with open(self.out_tts_info_bin, "+rb") as r_tts_info_fd:
                fd.write(r_tts_info_fd.read()) # 读取全部写入

            with open(self.out_tts_data_bin, "+rb") as r_tts_fd:
                fd.write(r_tts_fd.read()) # 读取全部写入

    def generate_tts_info_bin(self, tts_bin:str):
        tts_bin_info = []

        for kv_key, kv_value in self.tts_kv_dict.items():
            for i in kv_value: # tts_kv_dict tts和kv的对应字典，一个kv值可能含有多个tts播报
                for id_key, id_value in self.tts_id_dict.items():
                    if i == id_value: # 从 每个tts与id对应的字典中读取 tts对应的id,再用找到的id在tts_info中找到在bin中的偏移大小，和tts长度
                        tts_bin_info.append([kv_key, len(kv_value), self.tts_info[id_key][0], self.tts_info[id_key][1]])

        tts_info_len = 4 + 16 * len(tts_bin_info)
        with open(tts_bin, "wb") as fd:
            print("[generate_tts_info_bin] num:", len(tts_bin_info))
            fd.write(len(tts_bin_info).to_bytes(4, 'little'))
            for tts_id, tts_num, offset_total, length in tts_bin_info:
                print("[generate_tts_info_bin]", tts_id, tts_num, offset_total, length)
                fd.write(tts_id.to_bytes(4, 'little'))
                fd.write(tts_num.to_bytes(4, 'little'))
                offset_total = offset_total + tts_info_len
                fd.write(offset_total.to_bytes(4, 'little'))
                fd.write(length.to_bytes(4, 'little'))

    def generate_tts_bin(self, tts_bin_name: str, tts_file_list: list):
        offset_total = 0
        # 写入时按照4字节对齐
        with open(tts_bin_name, "wb") as binary_file:
            for tts_dir in tts_file_list:
                with open(tts_dir, "rb") as audio_file:
                    audio_data = audio_file.read()
                    padding_length = (4 - (offset_total % 4)) % 4
                    binary_file.write(b"\x00" * padding_length)
                    binary_file.write(audio_data)
                    reversed_dict = {v: k for k, v in self.tts_id_dict.items()}
                    tts_id = reversed_dict[tts_dir]
                    # tts_name = tts_dir.split("/")[-1]
                    # tts_name = tts_name.split(".")[0]
                    # tts_id = tts_name.split("_")[0]
                    print("id:", tts_id, "tts_name:", tts_dir);
                    self.tts_info[int(tts_id)] = [offset_total + padding_length, len(audio_data)]
                    offset_total += padding_length + len(audio_data)

        print("[generate_tts_bin]", self.tts_info)

    def get_tts_id_dict(self, tts_text):
        unique_values = list(set([item[1] for item in tts_text]))
        unique_values.sort()
        self.tts_id_dict = {index: value for index, value in enumerate(unique_values)}
        print("[tts_id_dict]", self.tts_id_dict)

    def get_tts_kv_dict(self, tts_text):
        print("[tts_text]", tts_text)
        for item in tts_text:
            key = item[0]
            value = item[1]
            if key in self.tts_kv_dict:
                self.tts_kv_dict[key].append(value)
            else:
                self.tts_kv_dict[key] = [value]
        print("[tts_kv_dict]", self.tts_kv_dict)

    def get_kv_id_dict(self):
        for tts_kv_key, tts_kv_value in self.tts_kv_dict.items():
            for tts in tts_kv_value:
                for tts_id_key, tts_id_value in self.tts_id_dict.items():
                    if tts == tts_id_value:
                        if tts_kv_key in self.kv_id_dict:
                            self.kv_id_dict[tts_kv_key].append(tts_id_key)
                        else:
                            self.kv_id_dict[tts_kv_key] = [tts_id_key]
        print("[kv_id_dict]", self.kv_id_dict)

    def run_tts_bin_gen(self, tts_text, out_name):
        if (tts_text is None) or (len(tts_text) == 0):
            print("The tts broadcast text is not set, or the broadcast text data type is incorrect!")
            return

        self.out_bin = out_name
        self.get_tts_id_dict(tts_text)
        self.get_tts_kv_dict(tts_text)

        tts_out_list = [item[1] for item in tts_text]

        print(f"tts_out_list: {tts_out_list}")

        self.generate_tts_bin(self.out_tts_data_bin, tts_out_list)
        self.generate_tts_info_bin(self.out_tts_info_bin)
        self.generate_out_bin(self.out_bin)
        os.system(f"rm -r {self.out_tts_data_bin}")
        os.system(f"rm -r {self.out_tts_info_bin}")
        print(f"{self.out_bin} generation complete")

        return True

def read_tts_text_from_file(file_path):
    tts_text = []
    with open(file_path, 'r') as file:
        for line in file:
            line = line.strip()  # 去除首尾空白字符
            if not line or line.startswith('#'):  # 跳过空行和以#开头的注释行
                continue
            # 将竖线替换为逗号，统一用逗号分割
            line = line.replace('|', ',')
            parts = line.split(',')
            if len(parts) != 2:  # 确保分割后有两个部分
                print(f"Skipping malformed line: {line}")
                continue
            id_str, file_name = parts
            try:
                tts_text.append([int(id_str), file_name.strip()])  # 转换 ID 并去除文件名空格
            except ValueError as e:
                print(f"Error parsing line '{line}': {e}")
                continue
    return tts_text

if __name__ ==  '__main__':

    # 检查是否提供了足够的参数
    if len(sys.argv) < 2:
        print("Usage: python gen_tts_bin.py <file_path>")
        sys.exit(1)

    # 获取文件路径参数（第一个参数是文件路径）
    file_path = sys.argv[1]

    try:
        global ttsplay
        ttsplay = TtsPlay()
        tts_text = read_tts_text_from_file(file_path)
        ttsplay.run_tts_bin_gen(tts_text, "tts.bin")

    except Exception as e:
        print("======== ERROR ===========")
        print("[gen_tts_bin.py] Execution error")
        traceback.print_exc()
        print(str(e))
        print("======== ERROR ===========")
        sys.exit(60)
