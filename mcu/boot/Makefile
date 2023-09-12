#
# Voice Signal Preprocess
# Copyright (C) 2001-2019 NationalChip Co., Ltd
#
# Makefile: boot/ source list
#
#=================================================================================#

boot_objs += boot/boot_main.o
boot_objs += boot/boot_restart.o
boot_objs += boot/boot_uart.o
boot_objs += boot/boot_padmux.o
boot_objs += boot/boot_gpio.o
boot_objs += boot/boot_spi_nor.o
boot_objs += boot/boot_delay.o
boot_objs += boot/boot_usb.o

ifeq ($(CONFIG_GX8008B), y)
    boot_objs += boot/boot_flash_spi.o
else ifeq ($(CONFIG_GX8010NRE), y)
    boot_objs += boot/boot_spi.o
    boot_objs += boot/boot_spi_nand.o
endif
