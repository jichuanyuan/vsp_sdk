#!/usr/bin/python2.7
# -*- coding: utf-8 -*-
### websocket模块https://pypi.python.org/pypi/websocket-client
### oggfile是一个speex压缩的ogg文件,文件格式是Ogg data, Speex audio

import websocket
from websocket import ABNF
import time
import thread
import json
import ssl
import uuid
import sys
import os
import time
import wave
from pyaudio import PyAudio,paInt16
import logging
logging.basicConfig()

product_id = '278570459'  # 填入产品Id
apikey = '11da3ed2e26e462b81d978dc00f7bf3b'  # 填入apikey
url = 'ws://asr.dui.ai/runtime/v2/recognize?productId=' + product_id + '&apikey=' + apikey
my_uuid = ""

oggfile = ""
wavfile = ""

listfile = "list.html"

framerate=16000
NUM_SAMPLES=2000
channels=1
sampwidth=2
record_stop_enable=0

def _GetChThread():
    global record_stop_enable
    while True:
        if _GetchUnix().__call__() == 'q':
            record_stop_enable = 1
            break

def save_wave_file(filename,data):
    '''save the date to the wavfile'''
    wf=wave.open(filename,'wb')
    wf.setnchannels(channels)
    wf.setsampwidth(sampwidth)
    wf.setframerate(framerate)
    wf.writeframes(b"".join(data))
    wf.close()

def my_record(filename):
    global record_stop_enable
    pa=PyAudio()
    stream=pa.open(format = paInt16,channels=1,
                   rate=framerate,input=True,
                   frames_per_buffer=NUM_SAMPLES)

    my_buf=[]
    print 'Record Media,please Say Something'
    thread.start_new_thread(_GetChThread, ())
    while True:
        string_audio_data = stream.read(NUM_SAMPLES)
        my_buf.append(string_audio_data)
        if record_stop_enable:
            record_stop_enable = 0
            break

    save_wave_file(filename, my_buf)
    stream.close()

def PrintToFile(fileName, ASR_result, waveFileName):
    global my_uuid
    with open(fileName, "a+") as f1:
        f1.writelines("<tr>\n")
        f1.writelines("            <td>"+time.strftime('%Y-%m-%d/%H:%M:%S',time.localtime(time.time()))+"</td>\n")
        f1.writelines("            <td>"+ASR_result+"</td>\n")
        f1.writelines("\
            <td>\n\
                <audio controls=\"controls\">\n\
                <source src=\""+waveFileName+"\" type=\"audio/wav\"></source>\n\
                </audio>\n\
            </td>\n")
        f1.writelines("\
            <td>\n\
                <audio controls=\"controls\">\n\
                <source src=\""+"NEW_"+waveFileName+"\" type=\"audio/wav\"></source>\n\
                </audio>\n\
            </td>\n")
        f1.writelines("\
            <td>"+my_uuid+"</td>\n")
        f1.writelines("            </tr>\n")

def PrintEndFile(filename):
    with open(filename, "a+") as f1:
        f1.writelines("        </table>\n")
        f1.writelines("    </body>\n")
        f1.writelines("</html>\n")

def CheckFile(filename, gain):
    with open(filename, "a+") as f1:
        lines = f1.readlines()
        lenLines = len(lines)
        if(len(lines) > 3):
            endLine = lines[-1]
            if "</html>" in  endLine:
                removeLine(filename, lenLines-1)
            endLine = lines[-2]
            if "</body>" in endLine:
                removeLine(filename, lenLines-2)
            endLine = lines[-3]
            if "</table>" in endLine:
                removeLine(filename, lenLines-3)
        else:
            f1.writelines("\
<!DOCTYPE html>\n\
<html lang=\"en\">\n\
    <head>\n\
        <meta http-equiv=\"Content-Type\" content=\"text/html; charset=utf-8\">\n\
    <title>NationalChip UAC Test Script</title>\n\
    <body>\n\
        <table border=\"1\">\n\
            <caption><h3>NationalChip UAC Test System</h3><br/>gain : "+gain+"</caption>\n\
            <tr>\n\
                <th>Time</th>\n\
                <th>Test ASR Result</th>\n\
                <th>Origin Media</th>\n\
                <th>Gain Media</th>\n\
                <th>Request Id</th>\n\
            </tr>\n\
            \n\
            ")

def removeLine(filename, lineno):
    fro = open(filename, "r")

    current_line = 0
    while current_line < lineno:
        fro.readline()
        current_line += 1

    seekpoint = fro.tell()
    frw = open(filename, "r+")
    frw.seek(seekpoint, 0)

    # read the line we want to discard
    fro.readline()  # 读入一行进内内存 同时！ 文件指针下移实现删除

    # now move the rest of the lines in the file
    # one line back
    chars = fro.readline()
    while chars:
        frw.writelines(chars)
        chars = fro.readline()

    fro.close()
    frw.truncate()
    frw.close()

def on_message(ws, message):
    global listfile
    global wavfile
    print 'Message>>>>>>>>>>>>>>>>>>>>>>>>'
    # print message
    asr_result = eval(message).get("result").get("rec")
    print asr_result
    PrintToFile(listfile, asr_result, wavfile)
    print 'Message<<<<<<<<<<<<<<<<<<<<<<<<'
    ws.close()


def on_error(ws, error):
    print 'error>>>>>>>>>>>>>>>>>>>>>>'
    print error
    print 'error<<<<<<<<<<<<<<<<<<<<<<'


def on_close(ws):
    print "### closed ###"

def Usage():
    print "please use python2.7 test.py gain"
    print "gain is Gain, if don't have gain,it will don't bigger or smaller the wav."
    print "key puss 'q',will quit the program."


def ChangeVolume(inputFile, outputFile, gain):
    cmd_line = "ffmpeg -i " + inputFile + " -ar 16000 -filter:a \"volume=" + gain +"\" "
    cmd_line += outputFile
    cmd_line += " -loglevel 0"
    print "==============> " + cmd_line + " ========>"
    os.system(cmd_line)

def Wav2Ogg(inputFile, outputFile):
    cmd_line = "speexenc -w --rate 16000 --le --16bit "
    cmd_line += inputFile +" "+ outputFile
    os.system(cmd_line)
    print "==============> " + cmd_line + " ========>"


def on_open(ws):
    global my_uuid
    # my_uuid = str(uuid.uuid1()).replace('-', '')
    def run(*args):
        content = {
            "context": {
                "productId": product_id,
                "userId": "x",
                "deviceName": "x",
                "sdkName": "x"
            },
            "request": {
                "requestId": my_uuid,
                "audio": {
                    "audioType": "wav",
                    "sampleBytes": 2,
                    "sampleRate": 16000,
                    "channel": 1
                },
                "asr": {
                    "enableVAD": True,
                    "enableRealTimeFeedback": False
                }
            }
        }
        ws.send(json.dumps(content))
        step = 400
        try:
            with open(wavfile, 'rb') as f:
                print "thread terminating..."
                while True:
                    data = f.read(step)
                    if data:
                        ws.send(data, ABNF.OPCODE_BINARY)
                        if len(data) < step:
                            break
                        # time.sleep(0.1)

            ws.send('', ABNF.OPCODE_BINARY)
        except IOError as reason:
            print reason
            print "Maybe don't have the file."
            keep_running = False
            ws.close()
    thread.start_new_thread(run, ())


class _GetchUnix:
    def __init__(self):
        import tty, sys

    def __call__(self):
        import sys, tty, termios
        fd = sys.stdin.fileno()
        old_settings = termios.tcgetattr(fd)
        try:
            tty.setraw(sys.stdin.fileno())
            ch = sys.stdin.read(1)
        finally:
            termios.tcsetattr(fd, termios.TCSADRAIN, old_settings)
        return ch

def InputKey():
    # myStr = input("Enter your input:")
    myStr = raw_input("Enter your input:")
    return myStr

def Main():
    global wavfile
    global my_uuid
    global listfile

    if len(sys.argv) < 2:
        Usage()
        return False
    if len(sys.argv) == 2:
        if sys.argv[1] != "":
            gain = sys.argv[1]
        else:
            gain = "1"
    else:
        gain = "1"

    CheckFile(listfile,gain)
    print "Press 'm' to exit"
    while True:
        vad_key = _GetchUnix().__call__()
        if vad_key == 'w':
            kws_key = _GetchUnix().__call__()
            if kws_key == 'a':
                print "Hei,Start Record !"
                my_uuid = str(uuid.uuid1()).replace('-', '')
                wavfile = my_uuid
                wavfile += ".wav"
                my_record(wavfile)
                print "Change Volume !"
                ChangeVolume(wavfile, "NEW_" + wavfile, gain)
                print "Now Send To Cloud !"
                return True
            elif kws_key == 'q':
                pass
        elif vad_key == 'm':
            print "See You !"
            return False


if __name__ == "__main__":

    while True:
        if Main() == True:
            ws = websocket.WebSocketApp(url, on_message=on_message,
                                        on_error=on_error, on_close=on_close)
            ws.on_open = on_open
            ws.run_forever(sslopt={"cert_reqs": ssl.CERT_NONE})
        else:
            PrintEndFile(listfile)
            break
