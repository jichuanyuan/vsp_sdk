#
# Voice Signal Preprocess
# Copyright (C) 2001-2018 NationalChip Co., Ltd
# ALL RIGHTS RESERVED!
#
# Makefile: source list in dsp/base
#
#=================================================================================#

ifeq ($(CONFIG_DSP_ENABLE_PRINTF), y)
base_objs += base/base_printf.o
endif

ifeq ($(CONFIG_VSP_VPA_NEED_SNPU), y)
base_objs += base/base_snpu.o
endif

base_objs += base/base_mcu.o
base_objs += base/base_reg.o
base_objs += base/base_otp.o
