#!/usr/bin/env python
# coding=utf-8

import json
import os


"""
Get config data as string
"""
with open('plc_json') as file_config:
    str_config = file_config.read()

print(str_config)


"""
Split the data by line as list
"""
list_config = [ json.loads(line_config) for line_config in str_config.splitlines()]

print(list_config)

buffer_bin = ""
index_wav = 0;
list_wav = {}

"""
Field convert to char,char convert to string;and prepare for wav list
"""
for eve in list_config:
    buffer_bin += chr(eve["event"]) + chr(eve["led"])
    if os.path.isfile(eve["wav"]):
        if eve["wav"] in list_wav.keys():
            buffer_bin += chr(list_wav[eve["wav"]])
        else:
            list_wav[eve["wav"]] = index_wav
            buffer_bin += chr(list_wav[eve["wav"]])
            index_wav += 1



    print(buffer_bin)
    print(list_wav)
    print(list_wav.keys())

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

"""
Append header to config.bin
"""
with open("./config.bin", 'wb') as file_bin:
    file_bin.write(buffer_bin.encode())
    file_bin.flush()

"""
Size control
"""
    while getDocSize("./config.bin") < 30:
        file_bin.write(chr(int(0)).encode())
        file_bin.flush()
    
    print(getDocSize("./config.bin"))

"""
Append wav data to config.bin
"""
    for wav_name in list_wav.keys():
        path_wav = "./" + wav_name
        size_file_bin = getDocSize("./config.bin")
        size_wav = getDocSize(path_wav)
        if size_wav > 30000:
            print("./" + wav_name + "is too large")
        print(getDocSize(path_wav))

        print(getDocSize("./config.bin"))

        with open(path_wav, 'rb') as file_wav :
            buffer_file = file_wav.read()
            file_bin.write(buffer_file)
            file_bin.flush()

        while getDocSize("./config.bin") < size_file_bin + 30000:
            file_bin.write(chr(int(0)).encode())
            file_bin.flush()
        
print(getDocSize("./config.bin"))
    







