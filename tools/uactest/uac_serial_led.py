#!/usr/bin/python2.7
# -*- coding: utf-8 -*-

import serial
import sys
import getopt
import time

LED_HOLD_DURATION  = 1000
LED_SETUP_DURATION = 1
LED_FRAME_DURATION = (LED_SETUP_DURATION << 16) | (LED_HOLD_DURATION & 0xFFFF)

uac_gs_led_buffer = [
    [LED_FRAME_DURATION,0xff0000ff,0xff0000ff,0xff0000ff,0xff0000ff,0xff0000ff,0xff0000ff,0xff0000ff,0xff0000ff,0xff0000ff,0xff0000ff,0xff0000ff,0xff0000ff],
    [LED_FRAME_DURATION,0xff00ff00,0xff00ff00,0xff00ff00,0xff00ff00,0xff00ff00,0xff00ff00,0xff00ff00,0xff00ff00,0xff00ff00,0xff00ff00,0xff00ff00,0xff00ff00],
    [LED_FRAME_DURATION,0xffff0000,0xffff0000,0xffff0000,0xffff0000,0xffff0000,0xffff0000,0xffff0000,0xffff0000,0xffff0000,0xffff0000,0xffff0000,0xffff0000],
    [LED_FRAME_DURATION,0xff0000ff,0xff429400,0xff429400,0xffff005a,0xffff005a,0xffc000ff,0xffc000ff,0xffff8f00,0xffff8f00,0xff009cff,0xff009cff,0xff0000ff],
    [LED_FRAME_DURATION,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000],
]

def IntToByte(list):
    for value in list:
        for i in range(4):
            yield (value >> 8 * i & 0xff)

if __name__ == "__main__":

    serial_dev_path = "/dev/ttyUSB0"
    change_interval = 2

    opts, args = getopt.getopt(sys.argv[1:], "c:i:h")
    for op, value in opts:
        if op == "-c":
            serial_dev_path = value
        elif op == "-i":
            change_interval = int(value)
        elif op == "-h":
            print "python2.7 uac_serial_led.py [-c <serial dev path>] [-i <led change interval>]"
            sys.exit()

    try:
        s = serial.Serial(serial_dev_path)
        while True:
            for i in range(len(uac_gs_led_buffer)):
                print "Send Frame %d" % i
                s.write([i for i in IntToByte(uac_gs_led_buffer[i])])
                time.sleep(change_interval)

    except (OSError, serial.SerialException) as e:
        print e
