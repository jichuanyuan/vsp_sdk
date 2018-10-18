#!/usr/bin/env python
# coding=utf-8

import json
import os
import operator

wav_base_path = "./resource/wav/"
json_basr_path = "./resource/json/"
output_file = "output_config.bin"
#Get config data as string
print("\n##############Get config data as string\n")
with open(json_basr_path + "plc_json") as file_config:
    str_config = file_config.read()

print(str_config)


#Split the data by line as list
print("\n##############Split the data by line as list\n")

list_config = [ json.loads(line_config) for line_config in str_config.splitlines()]

print(list_config)

buffer_bin = ""
index_wav = 0;
dict_wav_path = {}

#Field convert to char,char convert to string;and prepare for wav list
print("\n##############Field convert to char,char convert to string;and prepare for wav list\n")

for build_tmp in list_config:
    buffer_bin += chr(build_tmp["event"]) + chr(build_tmp["led"])
    if os.path.isfile(wav_base_path + build_tmp["wav"]):
        if wav_base_path + build_tmp["wav"] in dict_wav_path.keys():
            buffer_bin += chr(dict_wav_path[wav_base_path + build_tmp["wav"]])
        else:
            dict_wav_path[wav_base_path + build_tmp["wav"]] = index_wav
            buffer_bin += chr(dict_wav_path[wav_base_path + build_tmp["wav"]])
            index_wav += 1

#    print("")
#
#    print("buffer_bin:")
#    print(buffer_bin)
#
#    print("dict_wav_path:")
#    print(dict_wav_path)
#
#    print("dict_wav_path.keys():")
#    print(dict_wav_path.keys())
#
#    print("")

sorted_key_list = sorted(dict_wav_path, key=lambda x:dict_wav_path[x])
# sorted_key_list = sorted(d, key=lambda x:d[x], rbuild_tmprse=True)   倒序排列
print(sorted_key_list)

sorted_dict = map(lambda x:{x:dict_wav_path[x]}, sorted_key_list)
print(sorted_dict)

dict_wav_path = {}
list_wav_path = []
for i in sorted_dict:
    list_wav_path += i.keys()

print(list_wav_path)

def formatSize(bytes):
    try:
        bytes = float(bytes)
        kb = bytes / 1024
    except:
        print("传入的字节格式不对")
        return "Error"

    if kb >= 1024:
        M = kb / 1024
        if M >= 1024:
            G = M / 1024
            return "%fG" % (G)
        else:
            return "%fM" % (M)
    else:
        return "%fkb" % (kb)

def getDocSize(path):
    try:
        size = os.path.getsize(path)
        return size
    except Exception as err:
        print(err)

#Append header to output_file
print("\n##############Append header to output_file\n")

with open(output_file, 'wb') as file_bin:
    file_bin.write(buffer_bin.encode())
    file_bin.flush()


#Size control
    print("\n##############Size control\n")

    while getDocSize(output_file) < 60:
        file_bin.write(chr(int(0)).encode())
        file_bin.flush()

    print(getDocSize(output_file))


#Append wav data to output_file

    print("\n##############Append wav data to output_file\n")

    for wav_path in list_wav_path:
        print("")
        print("\nwav_path:" + wav_path)
        size_file_bin = getDocSize(output_file)
        size_wav = getDocSize(wav_path)
        if size_wav > 30000:
            print("./wav/" + wav_name + "is too large")
        print("\ngetDocSize(wav_path):" + str(getDocSize(wav_path)))

        print("\ngetDocSize(\"./" + output_file + "\"):" + str(getDocSize(output_file)))

        with open(wav_path, 'rb') as file_wav :
            buffer_file = file_wav.read()
            file_bin.write(buffer_file)
            file_bin.flush()

        while getDocSize(output_file) < size_file_bin + 30000:
            file_bin.write(chr(int(0)).encode())
            file_bin.flush()

print(getDocSize(output_file))








