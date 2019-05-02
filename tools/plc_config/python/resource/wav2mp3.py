#!/usr/bin/env python
# coding=utf-8

import sys
import os
import getopt


# 递归检出路径下的wav文件路径和不带后缀的文件名
def listDir(rootDir, list_wav_path, list_wav_name):
    for filename in os.listdir(rootDir):
        pathname = os.path.join(rootDir, filename)
        if (os.path.isfile(pathname)):
            if (os.path.splitext("".join(pathname))[-1] == ".wav"):
                list_wav_path += ' '
                list_wav_path[len(list_wav_path) - 1] = pathname
                list_wav_name += ' '
                list_wav_name[len(list_wav_name) - 1] = os.path.splitext("".join(filename))[0]
        else:
            listDir(pathname, list_wav_path, list_wav_name)


version = "v1_0"

list_wav_path = []
list_wav_name = []
path_wav = ""
path_mp3 = ""
mp3_rate = 16000
mp3_bitrate = 64000

if len(sys.argv) == 1:
    print("Argument error! Usage: python wav2mp3.py [-s/--source <wav path>] [-o/--output <out_path>] [-r/--rate <rate> (default: 16000)] [-b/--bitrate <bitrate> (default: 64000)] [-h (call help)]")
    sys.exit()

try:
    opts, args = getopt.getopt(sys.argv[1:], "vhs:o:r:b:", ["version", "help", "output=", "source=", "rate=", "bitrate="])
except getopt.GetoptError:
    print("argv error,please input")

for cmd, arg in opts:  # 使用一个循环，每次从opts中取出一个两元组，赋给两个变量。cmd保存选项参数，arg为附加参数。接着对取出的选项参数进行处理。
    if cmd in ("-h", "--help"):
        print("Usage: python wav2mp3.py [-v/--version] [-s/--source <wav path>] [-o/--output <out_path>] [-r/--rate <rate> (default: 16000)] [-b/--bitrate <bitrate> (default: 64000)] [-h (call help)]")
        sys.exit()
    elif cmd in ("-o", "--output"):
        path_mp3 = arg
    elif cmd in ("-s", "--source"):
        path_wav = arg
    elif cmd in ("-r", "--rate"):
        mp3_rate = arg
    elif cmd in ("-b", "--bitrate"):
        mp3_bitrate = arg
    elif cmd in ("-v", "--version"):
        print ("%s version :" % sys.argv[0])
        print version
        sys.exit()

if (len(path_wav) == 0 or len(path_mp3) == 0):
    print "Argument error! Usage: python wav2mp3.py [-s/--source <wav path>] [-o/--output <out_path>] [-r/--rate <rate> (default: 16000)] [-b/--bitrate <bitrate> (default: 64000)] [-h (call help)]"
    sys.exit()

if (path_wav.endswith('/') == False):
    path_wav += '/'

if (path_mp3.endswith('/') == False):
    path_mp3 += '/'

print "wav path:" + "".join(path_mp3)
print "out_path:" + "".join(path_wav)

if (os.path.exists(path_wav)):
    if(os.path.exists(path_mp3) == False ):
        os.makedirs(path_mp3)
else:
    print "Argument error! Usage: python wav2mp3.py [-s/--source <wav path>] [-o/--output <out_path>] [-r/--rate <rate> (default: 16000)] [-b/--bitrate <bitrate> (default: 64000)] [-h (call help)]"
    sys.exit()

listDir(path_wav, list_wav_path, list_wav_name)

for i, sub_list in enumerate(list_wav_path):
    patn_source_wav = "".join(sub_list)
    path_out_mp3    = path_mp3 + "".join(list_wav_name[i]) + ".mp3"
    print ("ffmpeg -y -i "+ patn_source_wav + " -vn " + " -ar " + str(mp3_rate) + " -ac 1 " + " -ab " + str(mp3_bitrate) +" -f mp2 " + path_out_mp3)
    os.system("ffmpeg -y -i "+ patn_source_wav + " -vn " + " -ar " + str(mp3_rate) + " -ac 1 " + " -ab " + str(mp3_bitrate) +" -f mp2 " + path_out_mp3)

print "Done"




