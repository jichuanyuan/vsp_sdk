#
# Voice Signal Preprocess
# Copyright (C) 2001-2019 Nationalchip Co., Ltd
# ALL RIGHTS RESERVED!
#
# Makefile: source list in dsp/vsp
#
#=================================================================================#

vsp_objs    += vsp/vsp_queue.o
vsp_objs    += vsp/vsp_main.o
vsp_objs    += vsp/vsp_helper.o
vsp_objs    += vsp/vsp_uac2spk.o

ifeq ($(CONFIG_VSP_ENABLE_MODEM), y)
vsp_objs    += vsp/vsp_process_modem.o
endif
