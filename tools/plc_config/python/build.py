#!/usr/bin/env python
# coding=utf-8

import json
import os
import operator

import sys, getopt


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

wav_base_path   = "./resource/wav/"
mp3_base_path   = "./resource/mp3/"
audio_base_path = ""
json_basr_path  = "./resource/json/plc_json"
output_file     = "output_config.bin"
configs_num     = 20 # Json's lines num must be less than this
#configs number

audio_farme_size = 4096

def print_help_info():
    print "build.py"
    print "-h/--help                        [Show help info]"
    print "-i/--json_file   <json_file>     [Json file for input, default:./resource/json/plc_json]"
    print "-o/--output_file <output_file>   [File name for output, default:output_config.bin]"
    print "--mp3_path       <mp3_path>      [Path of mp3 file, default:./resource/mp3/]"
    print "--wav_path       <wav_path>      [Path of wav file, default:./resource/wav/]"
    print "--configs_num    <configs_num>   [The max lines num of input json,this depends on vsp's compile configuration]"

def get_opt(argv):

    global wav_base_path
    global mp3_base_path
    global audio_base_path
    global json_basr_path
    global output_file
    global configs_num

    try:
        opts, args = getopt.getopt(argv,"hi:o:",["json_file=","output_file=","mp3_path=","wav_path=","configs_num=","help"])
    except getopt.GetoptError:
        print_help_info()
        sys.exit(2)
    for opt, arg in opts:
        if opt in ("-h", "--help"):
            print_help_info()
            sys.exit()

        elif opt in ("-i", "--json_file"):
            if os.path.exists(arg):
                json_basr_path = arg
            else:
                print_help_info()
                print
                print "error:Please cheack json_file!"
                sys.exit()

        elif opt in ("-o", "--output_file"):
            output_file = arg


        elif opt == '--mp3_path':
            if os.path.exists(arg):
                mp3_base_path = arg
            else:
                print_help_info()
                print
                print "error:Please cheack mp3_path!"
                sys.exit()

        elif opt == '--wav_path':
            if os.path.exists(arg):
                wav_base_path = arg
            else:
                print_help_info()
                print
                print "error:Please cheack wav_path!"
                sys.exit()

        elif opt == '--configs_num':
            if arg > 0:
                configs_num = arg
            else:
                print_help_info()
                print
                print "error:Please cheack configs_num!"
                sys.exit()



if __name__ == "__main__":

    get_opt(sys.argv[1:])

#1th Byte:event_id,2th Byte:led_behavior,3-4th Byte:Reserved,5-8th Byte:audio_offset,9-12th Byte:audio_size
    config_each_info_size = 12
    config_head_size = configs_num * config_each_info_size

#Get config data as string
    print("\n##############Get config data as string\n")
    with open(json_basr_path) as file_config:
        str_config = file_config.read()

    print(str_config)


#Split the data by line as list
    print("\n##############Split the data by line as list\n")

    list_config = [ json.loads(line_config) for line_config in str_config.splitlines()]

    print(list_config)

    buffer_bin              = ""
    index_audio               = 0
    dict_audio_path           = {}
    dict_audio_path_offset    = {}
    dict_audio_path_size      = {}
    buffer_bin_offest       = config_head_size
    int_audio_head          = 0


#Parsing json;prepare for event and audio info
    print("\n##############Field convert to char,char convert to string;and prepare for audio list\n")

    for build_tmp in list_config:
        if "event_id" in build_tmp.keys(): #4 bytes alignment
            buffer_bin += chr(build_tmp["event_id"]) \
                    + chr(build_tmp["led"] if "led" in build_tmp.keys() else 0) \
                    + chr(build_tmp["uart"] if "uart" in build_tmp.keys() else 0) \
                    + chr(build_tmp["irr"] if "irr" in build_tmp.keys() else 0)
        else:
            print("Error: Please cheack json file, some lines lossed \"event_id\" !")


        if "wav" in build_tmp.keys() and os.path.isfile(wav_base_path + build_tmp["wav"]):
            audio_base_path = wav_base_path
            int_audio_head = 48
            if audio_base_path + build_tmp["wav"] in dict_audio_path.keys(): #Note the Big-end and Little-end
                pass
            else:
                dict_audio_path[audio_base_path + build_tmp["wav"]] = index_audio
                dict_audio_path_offset[audio_base_path + build_tmp["wav"]] = buffer_bin_offest
                dict_audio_path_size[audio_base_path + build_tmp["wav"]] = ((getDocSize(audio_base_path + build_tmp["wav"]) - 48) / audio_farme_size + 1) * audio_farme_size
                buffer_bin_offest += dict_audio_path_size[audio_base_path + build_tmp["wav"]]
                index_audio += 1

            buffer_bin += chr((dict_audio_path_offset[audio_base_path + build_tmp["wav"]] & 0x000000ff))
            buffer_bin += chr((dict_audio_path_offset[audio_base_path + build_tmp["wav"]] & 0x0000ff00) >> 8)
            buffer_bin += chr((dict_audio_path_offset[audio_base_path + build_tmp["wav"]] & 0x00ff0000) >> 16)
            buffer_bin += chr((dict_audio_path_offset[audio_base_path + build_tmp["wav"]] & 0xff000000) >> 24)
            buffer_bin += chr(dict_audio_path_size[audio_base_path + build_tmp["wav"]] & 0x000000ff)
            buffer_bin += chr((dict_audio_path_size[audio_base_path + build_tmp["wav"]] & 0x0000ff00) >> 8)
            buffer_bin += chr((dict_audio_path_size[audio_base_path + build_tmp["wav"]] & 0x00ff0000) >> 16)
            buffer_bin += chr((dict_audio_path_size[audio_base_path + build_tmp["wav"]] & 0xff000000) >> 24)

        elif "mp3" in build_tmp.keys() and os.path.isfile(mp3_base_path + build_tmp["mp3"]):
            audio_base_path = mp3_base_path
            if audio_base_path + build_tmp["mp3"] in dict_audio_path.keys(): #Note the Big-end and Little-end
                pass
            else:
                dict_audio_path[audio_base_path + build_tmp["mp3"]] = index_audio
                dict_audio_path_offset[audio_base_path + build_tmp["mp3"]] = buffer_bin_offest
                dict_audio_path_size[audio_base_path + build_tmp["mp3"]] = (getDocSize(audio_base_path + build_tmp["mp3"]) / audio_farme_size + 1) * audio_farme_size
                buffer_bin_offest += dict_audio_path_size[audio_base_path + build_tmp["mp3"]]
                index_audio += 1

            buffer_bin += chr((dict_audio_path_offset[audio_base_path + build_tmp["mp3"]] & 0x000000ff))
            buffer_bin += chr((dict_audio_path_offset[audio_base_path + build_tmp["mp3"]] & 0x0000ff00) >> 8)
            buffer_bin += chr((dict_audio_path_offset[audio_base_path + build_tmp["mp3"]] & 0x00ff0000) >> 16)
            buffer_bin += chr((dict_audio_path_offset[audio_base_path + build_tmp["mp3"]] & 0xff000000) >> 24)
            buffer_bin += chr(dict_audio_path_size[audio_base_path + build_tmp["mp3"]] & 0x000000ff)
            buffer_bin += chr((dict_audio_path_size[audio_base_path + build_tmp["mp3"]] & 0x0000ff00) >> 8)
            buffer_bin += chr((dict_audio_path_size[audio_base_path + build_tmp["mp3"]] & 0x00ff0000) >> 16)
            buffer_bin += chr((dict_audio_path_size[audio_base_path + build_tmp["mp3"]] & 0xff000000) >> 24)

        else:
            buffer_bin += chr(0)
            buffer_bin += chr(0)
            buffer_bin += chr(0)
            buffer_bin += chr(0)
            buffer_bin += chr(0)
            buffer_bin += chr(0)
            buffer_bin += chr(0)
            buffer_bin += chr(0)


    sorted_key_list = sorted(dict_audio_path, key=lambda x:dict_audio_path[x])
# sorted_key_list = sorted(d, key=lambda x:d[x], rbuild_tmprse=True)   倒序排列
    print("sorted_key_list")
    print(sorted_key_list)

    sorted_dict = map(lambda x:{x:dict_audio_path[x]}, sorted_key_list)
    print("sorted_dict")
    print(sorted_dict)

    dict_audio_path = {}
    list_audio_path = []
    for i in sorted_dict:
        list_audio_path += i.keys()

    print(list_audio_path)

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

        for audio_path in list_audio_path:
            print("")
            print("\naudio_path:" + audio_path)
            print("\ngetDocSize(audio_path):" + str(getDocSize(audio_path)))
            print("\ngetDocSize(\"./" + output_file + "\"):" + str(getDocSize(output_file)))

            with open(audio_path, 'rb') as file_wav :
                buffer_file = file_wav.read(48) #Abandon wav head
                buffer_file = file_wav.read()
                file_bin.write(buffer_file)
                file_bin.flush()

            while getDocSize(output_file) < dict_audio_path_offset[audio_path] + dict_audio_path_size[audio_path]:
                file_bin.write(chr(int(0)).encode())
                file_bin.flush()

    print(getDocSize(output_file))

