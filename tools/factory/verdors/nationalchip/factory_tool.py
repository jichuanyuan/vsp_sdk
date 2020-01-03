#!/usr/bin/env python
# coding=utf-8


import serial
from  Tkinter import *
import time, threading
import os

print time.strftime('%Y-%m-%d %H:%M:%S',time.localtime(time.time()))

dict_global_flags = {
        "all_finish_flag":False, \
        "led_test_flag":False, \
        "led_test_result":False, \
        "mic_test_flag":False, \
        "mic_test_result":False, \
        "speaker_test_flag":False, \
        "speaker_test_result":False}

list_global_detect_keys = ["led_test_flag", \
                           "mic_test_flag", \
                           "speaker_test_flag"]

list_global_result_keys = ["led_test_result", \
                            "mic_test_result",\
                            "speaker_test_result"]

dict_global_report = {}

dict_serial_config = {}

str_output_file_serial_log = "output/" + time.strftime('%Y-%m-%d %H-%M-%S',time.localtime(time.time())) + "-serial_log.txt"
str_output_file_test_log = "output/" + time.strftime('%Y-%m-%d %H-%M-%S',time.localtime(time.time())) + "-test_log.txt"
str_output_file_test_report = "output/" + time.strftime('%Y-%m-%d %H-%M-%S',time.localtime(time.time())) + "-test_report.txt"

def fun_appand_test_log_file(file_name, data):
    with open(file_name, 'ab') as file_handle:
                file_handle.write(data)
                file_handle.flush()

def fun_detect_test_progress():
    global list_global_detect_keys
    lock_thread_serial.acquire()
    try:
        global dict_global_flags
        dict_global_flags["all_finish_flag"] = True
        for key in list_global_detect_keys:
            if dict_global_flags[key] == False:
                dict_global_flags["all_finish_flag"] = False

    finally:
        lock_thread_serial.release()



def fun_refresh_text(text, str_text):
    text['state'] = 'normal'
    text.insert('end', str_text)
    text.see(END)
    text['state'] = 'disabled'

def fun_refresh_text_and_appand_test_log_file(text, str_text):
    global str_output_file_test_log
    str_time = time.strftime('%Y-%m-%d %H:%M:%S',time.localtime(time.time()))
    str_tmp =  str_time + str_text
    fun_refresh_text(text_log, str_tmp)
    fun_appand_test_log_file(str_output_file_test_log, str_tmp)

def fun_test_mic(text):#######################################################################################################
    if text.find("Pass") != -1:
        return True
    else:
        return False


def fun_thread_serial():
    global str_output_file_serial_log
    with open(str_output_file_serial_log, 'ab') as file_handle:
        while True:
            while serial_board.inWaiting() > 0:
                str_tmp_text = serial_board.readline()
                file_handle.write(str_tmp_text)
                file_handle.flush()
                fun_refresh_text(text_serial, str_tmp_text)

                lock_thread_serial.acquire()
                try:
                    global dict_global_flags
                    if str_tmp_text.find("Test_Result") != -1 and dict_global_flags["mic_test_flag"] == False:
                        if fun_test_mic(str_tmp_text) == True:#######################################################################################################
                            dict_global_flags["mic_test_result"] = True
                            lock_thread_file.acquire()
                            try:
                                fun_refresh_text_and_appand_test_log_file(text_log, "-[自动更新]:麦克风正常。\n")
                            finally:
                                lock_thread_file.release()

                            lock_thread_lable.acquire()
                            try:
                                lable_mic['bg'] = 'green'
                            finally:
                                lock_thread_lable.release()
                        else:
                            lock_thread_file.acquire()
                            try:
                                fun_refresh_text_and_appand_test_log_file(text_log, "-[自动更新]:麦克风故障。\n")
                            finally:
                                lock_thread_file.release()

                            lock_thread_lable.acquire()
                            try:
                                lable_mic['bg'] = 'red'
                            finally:
                                lock_thread_lable.release()

                        dict_global_flags["mic_test_flag"] = True
                finally:
                    lock_thread_serial.release()





def fun_button_led_ok_command():
    lable_led['bg'] = 'green'
    fun_refresh_text_and_appand_test_log_file(text_log, "-[手动更新]:LED正常。\n")

    lock_thread_serial.acquire()
    try:
        global dict_global_flags
        dict_global_flags["led_test_flag"] = True
        dict_global_flags["led_test_result"] = True
    finally:
        lock_thread_serial.release()

def fun_button_led_err_command():
    lable_led['bg'] = 'red'
    fun_refresh_text_and_appand_test_log_file(text_log, "-[手动更新]:LED故障。\n")

    lock_thread_serial.acquire()
    try:
        global dict_global_flags
        dict_global_flags["led_test_flag"] = True
        dict_global_flags["led_test_result"] = False
    finally:
        lock_thread_serial.release()

def fun_button_speaker_ok_command():
    lable_speaker['bg'] = 'green'
    str_time = time.strftime('%Y-%m-%d %H:%M:%S',time.localtime(time.time()))
    fun_refresh_text_and_appand_test_log_file(text_log, "-[手动更新]:扬声器正常。\n")

    lock_thread_serial.acquire()
    try:
        global dict_global_flags
        dict_global_flags["speaker_test_flag"] = True
        dict_global_flags["speaker_test_result"] = True
    finally:
        lock_thread_serial.release()

def fun_button_speaker_err_command():
    lable_speaker['bg'] = 'red'
    str_time = time.strftime('%Y-%m-%d %H:%M:%S',time.localtime(time.time()))
    fun_refresh_text_and_appand_test_log_file(text_log, "-[手动更新]:扬声器故障。\n")

    lock_thread_serial.acquire()
    try:
        global dict_global_flags
        dict_global_flags["speaker_test_flag"] = True
        dict_global_flags["speaker_test_result"] = False
    finally:
        lock_thread_serial.release()

def fun_button_test_command():
    varstr_button_test_text.set('重新测试')
    lable_led['bg'] = 'pink'
    lable_speaker['bg'] = 'pink'
    lock_thread_lable.acquire()
    try:
        lable_mic['bg'] = 'pink'
    finally:
        lock_thread_lable.release()

    lock_thread_serial.acquire()
    try:
        global dict_global_flags
        for key in dict_global_flags.keys():
            dict_global_flags[key] = False
    finally:
        lock_thread_serial.release()

    button_led_ok['state'] = "normal"
    button_led_err['state'] = "normal"
    button_speaker_ok['state'] = "normal"
    button_speaker_err['state'] = "normal"
    button_save['state'] = "normal"

    serial_board.write('123')
    fun_refresh_text_and_appand_test_log_file(text_log, "-[提示]:测试开始，请注意观察并输入测试结果。\n")

def fun_button_save_command():
    fun_detect_test_progress()
    lock_thread_serial.acquire()
    try:
        global dict_global_flags
        if dict_global_flags["all_finish_flag"]:
            fun_refresh_text_and_appand_test_log_file(text_log, "-[提示]:测试结果已保存。\n")

            for key in list_global_result_keys:
                dict_global_report[key] = dict_global_flags[key]
            with open(str_output_file_test_report, 'ab') as file_handle:
                file_handle.write(str(dict_global_report))
                file_handle.flush()

            button_led_ok['state'] = "disabled"
            button_led_err['state'] = "disabled"
            button_speaker_ok['state'] = "disabled"
            button_speaker_err['state'] = "disabled"
            button_save['state'] = "disabled"

            varstr_button_test_text.set('开始测试')
            lable_led['bg'] = 'pink'
            lable_mic['bg'] = 'pink'
            lable_speaker['bg'] = 'pink'

        else:
            fun_refresh_text_and_appand_test_log_file(text_log, "-[提示]:测试尚未完成，如需重新测试请点击<重新测试>按键，请注意观察并输入测试结果。\n")

    finally:
        lock_thread_serial.release()

def fun_button_exit_command():
    root.destroy()

def fun_button_set_serial():
    dict_serial_config["serial_port"] = text_set_serial_port.get(0.0, "end").lstrip().strip('\n')
    dict_serial_config["serial_raet"] = text_set_serial_raet.get(0.0, "end").lstrip().strip('\n')
    root.destroy()

#######################################################################################################
if os.path.exists("output") == False:
    os.mkdir("output")

root = Tk()                     # 创建窗口对象的背景色
root.title(">>> Factory tool <<<")
root.attributes('-fullscreen', True)
frame_1 = Frame(root)

button_set_serial = Button(frame_1, text="确定", font=("Arial", 20), bd = 4, fg = "black", command=fun_button_set_serial)
button_set_serial.pack(side=LEFT, expand=1)

frame_1.pack(fill=BOTH, expand=1)

frame_2 = Frame(root)

lable_set_serial_port = Label(frame_2, text='设置串口号:', font=("Arial", 30), bg='pink', bd=10)
lable_set_serial_port.pack(side=LEFT, fill=BOTH, expand=1)

text_set_serial_port = Text(frame_2, font=("Arial", 20), bd=4, height=1)
text_set_serial_port.insert(END, 'COM3')
text_set_serial_port.pack(side=LEFT, fill=BOTH, expand=1)

frame_2.pack(expand=1)

frame_3 = Frame(root)

lable_set_serial_raet = Label(frame_3, text='设置波特率:', font=("Arial", 30), bg='pink', bd=10)
lable_set_serial_raet.pack(side=LEFT, fill=BOTH, expand=1)

text_set_serial_raet = Text(frame_3, font=("Arial", 20), bd=4, height=1)
text_set_serial_raet.insert(END, '115200')
text_set_serial_raet.pack(side=LEFT, fill=BOTH, expand=1)

frame_3.pack(expand=1)
root.mainloop()                 # 进入消息循环


serial_board = serial.Serial(dict_serial_config["serial_port"], dict_serial_config["serial_raet"])
#serial_board = serial.Serial("COM3", 115200)

thread_serial = threading.Thread(group=None, target=fun_thread_serial, name='SerialThread')
thread_serial.setDaemon(True)
thread_serial.start()
lock_thread_serial = threading.Lock()
lock_thread_file = threading.Lock()
lock_thread_lable = threading.Lock()



root = Tk()                     # 创建窗口对象的背景色
root.title(">>> Factory tool <<<")
root.attributes('-fullscreen', True)
#root.overrideredirect(True)

varstr_text_log_text = StringVar()
varstr_text_log_text.set('测试信息:\n')
varstr_button_test_text = StringVar()
varstr_button_test_text.set('开始测试')



frame_1 = Frame(root)

frame_1_led = Frame(frame_1, bd=20)

lable_led       = Label(frame_1_led, text='LED灯', font=("Arial", 30), bg='pink', bd=10)
lable_led.pack(side=TOP, fill=BOTH, expand=1)

button_led_ok   = Button(frame_1_led, state=DISABLED, text='正常', font=("Arial", 30), bd = 4, fg = "green", command=fun_button_led_ok_command)
button_led_ok.pack(sid=LEFT, fill=BOTH, expand=1)
button_led_err  = Button(frame_1_led, state=DISABLED, text='故障', font=("Arial", 30), bd = 4, fg = "red", command=fun_button_led_err_command)
button_led_err.pack(sid=RIGHT, fill=BOTH, expand=1)

frame_1_led.pack(side=LEFT, fill=BOTH, expand=1)

frame_1_mic = Frame(frame_1, bd=20)

lable_mic       = Label(frame_1_mic, text="麦克风", font=("Arial", 30), bg="pink", bd=10)
lable_mic.pack(side=TOP, fill=BOTH, expand=1)

button_mic_ok   = Button(frame_1_mic, state=DISABLED, font=("Arial", 30), bd = 4, fg = "green")
button_mic_ok.pack(sid=LEFT, fill=BOTH, expand=1)
button_mic_err  = Button(frame_1_mic, state=DISABLED, font=("Arial", 30), bd = 4, fg = "red")
button_mic_err.pack(sid=RIGHT, fill=BOTH, expand=1)

frame_1_mic.pack(side=LEFT, fill=BOTH, expand=1)

frame_1_speaker = Frame(frame_1, bd=20)

lable_speaker   = Label(frame_1_speaker, text="扬声器", font=("Arial", 30), bg="pink", bd=10)
lable_speaker.pack(side=TOP, fill=BOTH, expand=1)

button_speaker_ok   = Button(frame_1_speaker, state=DISABLED, text='正常', font=("Arial", 30), bd = 4, fg = "green", command=fun_button_speaker_ok_command)
button_speaker_err  = Button(frame_1_speaker, state=DISABLED, text='故障', font=("Arial", 30), bd = 4, fg = "red", command=fun_button_speaker_err_command)

button_speaker_ok.pack(side=LEFT, fill=BOTH, expand=1)
button_speaker_err.pack(side=RIGHT, fill=BOTH, expand=1)

frame_1_speaker.pack(side=LEFT, fill=BOTH, expand=1)

frame_1.pack(fill=BOTH, expand=1)



frame_2 = Frame(root)

button_test      = Button(frame_2, textvariable=varstr_button_test_text, font=("Arial", 40), bd = 4, fg = "blue", command=fun_button_test_command)
button_save      = Button(frame_2, text='保存', font=("Arial", 40), bd = 4, fg = "orange", command=fun_button_save_command, state=DISABLED)
button_save.pack(sid=LEFT, fill=BOTH, expand=1)
button_test.pack(sid=RIGHT, fill=BOTH, expand=1)

frame_2.pack(fill=BOTH, expand=1)



frame_3 = Frame(root)


text_log = Text(frame_3, font=("Arial", 20), bd=4, height=10, width=30, state=DISABLED)
text_log.pack(side=LEFT, fill=BOTH, expand=1)
fun_refresh_text_and_appand_test_log_file(text_log, "-[提示]:点击<开始测试>按键进行测试，然后点击<正常>/<故障>按键输入测试结果，最后点击<保存>按键保存测试结果。\n")

text_serial = Text(frame_3, font=("Arial", 10), bd=4, height=10, state=DISABLED)
text_serial.pack(side=LEFT, fill=BOTH, expand=1)

frame_3.pack(fill=BOTH, expand=1)

frame_4 = Frame(root)

button_exit = Button(frame_4, text="退出", font=("Arial", 20), bd = 4, fg = "black", command=fun_button_exit_command)
button_exit.pack(side=LEFT, fill=BOTH, expand=1)


frame_4.pack()


root.mainloop()                 # 进入消息循环

