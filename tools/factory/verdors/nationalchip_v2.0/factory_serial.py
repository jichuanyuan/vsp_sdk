#!/usr/bin/env python
# coding=utf-8

import serial
from serial.tools import list_ports
import winreg

class FactorySerial:
    __Ser = serial.Serial()
    __Port = ''
    __Rate = 115200

    def __init__(self):
        pass

    def get_ser_name(self):
        self.__Port = ''
        try:
            i = 0
            regkey = winreg.OpenKey(winreg.HKEY_LOCAL_MACHINE, r"HARDWARE\DEVICEMAP\SERIALCOMM")
            while True:
                name, value, type = winreg.EnumValue(regkey, i)
                print (name, value)
                if 'USBSER000' in name:
                    self.__Port = value
                    return True
                if 'USBSER001' in name:
                    self.__Port = value
                    return True
                i += 1
        except WindowsError:
            print("000")
            return False
        return False

    def ser_close(self):
        try:
            self.__Ser.close()
        except:
            pass

    def ser_open(self):
        self.ser_close()
        self.get_ser_name()

        list_serial_port = []
        list_serial = list(serial.tools.list_ports.comports())
        for list_serial_sub in list_serial:
            list_serial_port.append(list(list_serial_sub)[0])
        print(list_serial_port)
        if self.__Port in list_serial_port:
            try:
                self.__Ser = serial.Serial(self.__Port, self.__Rate)
                self.__Ser.flushInput()
                return True
            except:
                print ("111")
                return False
        else:
            print ("222")
            return False

    def ser_write(self, str_test_cmd):
        try:
            self.__Ser.flushInput()
            #self.__Ser.flushOutput()
            self.__Ser.write(str_test_cmd.encode())
            return True
        except:
            print ("333")
            return False

    def ser_read(self, list_str_tmp_text):
        try:
            int_serial_len = self.__Ser.inWaiting()
        except:
            print ("444")
            return False

        b_tmp = ''
        str_tmp_text = ''
        if int_serial_len > 0:
            try:
                b_tmp = self.__Ser.read(int_serial_len)
            except:
                print ("555")
                return False
            str_tmp_text = str(b_tmp) + "\n"
            list_str_tmp_text.append(str_tmp_text)
        return True
