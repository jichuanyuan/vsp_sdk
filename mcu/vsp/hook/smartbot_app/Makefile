#
# Smartbot Application Makefile
# Copyright (C) 2001-2026 NationalChip Co., Ltd
#

ifeq ($(CONFIG_VSP_CUSTOMIZE_FUNCTION_SMARTBOT_APP), y)

# Base directory for smartbot application
SMARTBOT_APP_DIR_PRE := vsp/hook/smartbot_app

#------------------------------------------------------------------------------
# Object files
#------------------------------------------------------------------------------

# Main application
hook_objs := $(SMARTBOT_APP_DIR_PRE)/smartbot_app.o

# UART module - Serial communication and protocol handling
hook_objs += $(SMARTBOT_APP_DIR_PRE)/uart/smartbot_uart.o
hook_objs += $(SMARTBOT_APP_DIR_PRE)/uart/uart_protocol.o
hook_objs += $(SMARTBOT_APP_DIR_PRE)/uart/uart_voice_config.o
hook_objs += $(SMARTBOT_APP_DIR_PRE)/uart/uart_audio_upload.o
hook_objs += $(SMARTBOT_APP_DIR_PRE)/uart/uart_user_kws.o
hook_objs += $(SMARTBOT_APP_DIR_PRE)/uart/uart_factory_test.o
hook_objs += $(SMARTBOT_APP_DIR_PRE)/uart/uart_spk.o

# VAD module - Voice Activity Detection
hook_objs += $(SMARTBOT_APP_DIR_PRE)/vad/smartbot_vad.o

# LED module - LED control and effects
hook_objs += $(SMARTBOT_APP_DIR_PRE)/led/smartbot_led.o

# Settings module - Configuration management
hook_objs += $(SMARTBOT_APP_DIR_PRE)/settings/smartbot_settings.o

# Common utilities - Helper functions and ring buffer
hook_objs += $(SMARTBOT_APP_DIR_PRE)/common/utility.o
hook_objs += $(SMARTBOT_APP_DIR_PRE)/common/ringbuf.o

#------------------------------------------------------------------------------
# Include directories
#------------------------------------------------------------------------------

SMARTBOT_SUBDIRS := . uart vad led settings common

INCLUDE_DIR += $(addprefix $(SMARTBOT_APP_DIR_PRE)/, $(SMARTBOT_SUBDIRS))

endif # CONFIG_VSP_CUSTOMIZE_FUNCTION_SMARTBOT_APP