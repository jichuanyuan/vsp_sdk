#!/usr/bin/env python
# coding=utf-8


# Voice Signal Preprocess
# Copyright (C) 2001-2019 NationalChip Co., Ltd
# ALL RIGHTS RESERVED!
#
# Factory_Mode_Instructions.txt: Factory Mode Instructions
#
#

import serial
from serial.tools import list_ports
from  tkinter import *
import time, threading
import os
import datetime
import pygame
import winreg
import tkinter.messagebox
import re
import configparser

serial_port = ""
serial_raet = 115200
int_wait_for_serial_ready = 5
global g_enter_factory_cmd

dict_global_flags = {
                "testing_flag": False,
                "auto_testing_flag": False,
                "all_finish_flag": False,
                "mic_test_flag": False,
                "mic_test_result": False,
                "speaker_test_flag": False,
                "speaker_test_result": False,
                "led_test_flag": False,
                "led_test_result": False,
                "bluetooth_test_flag": False,
                "bluetooth_test_result": False,
                "FM_test_flag": False,
                "FM_test_result": False,
                "uart_test_flag": False,
                "uart_test_result": False}

dict_global_report = {}
dict_serial_config = {}

str_output_file_serial_log = "output/" + time.strftime('%Y-%m-%d %H-%M-%S', time.localtime(time.time())) + "-serial_log.txt"
str_output_file_test_log = "output/" + time.strftime('%Y-%m-%d %H-%M-%S', time.localtime(time.time())) + "-test_log.txt"
str_output_file_test_report = "output/" + time.strftime('%Y-%m-%d %H-%M-%S', time.localtime(time.time())) + "-test_report.txt"

int_test_timeout = 25                            # 单位秒
time_test_start = datetime.datetime.now()

str_test_cmd = "24567"
str_mic_test_over = "Mic Test Result"
str_mic_test_result_pass = "Mic Pass"
str_ref_test_over = "Ref Test Result"
str_ref_test_result_pass = "Ref Pass"
str_uart_test_over = "Uart Test Result"
str_uart_test_result_pass = "Uart Pass"
str_otp_test_over = "OTP Test Result"
str_otp_test_result_pass = "OTP Pass"
str_finish_test_over = "Finish Test Result"
str_finish_test_result_pass = "Finish Pass"
str_fm_test_over = "TX_FREQ Test Result"
str_fm_test_result_pass = "TX_FREQ Pass"
str_ble_test_over = "MAC Test Result"
str_ble_test_result_pass = "MAC Test Result: Pass"

def fun_append_test_log_file(file_name, data):
    with open(file_name, 'ab') as file_handle:
        file_handle.write(data.encode())
        file_handle.flush()

def fun_refresh_text(text, str_text):
    text['state'] = "normal"
    text.insert('end', str_text)
    text.see(END)
    text['state'] = "disabled"

def fun_clear_text(text):
    text['state'] = "normal"
    text.delete(0.0, END)
    text['state'] = "disabled"

def fun_refresh_text_and_append_test_log_file(text, str_text):
    global str_output_file_test_log
    str_time = time.strftime('%Y-%m-%d %H:%M:%S',time.localtime(time.time()))
    str_tmp =  str_time + str_text
    fun_refresh_text(text_log, str_tmp)
    fun_append_test_log_file(str_output_file_test_log, str_tmp)

def fun_test_mic(text):
    if text.find(str_mic_test_result_pass) != -1:
        return True
    else:
        return False

def fun_test_ref(text):
    if text.find(str_ref_test_result_pass) != -1:
        return True
    else:
        return False

def fun_test_uart(text):
    if text.find(str_uart_test_result_pass) != -1:
        return True
    else:
        return False

def fun_test_otp(text):
    if text.find(str_otp_test_result_pass) != -1:
        return True
    else:
        return False

def fun_test_fm(text):
    if text.find(str_fm_test_result_pass) != -1:
        return True
    else:
        return False

def fun_test_ble(text):
    if text.find(str_ble_test_result_pass) != -1:
        return True
    else:
        return False

def fun_test_reset():
    varstr_button_test_text.set('重新测试')
    lable_led['bg'] = 'pink'
    lable_speaker['bg'] = 'pink'
    lable_FM['bg'] = 'pink'
    lable_bluetooth['bg'] = 'pink'
    lable_mic['bg'] = 'pink'
    lable_uart['bg'] = 'pink'
    lable_otp['bg'] = 'pink'
    lable_sn['bg'] = 'pink'
    lable_sn.config(text='SN:')

    global dict_global_flags
    for key in dict_global_flags.keys():
        dict_global_flags[key] = False

    #button_led_ok['state'] = "normal"
    #button_led_err['state'] = "normal"
    #button_speaker_ok['state'] = "normal"
    #button_speaker_err['state'] = "normal"
    #button_bluetooth_ok['state'] = "normal"
    #button_bluetooth_err['state'] = "normal"
    #button_FM_ok['state'] = "normal"
    #button_FM_err['state'] = "normal"
    #button_save['state'] = "normal"

    dict_global_flags["testing_flag"] = False
    dict_global_flags["auto_testing_flag"] = False
    button_test['state'] = "normal"
    button_test_ble['state'] = "normal"

def fun_thread_serial():
    global dict_global_flags
    global int_test_timeout
    global serial_board
    global time_test_start
    global str_output_file_serial_log

    flag_time_test_start_need_set = True
    sn_result = ''
    test_result = ''

    pygame.mixer.init()
    pygame.mixer.music.load("test.wav")

    with open(str_output_file_serial_log, 'ab') as file_handle:
        while True:
            GetSerName()
            try:
                serial_board.close()
            except:
                tkinter.messagebox.showinfo('info','serial_board.close() except')
                continue

            lock_thread_all.acquire()
            pygame.mixer.music.stop()
            sn_result = ''
            test_result = ''

            if dict_global_flags["auto_testing_flag"] == False:
                lock_thread_all.release()
                time.sleep(1)
                continue

            list_serial_port = []
            list_serial = list(serial.tools.list_ports.comports())
            for list_serial_sub in list_serial:
                list_serial_port.append(list(list_serial_sub)[0])

            if serial_port in list_serial_port:
                if g_need_player == '1':
                    pygame.mixer.music.play(-1)
                fun_clear_text(text_log)
                fun_refresh_text_and_append_test_log_file(text_log, "-[提示]:找到串口，延时" + str(int_wait_for_serial_ready) + "秒以确保串口准备完成,请等待。\n")   # 将字符串前加上时间戳，然后显示到text组件中、追加到测试log文件
                time.sleep(int_wait_for_serial_ready)
            else:
                fun_clear_text(text_log)
                fun_refresh_text_and_append_test_log_file(text_log, "-[提示]:串口" + str(serial_port) + "未找到，1秒后自动重新尝试寻找。\n")   # 将字符串前加上时间戳，然后显示到text组件中、追加到测试log文件
                lock_thread_all.release()
                time.sleep(1)
                continue

            # pygame.mixer.music.play(-1)

            list_serial_port = []
            list_serial = list(serial.tools.list_ports.comports())
            for list_serial_sub in list_serial:
                list_serial_port.append(list(list_serial_sub)[0])

            if serial_port in list_serial_port:
                try:
                    #print(str_test_cmd)
                    serial_board = serial.Serial(serial_port, serial_raet)
                    serial_board.flushInput()
                    serial_board.write(str_test_cmd.encode())
                except:
                    fun_refresh_text_and_append_test_log_file(text_log, "-[自动更新]:测试过程串口通讯出现异常，请检查设备后重新测试。\n")
                    fun_test_reset()
                    flag_time_test_start_need_set = True
                    lock_thread_all.release()
                    continue

                fun_clear_text(text_log)
                text_serial['state'] = "normal"
                text_serial.delete(0.0, END)
                text_serial['state'] = "disabled"
                fun_refresh_text_and_append_test_log_file(text_log, "-[提示]:测试开始，请注意观察并点击<正常>或<故障>输入测试结果。\n")
                fun_refresh_text_and_append_test_log_file(text_log, "\n\n-[提示]:上方所有测试项全部显示为红色或绿色时表示测试完成。\n没有<正常>/<故障>按键的项目为自动测试项，会自动生成测试结果，其他项目需手动点击输入结果\n如果自动测试项太长时间没有输出结果，建议检查与待测机器的连接。\n")

                str_tmp_text = ""

                while dict_global_flags["auto_testing_flag"] == True:
                    # str_tmp_text = ""
                    list_str_tmp_text = []
                    try:
                        int_serial_len = serial_board.inWaiting()
                    except:
                        fun_refresh_text_and_append_test_log_file(text_log, "-[自动更新]:测试过程串口通讯出现异常，请检查设备后重新测试。\n")
                        fun_test_reset()
                        flag_time_test_start_need_set = True
                        break

                    if int_serial_len > 0:
                        try:
                            b_tmp = serial_board.read(int_serial_len)
                        except:
                            fun_refresh_text_and_append_test_log_file(text_log, "-[自动更新]:测试过程串口通讯出现异常，请检查设备后重新测试。\n")
                            fun_test_reset()
                            flag_time_test_start_need_set = True
                            break

                        str_tmp_text = str_tmp_text + str(b_tmp)
                        list_str_tmp_text.append(str_tmp_text)
                        #file_handle.write(str_tmp_text.encode())
                        #file_handle.flush()
                        fun_refresh_text(text_serial, b_tmp)

                    for _str_tmp_text in list_str_tmp_text:
                        if dict_global_flags["auto_testing_flag"] == True and flag_time_test_start_need_set == True:
                            time_test_start = datetime.datetime.now()
                            flag_time_test_start_need_set = False

                        if _str_tmp_text.find(str_mic_test_over) != -1:
                            if fun_test_mic(_str_tmp_text) == True:
                                fun_refresh_text_and_append_test_log_file(text_log, "-[自动更新]:麦克风正常。\n")
                                test_result = test_result + ' mic:OK'
                                lable_mic['bg'] = 'green'
                            else:
                                fun_refresh_text_and_append_test_log_file(text_log, "-[自动更新]:麦克风故障。\n")
                                test_result = test_result + ' mic:Fail'
                                lable_mic['bg'] = 'red'

                        if _str_tmp_text.find(str_ref_test_over) != -1:
                            if fun_test_ref(_str_tmp_text) == True:
                                fun_refresh_text_and_append_test_log_file(text_log, "-[自动更新]:参考音正常。\n")
                                test_result = test_result + ' ref:OK'
                                lable_ref['bg'] = 'green'
                            else:
                                fun_refresh_text_and_append_test_log_file(text_log, "-[自动更新]:参考音故障。\n")
                                test_result = test_result + ' ref:Fail'
                                lable_ref['bg'] = 'red'

                        if _str_tmp_text.find(str_uart_test_over) != -1:
                            if fun_test_uart(_str_tmp_text) == True:
                                fun_refresh_text_and_append_test_log_file(text_log, "-[自动更新]:串口正常。\n")
                                test_result = test_result + ' UART:OK'
                                lable_uart['bg'] = 'green'
                            else:
                                fun_refresh_text_and_append_test_log_file(text_log, "-[自动更新]:串口故障。\n")
                                test_result = test_result + ' UART:Fail'
                                lable_uart['bg'] = 'red'

                        if _str_tmp_text.find(str_otp_test_over) != -1:
                            if fun_test_otp(_str_tmp_text) == True:
                                fun_refresh_text_and_append_test_log_file(text_log, "-[自动更新]:OTP正常。\n")
                                test_result = test_result + ' OTP:OK'
                                lable_otp['bg'] = 'green'
                            else:
                                fun_refresh_text_and_append_test_log_file(text_log, "-[自动更新]:OTP故障。\n")
                                test_result = test_result + ' OTP:Fail'
                                lable_otp['bg'] = 'red'

                        if _str_tmp_text.find('PUBLIC ID') != -1:
                            try:
                                num = re.findall('PUBLIC ID: \w{16}',_str_tmp_text)
                                str_temp = num[0].replace('PUBLIC ID: ','')
                                str_temp = 'SN:' + str_temp
                                lable_sn['bg'] = 'green'
                                lable_sn.config(text=str_temp)
                                sn_result = str_temp
                            except:
                                #lable_sn['bg'] = 'red'
                                sn_result = 'SN:0000000000000000'
                                pass

                        if _str_tmp_text.find(str_fm_test_over) != -1:
                            if fun_test_fm(_str_tmp_text) == True:
                                fun_refresh_text_and_append_test_log_file(text_log, "-[自动更新]:fm freq切换正常。\n")
                                test_result = test_result + ' fm freq:OK'
                                lable_FM['bg'] = 'green'
                            else:
                                fun_refresh_text_and_append_test_log_file(text_log, "-[自动更新]:fm freq切换故障。\n")
                                test_result = test_result + ' fm freq:Fail'
                                lable_FM['bg'] = 'red'

                        if _str_tmp_text.find(str_ble_test_over) != -1:
                            dict_global_flags['all_finish_flag'] = True
                            if fun_test_ble(_str_tmp_text) == True:
                                fun_refresh_text_and_append_test_log_file(text_log, "-[自动更新]:ble回连mac切换正常。\n")
                                test_result = test_result + ' ble mac:OK'
                                lable_bluetooth['bg'] = 'green'
                            else:
                                fun_refresh_text_and_append_test_log_file(text_log, "-[自动更新]:ble回连mac切换故障。\n")
                                test_result = test_result + ' ble mac:Fail'
                                lable_bluetooth['bg'] = 'red'
                        
                        if _str_tmp_text.find(str_finish_test_over) != -1:
                            fun_refresh_text_and_append_test_log_file(text_log, "-[自动更新]:测试全部完成。\n")
                            dict_global_flags['all_finish_flag'] = True
                            test_result = sn_result + '  ' + test_result + '\r\n'
                            fun_append_test_log_file(str_output_file_test_report, test_result)

                        if dict_global_flags["auto_testing_flag"] == True and (datetime.datetime.now() - time_test_start).seconds > int_test_timeout:
                            fun_refresh_text_and_append_test_log_file(text_log, "-[自动更新]:" + str(int_test_timeout) +"秒超时,自动测试项已停止等待测试结果。\n \
                                    ！！！！！！！！！！！！\n \
                                    建议检查与被测机器的连接\n \
                                    ！！！！！！！！！！！！\n")
                            dict_global_flags['all_finish_flag'] = True
                            flag_time_test_start_need_set = True
                            button_test['state'] = "normal"
                            button_test_ble['state'] = "normal"

                        if dict_global_flags["all_finish_flag"] == True:
                            dict_global_flags["auto_testing_flag"] = False
                            serial_board.flushInput()
                            flag_time_test_start_need_set = True
                            button_test['state'] = "normal"
                            button_test_ble['state'] = "normal"
                            break
                        
                        if dict_global_flags["auto_testing_flag"] == False:
                            flag_time_test_start_need_set = True
                            button_test['state'] = "normal"
                            button_test_ble['state'] = "normal"
                            
                lock_thread_all.release()
            else:
                fun_refresh_text_and_append_test_log_file(text_log, "-[提示]:复查串口未找到，请检查与被测机器的连接,并重新测试。\n")
                dict_global_flags["auto_testing_flag"] = False
                button_test['state'] = "normal"
                button_test_ble['state'] = "normal"
                lock_thread_all.release()
                continue
'''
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
'''
'''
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
'''
'''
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
'''

'''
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
'''

'''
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
'''

def fun_button_test_ble_command():
    global g_str_test_cmd2
    global str_test_cmd
    lock_thread_all.acquire()
    button_test_ble['state'] = "disabled"
    varstr_button_test_text.set('重新测试')
    lable_led['bg'] = 'pink'
    lable_speaker['bg'] = 'pink'
    lable_FM['bg'] = 'pink'
    lable_bluetooth['bg'] = 'pink'
    lable_mic['bg'] = 'pink'
    lable_ref['bg'] = 'pink'
    lable_uart['bg'] = 'pink'
    lable_otp['bg'] = 'pink'
    lable_sn['bg'] = 'pink'
    lable_sn.config(text='SN:')

    str_test_cmd = g_str_test_cmd2;
    
    global dict_global_flags
    for key in dict_global_flags.keys():                    #修改记录测试状态全局变量为初始值
        dict_global_flags[key] = False

    #button_led_ok['state'] = "normal"                           #使能按键
    #button_led_err['state'] = "normal"
    #button_speaker_ok['state'] = "normal"
    #button_speaker_err['state'] = "normal"
    #button_bluetooth_ok['state'] = "normal"                           #使能按键
    #button_bluetooth_err['state'] = "normal"
    #button_FM_ok['state'] = "normal"
    #button_FM_err['state'] = "normal"
    #button_save['state'] = "normal"

    dict_global_flags["testing_flag"] = True
    dict_global_flags["auto_testing_flag"] = True
    fun_refresh_text_and_append_test_log_file(text_log, "-[提示]:准备测试，开始寻找串口。如果超过10秒，请检查与被测机器的连接，或重启本软件。\n")
    lock_thread_all.release()	
    
def fun_button_enter_factory_command():
    list_serial_port = []
    list_serial = list(serial.tools.list_ports.comports())
    for list_serial_sub in list_serial:
        list_serial_port.append(list(list_serial_sub)[0])
    if serial_port in list_serial_port:
        # fun_clear_text(text_log)
        # fun_refresh_text_and_append_test_log_file(text_log, "-[提示]:找到串口，延时" + str(int_wait_for_serial_ready) + "秒以确保串口准备完成,请等待。\n")   # 将字符串前加上时间戳，然后显示到text组件中、追加到测试log文件
        try:
            serial_board = serial.Serial(serial_port, serial_raet)
            serial_board.flushInput()
            serial_board.write(g_enter_factory_cmd.encode())

            # button_test['state'] = "normal"
            # button_test_ble['state'] = "normal"
            #button_enter_factory['state'] = "disabled"
            # serial_port = g_serial_port
            fun_clear_text(text_log)
            fun_refresh_text_and_append_test_log_file(text_log, "-[提示]:进入产测成功！\n")
            fun_refresh_text_and_append_test_log_file(text_log, "-[提示]:点击<开始测试>按键进行测试，然后点击<正常>/<故障>按键输入测试结果，最后点击<保存>按键保存测试结果。\n")
        except:
            fun_refresh_text_and_append_test_log_file(text_log, "-[提示]:进入产测模式失败！串口打开出现异常，请检查设备后重试。\n")
            time.sleep(int_wait_for_serial_ready)
    else:
        fun_refresh_text_and_append_test_log_file(text_log, "-[提示]:进入产测模式失败！串口" + str(serial_port) + "未找到，请检查设备后重试。\n")   # 将字符串前加上时间戳，然后显示到text组件中、追加到测试log文件

def fun_button_test_command():
    global g_str_test_cmd1
    global str_test_cmd
    lock_thread_all.acquire()
    button_test['state'] = "disabled"
    varstr_button_test_text.set('重新测试')
    lable_led['bg'] = 'pink'
    lable_speaker['bg'] = 'pink'
    lable_FM['bg'] = 'pink'
    lable_bluetooth['bg'] = 'pink'
    lable_mic['bg'] = 'pink'
    lable_ref['bg'] = 'pink'
    lable_uart['bg'] = 'pink'
    lable_otp['bg'] = 'pink'
    lable_sn['bg'] = 'pink'
    lable_sn.config(text='SN:')

    str_test_cmd = g_str_test_cmd1;
    
    global dict_global_flags
    for key in dict_global_flags.keys():                    #修改记录测试状态全局变量为初始值
        dict_global_flags[key] = False

    #button_led_ok['state'] = "normal"                           #使能按键
    #button_led_err['state'] = "normal"
    #button_speaker_ok['state'] = "normal"
    #button_speaker_err['state'] = "normal"
    #button_bluetooth_ok['state'] = "normal"                           #使能按键
    #button_bluetooth_err['state'] = "normal"
    #button_FM_ok['state'] = "normal"
    #button_FM_err['state'] = "normal"
    #button_save['state'] = "normal"

    dict_global_flags["testing_flag"] = True
    dict_global_flags["auto_testing_flag"] = True
    fun_refresh_text_and_append_test_log_file(text_log, "-[提示]:准备测试，开始寻找串口。如果超过10秒，请检查与被测机器的连接，或重启本软件。\n")
    lock_thread_all.release()	

def fun_button_exit_command():
    root.destroy()
    
'''
def fun_button_set_serial():
    dict_serial_config["serial_port"] = str(text_set_serial_port.get(0.0, "end").lstrip().strip('\n'))
    dict_serial_config["serial_raet"] = str(text_set_serial_raet.get(0.0, "end").lstrip().strip('\n'))
    root.destroy()
'''
def GetSerName():
    global serial_port

    if len(g_serial_port) > 0:
        serial_port = g_serial_port
        return

    try:
        i = 0
        regkey = winreg.OpenKey(winreg.HKEY_LOCAL_MACHINE, r"HARDWARE\DEVICEMAP\SERIALCOMM")
        while True:
            name, value, type = winreg.EnumValue(regkey, i)
            #print (name, value)
            if 'USBSER000' in name:
                serial_port = value
                break
            if 'USBSER001' in name:
                serial_port = value
                break
            if 'USBSER002' in name:
                serial_port = value
                break
            if 'USBSER003' in name:
                serial_port = value
                break
            i += 1
    except WindowsError:
        pass

#######################################################################################################
if os.path.exists("output") == False:
    os.mkdir("output")

conf = configparser.ConfigParser()
conf.read("config.ini")
g_tools_name = conf.get('SETTING', 'name')
g_full_screen = conf.get('SETTING', 'fullscreen')
g_serial_rate = conf.get('SETTING', 'serial_rate')
g_serial_port = conf.get('SETTING', 'serial_port')
g_str_test_cmd1 = conf.get('SETTING', 'test_cmd')
g_str_test_cmd2 = conf.get('SETTING', 'test_cmd2')
g_wait_time = conf.get('SETTING', 'wait_time')
g_enter_factory_cmd = conf.get('SETTING', 'enter_factory_cmd')
g_need_player = conf.get('SETTING', 'need_player')
g_mic = conf.get('TEST', 'mic')
g_ref = conf.get('TEST', 'ref')
g_uart = conf.get('TEST', 'uart')
g_otp = conf.get('TEST', 'otp')
g_sn = conf.get('TEST', 'sn')
g_speaker = conf.get('TEST', 'speaker')
g_ble = conf.get('TEST', 'ble')
g_fm = conf.get('TEST', 'fm')
g_ble_test = conf.get('TEST', 'ble_test')
g_enabel_enter_factory = conf.get('TEST', 'enabel_enter_factory')

#### 1 test windows
#serial_port = dict_serial_config["serial_port"]
#serial_raet = dict_serial_config["serial_raet"]
#GetSerName()
int_wait_for_serial_ready = int(g_wait_time)
serial_raet = int(g_serial_rate)
serial_board = serial.Serial()

thread_serial = threading.Thread(group=None, target=fun_thread_serial, name='SerialThread')
thread_serial.setDaemon(True)
lock_thread_serial = threading.Lock()
lock_thread_all = threading.Lock()

root = Tk()
root.title(g_tools_name)
if g_full_screen == '1':
    root.attributes('-fullscreen', True)

varstr_text_log_text = StringVar()
varstr_text_log_text.set('测试信息:\n')
varstr_button_test_text = StringVar()
varstr_button_test_text.set('开始测试')

frame_1 = Frame(root)
frame_1_mic = Frame(frame_1, bd=20)
lable_mic = Label(frame_1_mic, text="麦克风", font=("Arial", 20), bg="pink", bd=10)
lable_mic.pack(side=TOP, fill=BOTH, expand=1)
if g_mic == '1':
    frame_1_mic.pack(side=LEFT, fill=BOTH, expand=1)

frame_1_ref = Frame(frame_1, bd=20)
lable_ref = Label(frame_1_ref, text="参考音", font=("Arial", 20), bg="pink", bd=10)
lable_ref.pack(side=TOP, fill=BOTH, expand=1)
if g_ref == '1':
    frame_1_ref.pack(side=LEFT, fill=BOTH, expand=1)

frame_1_uart = Frame(frame_1, bd=20)
lable_uart       = Label(frame_1_uart, text="串口", font=("Arial", 20), bg="pink", bd=10)
lable_uart.pack(side=TOP, fill=BOTH, expand=1)
if g_uart == '1':
    frame_1_uart.pack(side=LEFT, fill=BOTH, expand=1)

frame_1_speaker = Frame(frame_1, bd=20)
lable_speaker   = Label(frame_1_speaker, text="扬声器", font=("Arial", 20), bg="pink", bd=10)
lable_speaker.pack(side=TOP, fill=BOTH, expand=1)
if g_speaker == '1':
    frame_1_speaker.pack(side=LEFT, fill=BOTH, expand=1)

frame_1_FM = Frame(frame_1, bd=20)
lable_FM   = Label(frame_1_FM, text="FM", font=("Arial", 20), bg="pink", bd=10)
lable_FM.pack(side=TOP, fill=BOTH, expand=1)
if g_fm == '1':
    frame_1_FM.pack(side=LEFT, fill=BOTH, expand=1)

frame_1_led = Frame(frame_1, bd=20)
lable_led       = Label(frame_1_led, text='LED灯', font=("Arial", 20), bg='pink', bd=10)
lable_led.pack(side=TOP, fill=BOTH, expand=1)
#button_led_ok   = Button(frame_1_led, state=DISABLED, text='正常', font=("Arial", 20), bd = 4, fg = "green", command=fun_button_led_ok_command)
#button_led_ok.pack(sid=LEFT, fill=BOTH, expand=1)
#button_led_err  = Button(frame_1_led, state=DISABLED, text='故障', font=("Arial", 20), bd = 4, fg = "red", command=fun_button_led_err_command)
#button_led_err.pack(sid=RIGHT, fill=BOTH, expand=1)
#frame_1_led.pack(side=LEFT, fill=BOTH, expand=1)

frame_1_bluetooth = Frame(frame_1, bd=20)
lable_bluetooth       = Label(frame_1_bluetooth, text='蓝牙回连MAC', font=("Arial", 20), bg='pink', bd=10)
lable_bluetooth.pack(side=TOP, fill=BOTH, expand=1)
if g_ble == '1':
    frame_1_bluetooth.pack(side=LEFT, fill=BOTH, expand=1)

frame_1_otp = Frame(frame_1, bd=20)
lable_otp       = Label(frame_1_otp, text='OTP', font=("Arial", 20), bg='pink', bd=10)
lable_otp.pack(side=TOP, fill=BOTH, expand=1)
if g_otp == '1':
    frame_1_otp.pack(side=LEFT, fill=BOTH, expand=1)

frame_1_sn = Frame(frame_1, bd=20)
lable_sn       = Label(frame_1_sn, text='SN:', font=("Arial", 20), bg='pink', bd=10)
lable_sn.pack(side=TOP, fill=BOTH, expand=1)
if g_sn == '1':
    frame_1_sn.pack(side=LEFT, fill=BOTH, expand=1)

frame_1.pack(fill=BOTH, expand=1)

frame_2 = Frame(root)
button_test      = Button(frame_2, textvariable=varstr_button_test_text, font=("Arial", 40), bd = 4, fg = "blue", command=fun_button_test_command)
button_test.pack(sid=RIGHT, fill=BOTH, expand=1)
button_test_ble      = Button(frame_2, text='蓝牙设置', font=("Arial", 40), bd = 4, fg = "blue", command=fun_button_test_ble_command)
button_enter_factory     = Button(frame_2, text='进入产测', font=("Arial", 40), bd = 4, fg = "blue", command=fun_button_enter_factory_command)
if g_enabel_enter_factory == '1':
    button_enter_factory.pack(sid=LEFT, fill=BOTH, expand=1)        
if g_ble_test == '1':
    button_test_ble.pack(sid=LEFT, fill=BOTH, expand=1)
frame_2.pack(fill=BOTH, expand=1)

frame_3 = Frame(root)
scrollbar_log = Scrollbar(root)
text_log = Text(frame_3, font=("Arial", 20), bd=4, height=10, width=30, state=DISABLED)
scrollbar_log.config(command=text_log.yview)
text_log.config(yscrollcommand=scrollbar_log.set)
text_log.pack(side=LEFT, fill=BOTH, expand=1)
scrollbar_log.pack(side=LEFT, fill=Y)
if g_enabel_enter_factory == '1':
    fun_refresh_text_and_append_test_log_file(text_log, "-[提示]:点击<进入产测>按键进入产测模式。\n")
else:
    fun_refresh_text_and_append_test_log_file(text_log, "-[提示]:点击<开始测试>按键进行测试，然后点击<正常>/<故障>按键输入测试结果，最后点击<保存>按键保存测试结果。\n")

scrollbar_serial = Scrollbar(root)
scrollbar_serial.pack(side=RIGHT, fill=Y)
text_serial = Text(frame_3, font=("Arial", 10), bd=4, height=10, state=DISABLED)
scrollbar_serial.config(command=text_serial.yview)
text_serial.config(yscrollcommand=scrollbar_serial.set)
text_serial.pack(side=LEFT, fill=BOTH, expand=1)
frame_3.pack(fill=BOTH, expand=1)

frame_5 = Frame(root)
button_exit = Button(frame_5, text="退出", font=("Arial", 20), bd = 4, fg = "black", command=fun_button_exit_command)
button_exit.pack(side=BOTTOM, fill=BOTH, expand=1)
frame_5.pack()

thread_serial.start()

root.mainloop()

