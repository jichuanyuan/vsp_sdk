# Voice Signal Preprocess
# Copyright (C) 2001-2018 NationalChip Co., Ltd
# ALL RIGHTS RESERVED!
#
# Makefile: VSP Linux Kernel Driver Makefile
#
#=================================================================================#

obj-m :=  vsp.o

EXTRA_CFLAGS += -Winline -Wall
EXTRA_CFLAGS += -I$(src)/../include
EXTRA_CFLAGS += -I$(src)/../../include
EXTRA_CFLAGS += -I$(src)/../../output

ifeq ($(ARCH), arm)
    EXTRA_CFLAGS += -DARM_LINUX #-DMONITOR_THREAD
endif
ifeq ($(CONFIG_SOC_MODEL), "gx8010nre")
    EXTRA_CFLAGS += -I$(src)/../arch/soc/gx8010nre/include
    export CONFIG_SOC_MODEL="gx8010nre"
endif
ifeq ($(CONFIG_CPU_DRV_ENABLE_ALSA), y)
    export ENABLE_ALSA=y
endif
ifeq ($(CONFIG_CPU_DRV_ENABLE_I2C_BRIDGE), y)
    export ENABLE_I2C_BRIDGE=y
endif

vsp-objs := vsp_main.o vsp_cdev.o vsp_core.o common/log.o common/osdep.o common/dma.o
ifeq ($(ENABLE_ALSA), y)
vsp-objs += vsp_alsa_pcm.o #vsp_alsa_control.o
endif
ifeq ($(ENABLE_I2C_BRIDGE), y)
vsp-objs += vsp_i2c.o
endif
