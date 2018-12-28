#
# Voice Signal Preprocess
# Copyright (C) 2001-2018 NationalChip Co., Ltd
# ALL RIGHTS RESERVED!
#
# Makefile: drivers/ source list
#
#=================================================================================#

# Amplifers
dev_objs += drivers/amplifier/amp_eua2811.o

# Audio In
dev_objs += drivers/audio_in/audio_in_nre.o

# Audio Out
dev_objs += drivers/audio_out/audio_out.o

# Clock
dev_objs += drivers/clock/clock.o
dev_objs += drivers/clock/dto.o

# Counter
dev_objs += drivers/counter/counter_delay.o
dev_objs += drivers/counter/counter_timer.o

# CPU
dev_objs += drivers/cpu/cpu.o

# DMA
dev_objs += drivers/dma/dma.o
dev_objs += drivers/dma/dw/dw_dmac.o

# DSP
dev_objs += drivers/dsp/dsp.o

# GPIO
dev_objs += drivers/gpio/gpio_nre.o

# IRR
dev_objs += drivers/irr/irr.o

# I2C
dev_objs += drivers/i2c/drv_dw_i2c.o

# Interrupt
dev_objs += drivers/intc/drv_intc.o

# LED
dev_objs += drivers/led/led_is31fl3236a.o
dev_objs += drivers/led/led_sn3193.o
dev_objs += drivers/led/led_sgm31324.o
dev_objs += drivers/led/led_aw9523b.o

# Misc
dev_objs += drivers/misc/drv_misc.o

# OTP
-include drivers/otp/Makefile

# PADMUX
dev_objs += drivers/padmux/padmux.o

# PMU
dev_objs += drivers/pmu/pmu.o
#dev_objs += drivers/pmu/bq25890_charger.o
#dev_objs += drivers/pmu/cw2015_adc.o
dev_objs += drivers/pmu/rt5037.o

# RTC
dev_objs += drivers/rtc/rtc.o

# FIFO
dev_objs += drivers/fifo/sw_fifo.o

# SNPU
-include drivers/snpu/Makefile

# SPI Flash
ifeq ($(CONFIG_MCU_ENABLE_NEW_FLASH_DRIVER), y)
dev_objs += drivers/mtd/flash.o
dev_objs += drivers/mtd/spi_flash.o
dev_objs += drivers/mtd/simple_spi.o
dev_objs += drivers/mtd/simple-spinor/simple_spi_nor.o
dev_objs += drivers/mtd/simple-spinand/simple_spi_nand.o
else
dev_objs += drivers/flash/simple-spinor/simple_spi_nor.o
dev_objs += drivers/flash/simple_spi.o
dev_objs += drivers/flash/spi_flash.o
endif

# TPM
dev_objs += drivers/tpm/tpm_atsha204a.o

# UART
dev_objs += drivers/uart/dw_uart.o

# UDC/UAC2
dev_objs += drivers/udc/core/udc_eva.o

-include drivers/udc/uac2/core/Makefile
dev_objs += drivers/udc/uac2/uac2_gx.o

dev_objs += drivers/udc/hid/hid_gx.o
dev_objs += drivers/udc/gs/gs_gx.o
dev_objs += drivers/udc/ms/ms_gx.o
dev_objs += drivers/udc/naked/pseudo_msg.o
dev_objs += drivers/udc/naked/crc32.o

dev_objs += drivers/udc/udc_comdev_config.o

# CODEC
ifeq ($(CONFIG_BOARD_CODEC_AD82584F), y)
dev_objs += drivers/codec/codec_ad82584f/codec_ad82584f.o
#dev_objs += drivers/codec/codec_nau8822/codec_nau8822.o
else
dev_objs += drivers/codec/codec_npcp215x/codec_npcp215x.o
endif

# Debug
ifeq ($(CONFIG_MCU_ENABLE_DEBUG), y)
dev_objs += drivers/audio_in/audio_in_nre_debug.o
dev_objs += drivers/audio_out/audio_out_debug.o
dev_objs += drivers/dsp/dsp_debug.o
endif

# Watchdog
dev_objs += drivers/watchdog/watchdog.o

#MultiCore Lock
dev_objs += drivers/multicore_lock/multicore_lock.o
