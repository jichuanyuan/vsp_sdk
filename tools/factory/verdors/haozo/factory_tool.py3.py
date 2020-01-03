#!/usr/bin/env python
# coding=utf-8


#Voice Signal Preprocess
#Copyright (C) 2001-2019 NationalChip Co., Ltd
#ALL RIGHTS RESERVED!
#
#Factory_Mode_Instructions.txt: Factory Mode Instructions
#
#

import serial
from serial.tools import list_ports
from  tkinter import *
import time, threading
import os
import datetime


#print(time.strftime('%Y-%m-%d %H:%M:%S',time.localtime(time.time())))

serial_port = ""
serial_raet = 115200

int_wait_for_serial_ready = 5

#保存测试状态与测试结果
dict_global_flags = {
        "testing_flag":False, \
                "auto_testing_flag":False, \
                "all_finish_flag":False, \
                "mic_test_flag":False, \
                "mic_test_result":False, \
                "speaker_test_flag":False, \
                "speaker_test_result":False, \
                "led_test_flag":False, \
                "led_test_result":False, \
                "bluetooth_test_flag":False, \
                "bluetooth_test_result":False, \
                "FM_test_flag":False, \
                "FM_test_result":False, \
                "uart_test_flag":False, \
                "uart_test_result":False}


#需要关注的测试状态
list_global_detect_keys = ["mic_test_flag", \
        "speaker_test_flag", \
        "led_test_flag", \
        "bluetooth_test_flag", \
        "uart_test_flag",\
        "FM_test_flag"]


#需要关注的测试结果
list_global_result_keys = [ "mic_test_result",\
        "speaker_test_result", \
        "led_test_result", \
        "bluetooth_test_result", \
        "FM_test_result", \
        "uart_test_result"]

dict_global_report = {}

dict_serial_config = {}

str_output_file_serial_log = "output/" + time.strftime('%Y-%m-%d %H-%M-%S',time.localtime(time.time())) + "-serial_log.txt"     #根据当前时间生成串口log文件路径
str_output_file_test_log = "output/" + time.strftime('%Y-%m-%d %H-%M-%S',time.localtime(time.time())) + "-test_log.txt"         #根据当前时间生成测试log文件路径
str_output_file_test_report = "output/" + time.strftime('%Y-%m-%d %H-%M-%S',time.localtime(time.time())) + "-test_report.txt"   #根据当前时间生成测试结果文件路径

int_test_timeout= 25                            #单位秒
time_test_start = datetime.datetime.now()

str_test_cmd = "1234"

str_mic_test_over           = "Mic Test Result"     #mic测试完成后串口返回的标志字符串
str_mic_test_result_pass    = "Mic Pass"            #mic测试通过时串口在同一行返回的标志字符串

str_uart_test_over           = "Uart Test Result"     #uart测试完成后串口返回的标志字符串
str_uart_test_result_pass    = "Uart Pass"            #uart测试通过时串口在同一行返回的标志字符串

def fun_append_test_log_file(file_name, data):
    with open(file_name, 'ab') as file_handle:
        file_handle.write(data.encode())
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
    text['state'] = "normal"
    text.insert('end', str_text)
    text.see(END)
    text['state'] = "disabled"

def fun_refresh_text_and_append_test_log_file(text, str_text):  #将字符串前加上时间戳，然后显示到text组件中、追加到测试log文件
    global str_output_file_test_log
    str_time = time.strftime('%Y-%m-%d %H:%M:%S',time.localtime(time.time()))
    str_tmp =  str_time + str_text
    fun_refresh_text(text_log, str_tmp)
    fun_append_test_log_file(str_output_file_test_log, str_tmp)

def fun_test_mic(text):             #解析字符串返回mic测试结果
    if text.find(str_mic_test_result_pass) != -1:     #当字符串中包含str_mic_test_result_pass字符串时认为mic测试通过
        return True
    else:
        return False

def fun_test_uart(text):             #解析字符串返回uart测试结果
    if text.find(str_uart_test_result_pass) != -1:     #当字符串中包含str_uart_test_result_pass字符串时认为uart测试通过
        return True
    else:
        return False


def fun_thread_serial():
    global dict_global_flags                    #声明保存flags的全局变量
    global int_test_timeout
    global serial_board
    global time_test_start
    global str_output_file_serial_log                           #声明串口log文件路劲
    flag_time_test_start_need_set = True
    with open(str_output_file_serial_log, 'ab') as file_handle: #打开串口log文件
        while True:                                             #循环读串口
            serial_board.close()
            if dict_global_flags["auto_testing_flag"] == False:
                continue

            list_serial_port = []
            list_serial = list(serial.tools.list_ports.comports())
            for list_serial_sub in list_serial:
                list_serial_port.append(list(list_serial_sub)[0])
            #print( list_serial_port)

            if serial_port in list_serial_port:
                fun_refresh_text_and_append_test_log_file(text_log, "-[提示]:找到串口，延时"+ str(int_wait_for_serial_ready) +"秒以确保串口准备完成,请等待。\n")   #将字符串前加上时间戳，然后显示到text组件中、追加到测试log文件
                time.sleep(int_wait_for_serial_ready)
            else:
                fun_refresh_text_and_append_test_log_file(text_log, "-[提示]:串口"+ str(serial_port) +"未找到，1秒后自动重新尝试寻找。\n")   #将字符串前加上时间戳，然后显示到text组件中、追加到测试log文件
                time.sleep(1)
                continue

            list_serial_port = []
            list_serial = list(serial.tools.list_ports.comports())
            for list_serial_sub in list_serial:
                list_serial_port.append(list(list_serial_sub)[0])
            #print (list_serial_port)

            if serial_port in list_serial_port:
                serial_board = serial.Serial(serial_port, serial_raet)
                serial_board.flushInput()
                serial_board.write(str_test_cmd.encode())                                   #串口输出命令给被测机器，让被测机器开始测试程序
                fun_refresh_text_and_append_test_log_file(text_log, "-[提示]:测试开始，请注意观察并点击<正常>或<故障>输入测试结果。\n")
                fun_refresh_text_and_append_test_log_file(text_log, "\n\n-[提示]:上方所有测试项全部显示为红色或绿色时表示测试完成。\n没有<正常>/<故障>按键的项目为自动测试项，会自动生成测试结果，其他项目需手动点击输入结果\n如果自动测试项太长时间没有输出结果，建议检查与待测机器的连接。\n")



                while dict_global_flags["auto_testing_flag"] == True: #等待测试完成
                    str_tmp_text = ""
                    list_str_tmp_text = []
                    int_serial_len = serial_board.inWaiting()
                    #print("int_serial_len")
                    #print(int_serial_len)
                    if int_serial_len > 0:

                        b_tmp = serial_board.read(serial_board.inWaiting())
                        str_tmp_text = str(b_tmp) + "\n"
                        list_str_tmp_text.append(str_tmp_text)
                        file_handle.write(str_tmp_text.encode())                 #写入串口log文件
                        file_handle.flush()                             #缓存刷入文件
                        fun_refresh_text(text_serial, str_tmp_text)     #显示到text组件中
                        #print(str_tmp_text)

                    #print("waiting!!!!!!")

                    for _str_tmp_text in list_str_tmp_text:

                        if dict_global_flags["auto_testing_flag"] == True and flag_time_test_start_need_set == True:
                            time_test_start = datetime.datetime.now()
                            flag_time_test_start_need_set = False

                        if _str_tmp_text.find(str_mic_test_over) != -1 and dict_global_flags["mic_test_flag"] == False:      #当串口读到的数据包含"Test_Result"字符串，并且全局变量显示mic测试为完成
                            if fun_test_mic(_str_tmp_text) == True:                                                      #解析串口读到的数据并返回mic测试结果
                                dict_global_flags["mic_test_result"] = True                                             #在全局变量中修改测试结果为通过
                                lock_thread_file.acquire()                                                              #启用保护文件操作的线程锁
                                try:
                                    fun_refresh_text_and_append_test_log_file(text_log, "-[自动更新]:麦克风正常。\n")   #将字符串前加上时间戳，然后显示到text组件中、追加到测试log文件
                                finally:
                                    lock_thread_file.release()                                                          #释放保护文件操作的线程锁

                                lock_thread_lable.acquire()         #启用保护lable操作的线程锁
                                try:
                                    lable_mic['bg'] = 'green'       #将mic对应的lable底色改为绿色，表示通过
                                finally:
                                    lock_thread_lable.release()     #释放保护lable操作的线程锁
                            else:
                                lock_thread_file.acquire()                                                              #启用保护文件操作的线程锁
                                try:
                                    fun_refresh_text_and_append_test_log_file(text_log, "-[自动更新]:麦克风故障。\n")   #将字符串前加上时间戳，然后显示到text组件中、追加到测试log文件
                                finally:
                                    lock_thread_file.release()                                                          #释放保护文件操作的线程锁

                                lock_thread_lable.acquire()         #启用保护lable操作的线程锁
                                try:
                                    lable_mic['bg'] = 'red'         #将mic对应的lable底色改为绿色，表示通过
                                finally:
                                    lock_thread_lable.release()     #释放保护lable操作的线程锁

                            dict_global_flags["mic_test_flag"] = True                                                   #在全局变量中修改mic测试状态为完成

                        if _str_tmp_text.find(str_uart_test_over) != -1 and dict_global_flags["uart_test_flag"] == False:      #当串口读到的这一行数据包含"Test_Result"字符串，并且全局变量显示uart测试为完成
                            if fun_test_uart(_str_tmp_text) == True:                                                      #解析串口读到的这一行数据并返回uart测试结果
                                dict_global_flags["uart_test_result"] = True                                             #在全局变量中修改测试结果为通过
                                lock_thread_file.acquire()                                                              #启用保护文件操作的线程锁
                                try:
                                    fun_refresh_text_and_append_test_log_file(text_log, "-[自动更新]:串口正常。\n")   #将字符串前加上时间戳，然后显示到text组件中、追加到测试log文件
                                finally:
                                    lock_thread_file.release()                                                          #释放保护文件操作的线程锁

                                lock_thread_lable.acquire()         #启用保护lable操作的线程锁
                                try:
                                    lable_uart['bg'] = 'green'       #将uart对应的lable底色改为绿色，表示通过
                                finally:
                                    lock_thread_lable.release()     #释放保护lable操作的线程锁
                            else:
                                lock_thread_file.acquire()                                                              #启用保护文件操作的线程锁
                                try:
                                    fun_refresh_text_and_append_test_log_file(text_log, "-[自动更新]:串口故障。\n")   #将字符串前加上时间戳，然后显示到text组件中、追加到测试log文件
                                finally:
                                    lock_thread_file.release()                                                          #释放保护文件操作的线程锁

                                lock_thread_lable.acquire()         #启用保护lable操作的线程锁
                                try:
                                    lable_uart['bg'] = 'red'         #将uart对应的lable底色改为绿色，表示通过
                                finally:
                                    lock_thread_lable.release()     #释放保护lable操作的线程锁

                            dict_global_flags["uart_test_flag"] = True                                                  #在全局变量中修改uart测试状态为完成

                        if dict_global_flags["mic_test_flag"] == True and dict_global_flags["uart_test_flag"] == True:
                            flag_time_test_start_need_set = True

                         #测试开始超过int_test_timeout秒，认为超时
                        if dict_global_flags["auto_testing_flag"] == True and (datetime.datetime.now() - time_test_start).seconds > int_test_timeout:
                            fun_refresh_text_and_append_test_log_file(text_log, "-[自动更新]:" + str(int_test_timeout) +"秒超时,自动测试项已停止等待测试结果。\n \
                                    ！！！！！！！！！！！！\n \
                                    建议检查与被测机器的连接\n \
                                    ！！！！！！！！！！！！\n")   #将字符串前加上时间戳，然后显示到text组件中、追加到测试log文件
                            dict_global_flags["mic_test_flag"] = True                                                   #在全局变量中修改mic测试状态为完成
                            dict_global_flags["uart_test_flag"] = True                                                  #在全局变量中修改uart测试状态为完成
                            flag_time_test_start_need_set = True

                        if dict_global_flags["mic_test_flag"] == True and dict_global_flags["uart_test_flag"] == True:
                            dict_global_flags["auto_testing_flag"] = False
                            serial_board.flushInput()
                            break
                        if dict_global_flags["auto_testing_flag"] == False:
                            flag_time_test_start_need_set = True
            else:
                fun_refresh_text_and_append_test_log_file(text_log, "-[提示]:复查串口未找到，请检查与被测机器的连接,并重新测试。\n")
                dict_global_flags["auto_testing_flag"] = False
                continue







def fun_button_speaker_ok_command():
    lable_speaker['bg'] = 'green'
    str_time = time.strftime('%Y-%m-%d %H:%M:%S',time.localtime(time.time()))
    fun_refresh_text_and_append_test_log_file(text_log, "-[手动更新]:扬声器正常。\n")                               #将字符串前加上时间戳，然后显示到text组件中、追加到测试log文件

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
    fun_refresh_text_and_append_test_log_file(text_log, "-[手动更新]:扬声器故障。\n")                               #将字符串前加上时间戳，然后显示到text组件中、追加到测试log文件

    lock_thread_serial.acquire()
    try:
        global dict_global_flags
        dict_global_flags["speaker_test_flag"] = True
        dict_global_flags["speaker_test_result"] = False
    finally:
        lock_thread_serial.release()

def fun_button_FM_ok_command():
    lable_FM['bg'] = 'green'
    str_time = time.strftime('%Y-%m-%d %H:%M:%S',time.localtime(time.time()))
    fun_refresh_text_and_append_test_log_file(text_log, "-[手动更新]:FM正常。\n")                               #将字符串前加上时间戳，然后显示到text组件中、追加到测试log文件

    lock_thread_serial.acquire()
    try:
        global dict_global_flags
        dict_global_flags["FM_test_flag"] = True
        dict_global_flags["FM_test_result"] = True
    finally:
        lock_thread_serial.release()

def fun_button_FM_err_command():
    lable_FM['bg'] = 'red'
    str_time = time.strftime('%Y-%m-%d %H:%M:%S',time.localtime(time.time()))
    fun_refresh_text_and_append_test_log_file(text_log, "-[手动更新]:FM故障。\n")                               #将字符串前加上时间戳，然后显示到text组件中、追加到测试log文件

    lock_thread_serial.acquire()
    try:
        global dict_global_flags
        dict_global_flags["FM_test_flag"] = True
        dict_global_flags["FM_test_result"] = False
    finally:
        lock_thread_serial.release()

def fun_button_led_ok_command():                                #当led测试通过时将lable_led背景设为绿色
    lable_led['bg'] = 'green'
    fun_refresh_text_and_append_test_log_file(text_log, "-[手动更新]:LED正常。\n")                                  #将字符串前加上时间戳，然后显示到text组件中、追加到测试log文件

    lock_thread_serial.acquire()                                #启用保护串口操作的线程锁
    try:
        global dict_global_flags
        dict_global_flags["led_test_flag"] = True               #在全局变量中修改led测试状态为完成
        dict_global_flags["led_test_result"] = True             #在全局变量中修改led测试结果为通过
    finally:
        lock_thread_serial.release()                            #释放保护串口操作的线程锁

def fun_button_led_err_command():                                #当led测试通过时将lable_led背景设为红色
    lable_led['bg'] = 'red'
    fun_refresh_text_and_append_test_log_file(text_log, "-[手动更新]:LED故障。\n")                                  #将字符串前加上时间戳，然后显示到text组件中、追加到测试log文件

    lock_thread_serial.acquire()
    try:
        global dict_global_flags
        dict_global_flags["led_test_flag"] = True
        dict_global_flags["led_test_result"] = False
    finally:
        lock_thread_serial.release()

def fun_button_bluetooth_ok_command():                                #当bluetooth测试通过时将lable_bluetooth背景设为绿色
    lable_bluetooth['bg'] = 'green'
    fun_refresh_text_and_append_test_log_file(text_log, "-[手动更新]:蓝牙正常。\n")                                  #将字符串前加上时间戳，然后显示到text组件中、追加到测试log文件

    lock_thread_serial.acquire()                                #启用保护串口操作的线程锁
    try:
        global dict_global_flags
        dict_global_flags["bluetooth_test_flag"] = True               #在全局变量中修改bluetooth测试状态为完成
        dict_global_flags["bluetooth_test_result"] = True             #在全局变量中修改bluetooth测试结果为通过
    finally:
        lock_thread_serial.release()                            #释放保护串口操作的线程锁

def fun_button_bluetooth_err_command():                                #当bluetooth测试通过时将lable_bluetooth背景设为红色
    lable_bluetooth['bg'] = 'red'
    fun_refresh_text_and_append_test_log_file(text_log, "-[手动更新]:蓝牙故障。\n")                                  #将字符串前加上时间戳，然后显示到text组件中、追加到测试log文件

    lock_thread_serial.acquire()
    try:
        global dict_global_flags
        dict_global_flags["bluetooth_test_flag"] = True
        dict_global_flags["bluetooth_test_result"] = False
    finally:
        lock_thread_serial.release()




def fun_button_test_command():                                  #点击测试按键后进行测试工作，并将说明改为重新测试以便测试出错时重新测试
    varstr_button_test_text.set('重新测试')
    lable_led['bg'] = 'pink'                                    #将led的lable设为粉色表示测试未完成
    lable_speaker['bg'] = 'pink'                                #将扬声器的lable设为粉色表示测试未完成
    lable_FM['bg'] = 'pink'                                #将FM的lable设为粉色表示测试未完成
    lable_bluetooth['bg'] = 'pink'                                #将蓝牙的lable设为粉色表示测试未完成
    lock_thread_lable.acquire()                                 #启用保护lable操作的线程锁
    try:
        lable_mic['bg'] = 'pink'                                #将mic的lable设为粉色表示测试未完成
        lable_uart['bg'] = 'pink'                                #将mic的lable设为粉色表示测试未完成
    finally:
        lock_thread_lable.release()                             #释放保护lable操作的线程锁

    lock_thread_serial.acquire()                                #启用保护lable操作的线程锁
    try:
        global dict_global_flags
        for key in dict_global_flags.keys():                    #修改记录测试状态全局变量为初始值
            dict_global_flags[key] = False
    finally:
        lock_thread_serial.release()                            #释放保护lable操作的线程锁

    button_led_ok['state'] = "normal"                           #使能按键
    button_led_err['state'] = "normal"
    button_speaker_ok['state'] = "normal"
    button_speaker_err['state'] = "normal"
    button_bluetooth_ok['state'] = "normal"                           #使能按键
    button_bluetooth_err['state'] = "normal"
    button_FM_ok['state'] = "normal"
    button_FM_err['state'] = "normal"
    button_save['state'] = "normal"

    dict_global_flags["testing_flag"] = True
    dict_global_flags["auto_testing_flag"] = True
    fun_refresh_text_and_append_test_log_file(text_log, "-[提示]:准备测试，开始寻找串口。如果超过10秒，请检查与被测机器的连接，或重启本软件。\n")

def fun_button_save_command():                                  #当测试完成后，点击保存，保存相应信息，还原相应变量以待后续测试工作
    fun_detect_test_progress()                                  #检查测试工作是否已全部完成，如果全部完成，在全局变量中修改相应标志量
    lock_thread_serial.acquire()
    try:
        global dict_global_flags
        if dict_global_flags["all_finish_flag"]:                #如果测试工作已全部完成
            fun_refresh_text_and_append_test_log_file(text_log, "-[提示]:测试结果已保存。\n")                       #将字符串前加上时间戳，然后显示到text组件中、追加到测试log文件
            dict_global_flags["testing_flag"] = False
            dict_global_flags["auto_testing_flag"] = False
            for key in list_global_result_keys:
                dict_global_report[key] = dict_global_flags[key]                                                    #将全局变量中保存的结果挑出来单独保存
            with open(str_output_file_test_report, 'ab') as file_handle:                                            #将单独保存的测试结果追加到输出文件中
                file_handle.write(str(dict_global_report).encode())
                file_handle.flush()

            button_led_ok['state'] = "disabled"                 #禁用按键，直到下次测试开始
            button_led_err['state'] = "disabled"
            button_speaker_ok['state'] = "disabled"
            button_speaker_err['state'] = "disabled"
            button_bluetooth_ok['state'] = "disabled"                 #禁用按键，直到下次测试开始
            button_bluetooth_err['state'] = "disabled"
            button_FM_ok['state'] = "disabled"
            button_FM_err['state'] = "disabled"
            button_save['state'] = "disabled"

            varstr_button_test_text.set('开始测试')             #测试完成并保存结果后，修改测试按键的说明为"开始测试"
            lable_led['bg'] = 'pink'                            #将lable设为粉色表示测试未完成
            lable_mic['bg'] = 'pink'
            lable_uart['bg'] = 'pink'
            lable_speaker['bg'] = 'pink'
            lable_bluetooth['bg'] = 'pink'                            #将lable设为粉色表示测试未完成
            lable_FM['bg'] = 'pink'                            #将lable设为粉色表示测试未完成

        else:
            fun_refresh_text_and_append_test_log_file(text_log, "-[提示]:测试尚未完成，如需重新测试请点击<重新测试>按键，请注意观察并点击<正常>或<故障>输入测试结果。如果自动测试长时间没有完成请检查与被测机器的链接，或尝试重启本软件。\n")
            fun_refresh_text_and_append_test_log_file(text_log, "-[提示]:上方所有测试项全部显示为红色或绿色时表示测试完成。\n没有<正常>/<故障>按键的项目为自动测试项，会自动生成测试结果，其他项目需手动点击输入结果\n如果自动测试项太长时间没有输出结果，建议检查与待测机器的连接。\n")

    finally:
        lock_thread_serial.release()

def fun_button_exit_command():
    root.destroy()

def fun_button_set_serial():
    dict_serial_config["serial_port"] = str(text_set_serial_port.get(0.0, "end").lstrip().strip('\n'))
    dict_serial_config["serial_raet"] = str(text_set_serial_raet.get(0.0, "end").lstrip().strip('\n'))
    root.destroy()

def fun_button_reset_serial():
    global serial_port
    global serial_raet
    serial_port = str(text_reset_serial_port.get(0.0, "end").lstrip().strip('\n'))
    serial_raet = str(text_reset_serial_raet.get(0.0, "end").lstrip().strip('\n'))
    fun_refresh_text_and_append_test_log_file(text_log, "-[提示]:串口已重设，串口号：" + str(serial_port) + ",波特率：" + str(serial_raet) + "。\n")

#######################################################################################################
if os.path.exists("output") == False:
    os.mkdir("output")

root = Tk()                                     # 创建窗口对象
root.title(">>> Factory tool <<<")              #设置窗口标题
root.attributes('-fullscreen', True)            #设置窗口属性为全屏
frame_1 = Frame(root)                           #设置容器frame_1

button_set_serial = Button(frame_1, text="确定", font=("Arial", 20), bd = 4, fg = "black", command=fun_button_set_serial)   #设置确定按键，点击后读取并设置输入的串口参数
button_set_serial.pack(side=LEFT, expand=1)                                                                                 #显示确定按键

frame_1.pack(fill=BOTH, expand=1)               #显示容器frame_1

frame_2 = Frame(root)                           #设置容器frame_2

lable_set_serial_port = Label(frame_2, text='设置串口号:', font=("Arial", 30), bg='pink', bd=10)    #设置lable用于说明text组件用途
lable_set_serial_port.pack(side=LEFT, fill=BOTH, expand=1)                                          #显示此liable

text_set_serial_port = Text(frame_2, font=("Arial", 20), bd=4, height=1)                            #设置text组件用于输入串口号
#text_set_serial_port.insert(END, '/dev/ttyACM0')                                                   #设置此text组件中默认串口号为/dev/ttyACM0
text_set_serial_port.insert(END, 'COM10')                                                           #设置此text组件中默认串口号为COM10
text_set_serial_port.pack(side=LEFT, fill=BOTH, expand=1)                                           #显示此text

frame_2.pack(expand=1)                          #显示容器frame_2

frame_3 = Frame(root)                           #设置容器frame_3

lable_set_serial_raet = Label(frame_3, text='设置波特率:', font=("Arial", 30), bg='pink', bd=10)    #设置lable用于说明text组件用途
lable_set_serial_raet.pack(side=LEFT, fill=BOTH, expand=1)                                          #显示此liable

text_set_serial_raet = Text(frame_3, font=("Arial", 20), bd=4, height=1)                            #设置text组件用于输入串口波特率
text_set_serial_raet.insert(END, '115200')                                                          #设置此text组件中默认串口波特率为115200
text_set_serial_raet.pack(side=LEFT, fill=BOTH, expand=1)                                           #显示此text

frame_3.pack(expand=1)                          #显示容器frame_3
root.mainloop()                                 # 窗口进入消息循环

#根据初始窗口配置的串口号和波特率打开串口
serial_port = dict_serial_config["serial_port"]
serial_raet = dict_serial_config["serial_raet"]
serial_board = serial.Serial(serial_port, serial_raet)
#serial_board = serial.Serial("COM3", 115200)

thread_serial = threading.Thread(group=None, target=fun_thread_serial, name='SerialThread')         #新建SerialThread线程，用于接收并处理串口数据
thread_serial.setDaemon(True)                                                                       #设为守护进程
lock_thread_serial = threading.Lock()                                                               #初始化用于保护串口操作的线程锁
lock_thread_file = threading.Lock()                                                                 #初始化用于保护文件操作的线程锁
lock_thread_lable = threading.Lock()                                                                #初始化用于保护lable操作的线程锁



root = Tk()                                     # 创建窗口对象
root.title(">>> Factory tool <<<")              #设置窗口标题
root.attributes('-fullscreen', True)            #设置窗口属性为全屏
#root.overrideredirect(True)

varstr_text_log_text = StringVar()
varstr_text_log_text.set('测试信息:\n')
varstr_button_test_text = StringVar()
varstr_button_test_text.set('开始测试')



frame_1 = Frame(root)                           #创建容器frame_1


frame_1_mic = Frame(frame_1, bd=20)             #在容器frame_1中创建容器frame_1_mic

lable_mic       = Label(frame_1_mic, text="麦克风", font=("Arial", 20), bg="pink", bd=10)           #设置lable组件用于提示mic相关信息
lable_mic.pack(side=TOP, fill=BOTH, expand=1)                                                       #显示此lable

#设置按键组件用于确认mic测试通过，目前mic测试是自动完成的，不可点击
button_mic_ok   = Button(frame_1_mic, state=DISABLED, font=("Arial", 20), bd = 4, fg = "green")
button_mic_ok.pack(sid=LEFT, fill=BOTH, expand=1)                                                   #显示此按键
#设置按键组件用于确认mic测试失败，目前mic测试是自动完成的，不可点击
button_mic_err  = Button(frame_1_mic, state=DISABLED, font=("Arial", 20), bd = 4, fg = "red")
button_mic_err.pack(sid=RIGHT, fill=BOTH, expand=1)                                                 #显示此按键

frame_1_mic.pack(side=LEFT, fill=BOTH, expand=1)#显示容器frame_1_mic

frame_1_uart = Frame(frame_1, bd=20)             #在容器frame_1中创建容器frame_1_uart

lable_uart       = Label(frame_1_uart, text="串口", font=("Arial", 20), bg="pink", bd=10)           #设置lable组件用于提示uart相关信息
lable_uart.pack(side=TOP, fill=BOTH, expand=1)                                                       #显示此lable

#设置按键组件用于确认uart测试通过，目前uart测试是自动完成的，不可点击
button_uart_ok   = Button(frame_1_uart, state=DISABLED, font=("Arial", 20), bd = 4, fg = "green")
button_uart_ok.pack(sid=LEFT, fill=BOTH, expand=1)                                                   #显示此按键
#设置按键组件用于确认uart测试失败，目前uart测试是自动完成的，不可点击
button_uart_err  = Button(frame_1_uart, state=DISABLED, font=("Arial", 20), bd = 4, fg = "red")
button_uart_err.pack(sid=RIGHT, fill=BOTH, expand=1)                                                 #显示此按键

frame_1_uart.pack(side=LEFT, fill=BOTH, expand=1)#显示容器frame_1_uart

frame_1_speaker = Frame(frame_1, bd=20)         #在容器frame_1中创建容器frame_1_led

lable_speaker   = Label(frame_1_speaker, text="扬声器", font=("Arial", 20), bg="pink", bd=10)       #设置lable组件用于提示扬声器相关信息
lable_speaker.pack(side=TOP, fill=BOTH, expand=1)                                                   #显示此lable

#设置按键组件用于确认扬声器测试通过，点击后调用fun_button_speaker_ok_command
button_speaker_ok   = Button(frame_1_speaker, state=DISABLED, text='正常', font=("Arial", 20), bd = 4, fg = "green", command=fun_button_speaker_ok_command)
button_speaker_ok.pack(side=LEFT, fill=BOTH, expand=1)                                              #显示此按键
#设置按键组件用于确认扬声器测试通过，点击后调用fun_button_speaker_err_command
button_speaker_err  = Button(frame_1_speaker, state=DISABLED, text='故障', font=("Arial", 20), bd = 4, fg = "red", command=fun_button_speaker_err_command)
button_speaker_err.pack(side=RIGHT, fill=BOTH, expand=1)                                            #显示此按键

frame_1_speaker.pack(side=LEFT, fill=BOTH, expand=1)                                                #显示容器frame_1_speaker


frame_1_FM = Frame(frame_1, bd=20)         #在容器frame_1中创建容器frame_1_led

lable_FM   = Label(frame_1_FM, text="FM", font=("Arial", 20), bg="pink", bd=10)       #设置lable组件用于提示FM相关信息
lable_FM.pack(side=TOP, fill=BOTH, expand=1)                                                   #显示此lable

#设置按键组件用于确认FM测试通过，点击后调用fun_button_FM_ok_command
button_FM_ok   = Button(frame_1_FM, state=DISABLED, text='正常', font=("Arial", 20), bd = 4, fg = "green", command=fun_button_FM_ok_command)
button_FM_ok.pack(side=LEFT, fill=BOTH, expand=1)                                              #显示此按键
#设置按键组件用于确认FM测试通过，点击后调用fun_button_FM_err_command
button_FM_err  = Button(frame_1_FM, state=DISABLED, text='故障', font=("Arial", 20), bd = 4, fg = "red", command=fun_button_FM_err_command)
button_FM_err.pack(side=RIGHT, fill=BOTH, expand=1)                                            #显示此按键

frame_1_FM.pack(side=LEFT, fill=BOTH, expand=1)                                                #显示容器frame_1_FM

frame_1_led = Frame(frame_1, bd=20)             #在容器frame_1中创建容器frame_1_led

lable_led       = Label(frame_1_led, text='LED灯', font=("Arial", 20), bg='pink', bd=10)            #设置lable组件用于提示led相关信息
lable_led.pack(side=TOP, fill=BOTH, expand=1)                                                       #显示此lable

#设置按键组件用于确认led测试通过，点击后调用fun_button_led_ok_command
button_led_ok   = Button(frame_1_led, state=DISABLED, text='正常', font=("Arial", 20), bd = 4, fg = "green", command=fun_button_led_ok_command)
button_led_ok.pack(sid=LEFT, fill=BOTH, expand=1)                                                   #显示此按键
#设置按键组件用于确认led测试失败，点击后调用fun_button_led_err_command
button_led_err  = Button(frame_1_led, state=DISABLED, text='故障', font=("Arial", 20), bd = 4, fg = "red", command=fun_button_led_err_command)
button_led_err.pack(sid=RIGHT, fill=BOTH, expand=1)                                                 #显示此按键

frame_1_led.pack(side=LEFT, fill=BOTH, expand=1)#显示容器frame_1_led

frame_1_bluetooth = Frame(frame_1, bd=20)             #在容器frame_1中创建容器frame_1_bluetooth

lable_bluetooth       = Label(frame_1_bluetooth, text='蓝牙', font=("Arial", 20), bg='pink', bd=10)            #设置lable组件用于提示bluetooth相关信息
lable_bluetooth.pack(side=TOP, fill=BOTH, expand=1)                                                       #显示此lable

#设置按键组件用于确认bluetooth测试通过，点击后调用fun_button_bluetooth_ok_command
button_bluetooth_ok   = Button(frame_1_bluetooth, state=DISABLED, text='正常', font=("Arial", 20), bd = 4, fg = "green", command=fun_button_bluetooth_ok_command)
button_bluetooth_ok.pack(sid=LEFT, fill=BOTH, expand=1)                                                   #显示此按键
#设置按键组件用于确认bluetooth测试失败，点击后调用fun_button_bluetooth_err_command
button_bluetooth_err  = Button(frame_1_bluetooth, state=DISABLED, text='故障', font=("Arial", 20), bd = 4, fg = "red", command=fun_button_bluetooth_err_command)
button_bluetooth_err.pack(sid=RIGHT, fill=BOTH, expand=1)                                                 #显示此按键

frame_1_bluetooth.pack(side=LEFT, fill=BOTH, expand=1)#显示容器frame_1_bluetooth


frame_1.pack(fill=BOTH, expand=1)                                                                   #显示容器frame_1



frame_2 = Frame(root)                           #创建容器frame_2

#设置按键组件用于开始测试、重新测试，点击后调用fun_button_test_command
button_test      = Button(frame_2, textvariable=varstr_button_test_text, font=("Arial", 40), bd = 4, fg = "blue", command=fun_button_test_command)
button_test.pack(sid=RIGHT, fill=BOTH, expand=1)                                                    #显示此按键
#设置按键组件用于保存测试结果，点击后调用fun_button_save_command
button_save      = Button(frame_2, text='保存', font=("Arial", 40), bd = 4, fg = "orange", command=fun_button_save_command, state=DISABLED)
button_save.pack(sid=LEFT, fill=BOTH, expand=1)                                                     #显示此按键

frame_2.pack(fill=BOTH, expand=1)               #显示容器frame_2



frame_3 = Frame(root)                           #创建容器frame_3

#创建text组件用于显示测试信息
text_log = Text(frame_3, font=("Arial", 20), bd=4, height=10, width=30, state=DISABLED)
text_log.pack(side=LEFT, fill=BOTH, expand=1)                                                       #显示此text
#在此text中显示提示信息
fun_refresh_text_and_append_test_log_file(text_log, "-[提示]:点击<开始测试>按键进行测试，然后点击<正常>/<故障>按键输入测试结果，最后点击<保存>按键保存测试结果。\n")

#创建text组件用于显示串口接受到的数据
text_serial = Text(frame_3, font=("Arial", 10), bd=4, height=10, state=DISABLED)
text_serial.pack(side=LEFT, fill=BOTH, expand=1)                                                    #显示此text

frame_3.pack(fill=BOTH, expand=1)               #显示容器frame_3

frame_4 = Frame(root)                           #创建容器frame_4

#设置按键组件用于退出程序，点击后调用fun_button_exit_command
button_reset_serial = Button(frame_4, text="确定重设", font=("Arial", 20), bd = 4, fg = "black", command=fun_button_reset_serial)   #设置确定按键，点击后读取并设置输入的串口参数
button_reset_serial.pack(side=RIGHT, expand=1)                                                                                 #显示确定按键

lable_reset_serial_port = Label(frame_4, text='重设串口号:', font=("Arial", 30), bg='pink', bd=10)    #设置lable用于说明text组件用途
lable_reset_serial_port.pack(side=LEFT, fill=BOTH, expand=1)                                          #显示此liable

text_reset_serial_port = Text(frame_4, font=("Arial", 20), bd=4, height=1, width=30)                            #设置text组件用于输入串口号
#text_reset_serial_port.insert(END, 'COM3')                                                            #设置此text组件中默认串口号为COM3
text_reset_serial_port.insert(END, serial_port)                                                            #设置此text组件中默认串口号为COM3
text_reset_serial_port.pack(side=LEFT, fill=BOTH, expand=1)                                           #显示此text


lable_reset_serial_raet = Label(frame_4, text='重设波特率:', font=("Arial", 30), bg='pink', bd=10)    #设置lable用于说明text组件用途
lable_reset_serial_raet.pack(side=LEFT, fill=BOTH, expand=1)                                          #显示此liable

text_reset_serial_raet = Text(frame_4, font=("Arial", 20), bd=4, height=1)                            #设置text组件用于输入串口波特率
text_reset_serial_raet.insert(END, serial_raet)                                                          #设置此text组件中默认串口波特率为115200
text_reset_serial_raet.pack(side=LEFT, fill=BOTH, expand=1)                                           #显示此text

#frame_4.pack()                                  #显示容器frame_4


frame_5 = Frame(root)                           #创建容器frame_5

button_exit = Button(frame_5, text="退出", font=("Arial", 20), bd = 4, fg = "black", command=fun_button_exit_command)
button_exit.pack(side=BOTTOM, fill=BOTH, expand=1)                                                    #显示此按键

frame_5.pack()                                  #显示容器frame_5


thread_serial.start()                                                                               #启动SerialThread线程

root.mainloop()                 # 窗口进入消息循环

