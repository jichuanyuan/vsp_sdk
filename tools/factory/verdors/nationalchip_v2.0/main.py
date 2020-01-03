#!/usr/bin/env python
# coding=utf-8

import serial
from serial.tools import list_ports
from  tkinter import *
import time, threading
import os
import datetime
import pygame
import wave
import winreg
import tkinter.messagebox
import re
import configparser
import factory_obj
import factory_ui

def fun_button_exit_command():
    root.destroy()

if os.path.exists("output") == False:
    os.mkdir("output")

conf = configparser.ConfigParser()
conf.read("config.ini")
g_tools_name = conf.get('SETTING','name')
g_full_screen = conf.get('SETTING','fullscreen')

root = Tk()
root.title(g_tools_name)
if g_full_screen == '1':
    root.attributes('-fullscreen', True)

g_factory_ui_1 = factory_ui.FactoryUI(root)
#g_factory_ui_2 = factory_ui.FactoryUI(root)

frame_exit = Frame(root)
button_exit = Button(frame_exit, text="退出", font=("Arial", 20), bd = 4, fg = "black", command=fun_button_exit_command)
button_exit.pack(side=BOTTOM, fill=BOTH, expand=1)
frame_exit.pack()

root.mainloop()

