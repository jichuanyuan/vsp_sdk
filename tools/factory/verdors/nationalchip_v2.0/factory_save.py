#!/usr/bin/env python
# coding=utf-8

import time, threading
import os

def fun_append_test_log_file(file_name, data):
    with open(file_name, 'ab') as file_handle:
        file_handle.write(data.encode())
        file_handle.flush()