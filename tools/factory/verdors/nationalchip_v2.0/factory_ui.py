from  tkinter import *
import time, threading
import os
import datetime
import pygame
import tkinter.messagebox
import re
import configparser
import factory_obj

conf_ui = configparser.ConfigParser()
conf_ui.read("config.ini")
g_serial_rate = conf_ui.get('SETTING','serial_rate')
g_str_test_cmd = conf_ui.get('SETTING','test_cmd')
g_mic = conf_ui.get('TEST','mic')
g_uart = conf_ui.get('TEST','uart')
g_otp = conf_ui.get('TEST','otp')
g_sn = conf_ui.get('TEST','sn')
g_speaker = conf_ui.get('TEST','speaker')

class FactoryUI():
    def fun_button_test_command(self):
        self.__factory_obj.test_start()

    def ui_reset(self):
        self.__varstr_button_test_text.set('重新测试')
        #self.__lable_led['bg'] = 'pink'
        self.__lable_speaker['bg'] = 'pink'
        #self.__lable_FM['bg'] = 'pink'
        #self.__lable_bluetooth['bg'] = 'pink'
        self.__lable_mic['bg'] = 'pink'
        self.__lable_uart['bg'] = 'pink'
        self.__lable_otp['bg'] = 'pink'
        self.__lable_sn['bg'] = 'pink'
        self.__lable_sn.config(text='SN:')
        self.__button_test['state'] = "normal"
        self.refresh_text(self.__text_log, "-[自动更新]:测试过程串口通讯出现异常，请检查设备后重新测试。\n")

    def ui_test_start(self):
        self.__button_test['state'] = "disabled"
        self.__varstr_button_test_text.set('重新测试')
        #self.__lable_led['bg'] = 'pink'
        self.__lable_speaker['bg'] = 'pink'
        #self.__lable_FM['bg'] = 'pink'
        #self.__lable_bluetooth['bg'] = 'pink'
        self.__lable_mic['bg'] = 'pink'
        self.__lable_uart['bg'] = 'pink'
        self.__lable_otp['bg'] = 'pink'
        self.__lable_sn['bg'] = 'pink'
        self.__lable_sn.config(text='SN:')
        self.refresh_text(self.__text_log, "-[提示]:准备测试，开始寻找串口。如果超过10秒，请检查与被测机器的连接，或重启本软件。\n")

    def sn_test_ok(self, str):
        self.__lable_sn['bg'] = 'green'
        self.__lable_sn.config(text=str)

    def sn_test_fail(self):
        self.__lable_sn['bg'] = 'red'

    def test_button_enable(self):
        self.__button_test['state'] = "normal"

    def mic_test_ok(self):
        self.__lable_mic['bg'] = 'green'
        self.update_text("-[自动更新]:麦克风正常。\n", 0)

    def mic_test_fail(self):
        self.__lable_mic['bg'] = 'red'
        self.update_text("-[自动更新]:麦克风故障。\n", 0)

    def uart_test_ok(self):
        self.__lable_uart['bg'] = 'green'
        self.update_text("-[自动更新]:串口正常。\n", 0)

    def uart_test_fail(self):
        self.__lable_uart['bg'] = 'red'
        self.update_text("-[自动更新]:串口故障。\n", 0)

    def otp_test_ok(self):
        self.__lable_otp['bg'] = 'green'
        self.update_text("-[自动更新]:OTP正常。\n", 0)

    def otp_test_fail(self):
        self.__lable_otp['bg'] = 'red'
        self.update_text("-[自动更新]:OTP故障。\n", 0)

    def fun_refresh_text(self, text, str_text):
        text['state'] = "normal"
        text.insert('end', str_text)
        text.see(END)
        text['state'] = "disabled"

    def fun_clear_text(self, text):
        text['state'] = "normal"
        text.delete(0.0, END)
        text['state'] = "disabled"

    def refresh_text(self, text, str_text):
        str_time = time.strftime('%Y-%m-%d %H:%M:%S', time.localtime(time.time()))
        str_tmp = str_time + str_text
        self.fun_refresh_text(text, str_tmp)

    def update_text(self, str_text, clear):
        if clear == 1:
            self.fun_clear_text(self.__text_log)
        self.refresh_text(self.__text_log, str_text)

    def __init__(self, root):
        self.__root = root
        self.__frame_1 = Frame(root)
        self.__frame_1_mic = Frame(self.__frame_1, bd=20)
        self.__lable_mic = Label(self.__frame_1_mic, text="麦克风", font=("Arial", 20), bg="pink", bd=10)
        self.__lable_mic.pack(side=TOP, fill=BOTH, expand=1)
        if g_mic == '1':
            self.__frame_1_mic.pack(side=LEFT, fill=BOTH, expand=1)

        self.__frame_1_uart = Frame(self.__frame_1, bd=20)
        self.__lable_uart = Label(self.__frame_1_uart, text="串口", font=("Arial", 20), bg="pink", bd=10)
        self.__lable_uart.pack(side=TOP, fill=BOTH, expand=1)
        if g_uart == '1':
            self.__frame_1_uart.pack(side=LEFT, fill=BOTH, expand=1)

        self.__frame_1_speaker = Frame(self.__frame_1, bd=20)
        self.__lable_speaker = Label(self.__frame_1_speaker, text="扬声器", font=("Arial", 20), bg="pink", bd=10)
        self.__lable_speaker.pack(side=TOP, fill=BOTH, expand=1)
        if g_speaker == '1':
            self.__frame_1_speaker.pack(side=LEFT, fill=BOTH, expand=1)

        self.__frame_1_otp = Frame(self.__frame_1, bd=20)
        self.__lable_otp = Label(self.__frame_1_otp, text='OTP', font=("Arial", 20), bg='pink', bd=10)
        self.__lable_otp.pack(side=TOP, fill=BOTH, expand=1)
        if g_otp == '1':
            self.__frame_1_otp.pack(side=LEFT, fill=BOTH, expand=1)

        self.__frame_1_sn = Frame(self.__frame_1, bd=20)
        self.__lable_sn = Label(self.__frame_1_sn, text='SN:', font=("Arial", 20), bg='pink', bd=10)
        self.__lable_sn.pack(side=TOP, fill=BOTH, expand=1)
        if g_sn == '1':
            self.__frame_1_sn.pack(side=LEFT, fill=BOTH, expand=1)

        self.__frame_1.pack(fill=BOTH, expand=1)

        self.__frame_2 = Frame(root)
        self.__varstr_button_test_text = StringVar()
        self.__varstr_button_test_text.set('开始测试')
        self.__button_test = Button(self.__frame_2, textvariable=self.__varstr_button_test_text, font=("Arial", 40), bd=4, fg="blue",
                             command=self.fun_button_test_command)
        self.__button_test.pack(sid=RIGHT, fill=BOTH, expand=1)
        self.__frame_2.pack(fill=BOTH, expand=1)

        self.__frame_3 = Frame(root)
        self.__scrollbar_log = Scrollbar(root)
        self.__text_log = Text(self.__frame_3, font=("Arial", 20), bd=4, height=10, width=30, state=DISABLED)
        self.__scrollbar_log.config(command=self.__text_log.yview)
        self.__text_log.config(yscrollcommand=self.__scrollbar_log.set)
        self.__text_log.pack(side=LEFT, fill=BOTH, expand=1)
        self.__scrollbar_log.pack(side=LEFT, fill=Y)
        self.__frame_3.pack(fill=BOTH, expand=1)
        self.refresh_text(self.__text_log, "-[提示]:点击<开始测试>按键进行测试\n")

        self.__factory_obj = factory_obj.FactoryObj(self)
        self.__factory_obj.test_init()

