#!/usr/bin/env python
# coding=utf-8

import time, threading
import os
import datetime
import re
import configparser
import pygame
import wave
import factory_serial
import factory_save
import factory_ui

g_str_output_file_test_report = "output/" + time.strftime('%Y-%m-%d %H-%M-%S',time.localtime(time.time())) + "-test_report.txt"
g_str_test_cmd = "24567"
g_str_mic_test_over = "Mic Test Result"
g_str_mic_test_result_pass = "Mic Pass"
g_str_uart_test_over = "Uart Test Result"
g_str_uart_test_result_pass = "Uart Pass"
g_str_otp_test_over = "OTP Test Result"
g_str_otp_test_result_pass = "OTP Pass"
g_str_finish_test_over = "Finish Test Result"
g_str_finish_test_result_pass = "Finish Pass"
g_int_test_timeout = 25

def fun_test_mic(text):
    if text.find(g_str_mic_test_result_pass) != -1:
        return True
    else:
        return False

def fun_test_uart(text):
    if text.find(g_str_uart_test_result_pass) != -1:
        return True
    else:
        return False

def fun_test_otp(text):
    if text.find(g_str_otp_test_result_pass) != -1:
        return True
    else:
        return False

def fun_thread_serial(factory):
    flag_time_test_start_need_set = True
    sn_result = ''
    test_result = ''
    pygame.mixer.init()
    pygame.mixer.music.load("test.wav")
    time_test_start = datetime.datetime.now()

    while True:
        #if factory.factory_ser.get_ser_name() == False:
        #    time.sleep(1)
        #    continue

        factory.lock_thread_all.acquire()
        pygame.mixer.music.stop()
        sn_result = ''
        test_result = ''

        if factory.dict_global_flags["auto_testing_flag"] == False:
            factory.lock_thread_all.release()
            time.sleep(1)
            continue

        if factory.factory_ser.get_ser_name() == False:
            factory.factory_ui.update_text("-[提示]:串口" + "未找到，1秒后自动重新尝试寻找。\n", 0)
            factory.lock_thread_all.release()
            time.sleep(1)
            continue

        factory.factory_ui.update_text("-[提示]:找到串口，延时 5 秒以确保串口准备完成,请等待。\n", 0)
        time.sleep(5)
        pygame.mixer.music.play(-1)

        if factory.factory_ser.ser_open() == False:
            factory.test_reset()
            flag_time_test_start_need_set = True
            factory.lock_thread_all.release()
            continue

        if factory.factory_ser.ser_write(g_str_test_cmd) == False:
            factory.test_reset()
            flag_time_test_start_need_set = True
            factory.lock_thread_all.release()
            continue

        factory.factory_ui.update_text("-[提示]:测试开始，上方所有测试项全部显示为红色或绿色时表示测试完成。\n", 1)

        while factory.dict_global_flags["auto_testing_flag"] == True:
            list_str_tmp_text = []
            if factory.factory_ser.ser_read(list_str_tmp_text) == False:
                factory.test_reset()
                flag_time_test_start_need_set = True
                break

            for _str_tmp_text in list_str_tmp_text:
                if factory.dict_global_flags["auto_testing_flag"] == True and flag_time_test_start_need_set == True:
                    time_test_start = datetime.datetime.now()
                    flag_time_test_start_need_set = False

                if _str_tmp_text.find(g_str_mic_test_over) != -1:
                    if fun_test_mic(_str_tmp_text) == True:
                        test_result = test_result + ' mic:OK'
                        factory.factory_ui.mic_test_ok()
                    else:
                        test_result = test_result + ' mic:Fail'
                        factory.factory_ui.mic_test_fail()

                if _str_tmp_text.find(g_str_uart_test_over) != -1:
                    if fun_test_uart(_str_tmp_text) == True:
                        test_result = test_result + ' UART:OK'
                        factory.factory_ui.uart_test_ok()
                    else:
                        test_result = test_result + ' UART:Fail'
                        factory.factory_ui.uart_test_fail()

                if _str_tmp_text.find(g_str_otp_test_over) != -1:
                    if fun_test_otp(_str_tmp_text) == True:
                        test_result = test_result + ' OTP:OK'
                        factory.factory_ui.otp_test_ok()
                    else:
                        test_result = test_result + ' OTP:Fail'
                        factory.factory_ui.otp_test_fail()

                if _str_tmp_text.find('PUBLIC ID') != -1:
                    try:
                        num = re.findall('PUBLIC ID: \w{16}', _str_tmp_text)
                        str_temp = num[0].replace('PUBLIC ID: ', '')
                        str_temp = 'SN:' + str_temp
                        sn_result = str_temp
                        factory.factory_ui.sn_test_ok(str_temp)
                    except:
                        sn_result = 'SN:0000000000000000'
                        factory.factory_ui.sn_test_fail()

                if _str_tmp_text.find(g_str_finish_test_over) != -1:
                    factory.dict_global_flags['all_finish_flag'] = True
                    test_result = sn_result + '  ' + test_result + '\r\n'
                    factory_save.fun_append_test_log_file(g_str_output_file_test_report, test_result)
                    factory.factory_ui.update_text("--[自动更新]:测试全部完成。\n", 0)

                if factory.dict_global_flags["auto_testing_flag"] == True and (datetime.datetime.now() - time_test_start).seconds > g_int_test_timeout:
                    factory.dict_global_flags['all_finish_flag'] = True
                    flag_time_test_start_need_set = True
                    factory.factory_ui.update_text("-[自动更新]:" + str(g_int_test_timeout) + "秒超时,自动测试项已停止等待测试结果。\n \
                                                        ！！！！！！！！！！！！\n \
                                                        建议检查与被测机器的连接\n \
                                                        ！！！！！！！！！！！！\n", 0)

                if factory.dict_global_flags["all_finish_flag"] == True:
                    factory.dict_global_flags["auto_testing_flag"] = False
                    flag_time_test_start_need_set = True
                    factory.factory_ui.test_button_enable()
                    break
        factory.lock_thread_all.release()

class FactoryObj:
    factory_ser = factory_serial.FactorySerial()
    result_file = "output/" + time.strftime('%Y-%m-%d %H-%M-%S',time.localtime(time.time())) + "-test_report.txt"
    dict_global_flags = {
        "testing_flag": False, \
        "auto_testing_flag": False, \
        "all_finish_flag": False, \
        "mic_test_flag": False, \
        "mic_test_result": False, \
        "speaker_test_flag": False, \
        "speaker_test_result": False, \
        "led_test_flag": False, \
        "led_test_result": False, \
        "bluetooth_test_flag": False, \
        "bluetooth_test_result": False, \
        "FM_test_flag": False, \
        "FM_test_result": False, \
        "uart_test_flag": False, \
        "uart_test_result": False}
    __thread_serial = threading.Thread()
    lock_thread_all = threading.Lock()

    def __init__(self, factory_ui):
        self.factory_ui = factory_ui

    def test_init(self):
        for key in self.dict_global_flags.keys():
            self.dict_global_flags[key] = False

        self.__thread_serial = threading.Thread(group=None, target=fun_thread_serial, args=(self,), name='SerialThread')
        self.__thread_serial.setDaemon(True)
        self.__thread_serial.start()

    def test_start(self):
        self.lock_thread_all.acquire()
        self.factory_ui.ui_test_start()
        for key in self.dict_global_flags.keys():
            self.dict_global_flags[key] = False

        self.dict_global_flags["testing_flag"] = True
        self.dict_global_flags["auto_testing_flag"] = True
        self.lock_thread_all.release()

    def test_reset(self):
        self.factory_ui.ui_reset()
        for key in self.dict_global_flags.keys():
            self.dict_global_flags[key] = False

        self.dict_global_flags["testing_flag"] = True
        self.dict_global_flags["auto_testing_flag"] = True

