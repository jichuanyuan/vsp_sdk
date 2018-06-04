#
# Voice Signal Preprocess
# Copyright (C) 1991-2017 Nationalchip Co., Ltd
#
# Makefile: VSP source list
#
#=================================================================================#

vsp_objs += vsp/vsp_main.o
#vsp_objs += vsp/vsp_queue.o
vsp_objs += vsp/vsp_buffer.o

vsp_objs += vsp/vsp_mode_idle.o
vsp_objs += vsp/vsp_mode.o
vsp_objs += vsp/vsp_led_player.o

ifeq ($(CONFIG_VSP_ENABLE_KWS_SNPU), y)
vsp_objs += vsp/vsp_kws_model.o
endif

ifeq ($(CONFIG_MCU_ENABLE_SCPU_LOADER), y)
vsp_objs += vsp/vsp_scpu_loader.o
endif

vsp_mode_$(CONFIG_VSP_HAS_BOOT_MODE)    += vsp/vsp_mode_boot.o
vsp_mode_$(CONFIG_VSP_HAS_STANDBY_MODE) += vsp/vsp_mode_standby.o
vsp_mode_$(CONFIG_VSP_HAS_ACTIVE_MODE)  += vsp/vsp_mode_active.o
vsp_mode_$(CONFIG_VSP_HAS_CODEC_MODE)   += vsp/vsp_mode_codec.o
vsp_mode_$(CONFIG_VSP_HAS_MODEM_MODE)   += vsp/vsp_mode_modem.o
vsp_mode_$(CONFIG_VSP_HAS_BYPASS_MODE)  += vsp/vsp_mode_bypass.o
vsp_mode_$(CONFIG_VSP_HAS_TEST_MODE)    += vsp/vsp_mode_test.o
vsp_mode_$(CONFIG_VSP_HAS_UAC_MODE)     += vsp/vsp_mode_uac.o
vsp_mode_$(CONFIG_VSP_HAS_UAC_MODE)     += vsp/vsp_uac_fifo.o
vsp_mode_$(CONFIG_VSP_HAS_UAC_MODE)     += vsp/vsp_uac_fifo_manager.o

vsp_objs += $(vsp_mode_y)

