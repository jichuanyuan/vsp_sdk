#
# Voice Signal Preprocess
# Copyright (C) 2001-2022 NationalChip Co., Ltd
# ALL RIGHTS RESERVED!
#
# Makefile: source list of VSP Common
#
#=================================================================================#

common_objs  = vsp/common/vsp_vpa.o
common_objs += vsp/common/vsp_queue.o
common_objs += vsp/common/vsp_plc_event.o
common_objs += vsp/common/vsp_led_player.o
common_objs += vsp/common/vsp_helper.o

ifeq ($(CONFIG_VSP_VOICE_PLAYER_ENABLE), y)
common_objs += vsp/common/vsp_voice_player.o
common_objs += vsp/common/vsp_mp3_player.o
endif

ifeq ($(CONFIG_VSP_UART_MESSAGE_ENABLE_V2_0), y)
common_objs += vsp/common/uart_message_v2.o
endif

ifeq ($(CONFIG_VSP_UART_PROXY_ENABLE), y)
common_objs += vsp/common/vsp_uart_proxy.o
endif
ifeq ($(CONFIG_VSP_AGC_FUNCTION_ENABLE), y)
common_objs += vsp/common/vsp_agc.o
endif

ifeq ($(CONFIG_VSP_I2SIN_SLAVE_PLAYER_ENABLE), y)
common_objs += vsp/common/vsp_i2sin_slave_player.o
endif

ifeq ($(CONFIG_VSP_STANDBY_FUNCTION_ENABLE), y)
common_objs += vsp/common/vsp_standby.o
endif

ifeq ($(CONFIG_VSP_PDU_FUNCTION_ENABLE), y)
common_objs += vsp/common/vsp_pdu.o
endif

ifeq ($(CONFIG_MCU_ENABLE_EASY_LOGGER), y)
common_objs += vsp/common/vsp_easylog.o
endif

ifeq ($(CONFIG_VSP_CACHE_WAKEUP_AUDIO_ENABLE), y)
common_objs += vsp/common/vsp_cache_wakeup_audio.o
endif

ifeq ($(CONFIG_VSP_HAS_OTP_MODE), y)
common_objs += vsp/common/otp_uart/porting_uart.o
common_objs += vsp/common/otp_uart/otp_uart.o
common_objs += vsp/common/otp_uart/otp_core.o
INCLUDE_DIR += vsp/common/otp_uart
endif


ifeq ($(CONFIG_VSP_IR_COMMUNICATION_FUNCTION_ENABLE), y)
common_objs += vsp/common/irc/vsp_ir_gpio.o
common_objs += vsp/common/irc/vsp_ir-nec-decoder.o
endif