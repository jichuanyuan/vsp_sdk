#!/usr/bin/env python
# coding=utf-8

import json
import os
import operator


def getDocSize(path):
    try:
        size = os.path.getsize(path)
        return size
    except Exception as err:
        print(err)

#
#def formatSize(bytes):
#    try:
#        bytes = float(bytes)
#        kb = bytes / 1024
#    except:
#        print("传入的字节格式不对")
#        return "Error"
#
#    if kb >= 1024:
#        M = kb / 1024
#        if M >= 1024:
#            G = M / 1024
#            return "%fG" % (G)
#        else:
#            return "%fM" % (M)
#    else:
#        return "%fkb" % (kb)
#


wav_base_path = "./resource/wav/"
json_basr_path = "./resource/json/"
output_file = "output_config.bin"
configs_num = 20 # Json's lines num must be less than this
#configs number

#1th Byte:event_id,2th Byte:led_behavior,3-4th Byte:Reserved,5-8th Byte:wav_offset,9-12th Byte:wav_size
config_each_info_size = 12

config_head_size = configs_num * config_each_info_size
wav_farme_size = 4096

#Get config data as string
print("\n##############Get config data as string\n")
with open(json_basr_path + "plc_json") as file_config:
    str_config = file_config.read()

print(str_config)


#Split the data by line as list
print("\n##############Split the data by line as list\n")

list_config = [ json.loads(line_config) for line_config in str_config.splitlines()]

print(list_config)

buffer_bin              = ""
index_wav               = 0
dict_wav_path           = {}
dict_wav_path_offset    = {}
dict_wav_path_size      = {}
buffer_bin_offest       = config_head_size


#Parsing json;prepare for event and wav info
print("\n##############Field convert to char,char convert to string;and prepare for wav list\n")

for build_tmp in list_config:
    if "event_id" in build_tmp.keys(): #4 bytes alignment
        buffer_bin += chr(build_tmp["event_id"]) \
                + chr(build_tmp["led"] if "led" in build_tmp.keys() else 0) \
                + chr(build_tmp["uart"] if "uart" in build_tmp.keys() else 0) \
                + chr(build_tmp["irr"] if "irr" in build_tmp.keys() else 0)
    else:
        print("Error: Please cheack json file, some lines lossed \"event_id\" !")


    if "wav" in build_tmp.keys() and os.path.isfile(wav_base_path + build_tmp["wav"]):
        if wav_base_path + build_tmp["wav"] in dict_wav_path.keys(): #Note the Big-end and Little-end
            pass
        else:
            dict_wav_path[wav_base_path + build_tmp["wav"]] = index_wav
            dict_wav_path_offset[wav_base_path + build_tmp["wav"]] = buffer_bin_offest
            dict_wav_path_size[wav_base_path + build_tmp["wav"]] = ((getDocSize(wav_base_path + build_tmp["wav"]) - 48) / wav_farme_size + 1) * wav_farme_size
            buffer_bin_offest += dict_wav_path_size[wav_base_path + build_tmp["wav"]]
            index_wav += 1

        buffer_bin += chr((dict_wav_path_offset[wav_base_path + build_tmp["wav"]] & 0x000000ff))
        buffer_bin += chr((dict_wav_path_offset[wav_base_path + build_tmp["wav"]] & 0x0000ff00) >> 8)
        buffer_bin += chr((dict_wav_path_offset[wav_base_path + build_tmp["wav"]] & 0x00ff0000) >> 16)
        buffer_bin += chr((dict_wav_path_offset[wav_base_path + build_tmp["wav"]] & 0xff000000) >> 24)
        buffer_bin += chr(dict_wav_path_size[wav_base_path + build_tmp["wav"]] & 0x000000ff)
        buffer_bin += chr((dict_wav_path_size[wav_base_path + build_tmp["wav"]] & 0x0000ff00) >> 8)
        buffer_bin += chr((dict_wav_path_size[wav_base_path + build_tmp["wav"]] & 0x00ff0000) >> 16)
        buffer_bin += chr((dict_wav_path_size[wav_base_path + build_tmp["wav"]] & 0xff000000) >> 24)
    else:
        buffer_bin += chr(0)
        buffer_bin += chr(0)
        buffer_bin += chr(0)
        buffer_bin += chr(0)
        buffer_bin += chr(0)
        buffer_bin += chr(0)
        buffer_bin += chr(0)
        buffer_bin += chr(0)


sorted_key_list = sorted(dict_wav_path, key=lambda x:dict_wav_path[x])
# sorted_key_list = sorted(d, key=lambda x:d[x], rbuild_tmprse=True)   倒序排列
print("sorted_key_list")
print(sorted_key_list)

sorted_dict = map(lambda x:{x:dict_wav_path[x]}, sorted_key_list)
print("sorted_dict")
print(sorted_dict)

dict_wav_path = {}
list_wav_path = []
for i in sorted_dict:
    list_wav_path += i.keys()

print(list_wav_path)

#Append header to output_file
print("\n##############Append header to output_file\n")

with open(output_file, 'wb') as file_bin:
    file_bin.write(buffer_bin)
    file_bin.flush()


#Size control
    print("\n##############Size control\n")

    while getDocSize(output_file) < config_head_size:
        file_bin.write(chr(0))
        file_bin.flush()

    print(getDocSize(output_file))


#Append wav data to output_file

    print("\n##############Append wav data to output_file\n")

    for wav_path in list_wav_path:
        print("")
        print("\nwav_path:" + wav_path)
        size_wav = getDocSize(wav_path)

        print("\ngetDocSize(wav_path):" + str(getDocSize(wav_path)))

        print("\ngetDocSize(\"./" + output_file + "\"):" + str(getDocSize(output_file)))

        with open(wav_path, 'rb') as file_wav :
            buffer_file = file_wav.read(48) #Abandon wav head
            buffer_file = file_wav.read()
            file_bin.write(buffer_file)
            file_bin.flush()

        while getDocSize(output_file) < dict_wav_path_offset[wav_path] + dict_wav_path_size[wav_path]:
            file_bin.write(chr(int(0)).encode())
            file_bin.flush()

print(getDocSize(output_file))

