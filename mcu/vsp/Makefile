#
# Voice Signal Preprocess
# Copyright (C) 2001-2018 NationalChip Co., Ltd
# ALL RIGHTS RESERVED!
#
# Makefile: VSP source list
#
#=================================================================================#

vsp_objs += vsp/vsp_main.o
#vsp_objs += vsp/vsp_queue.o
vsp_objs += vsp/vsp_buffer.o
vsp_objs += vsp/vsp_led_player.o
vsp_objs += vsp/vsp_vpa.o

vsp_objs += vsp/vsp_mode.o
vsp_objs += vsp/vsp_mode_idle.o

vsp_mode_$(CONFIG_VSP_HAS_BOOT_MODE)    += vsp/vsp_mode_boot.o

ifeq ($(CONFIG_VSP_HAS_COMBO_MODE), y)
vsp_mode_$(CONFIG_VSP_HAS_COMBO_MODE)   += vsp/vsp_mode_combo.o
else
vsp_mode_$(CONFIG_VSP_HAS_STANDBY_MODE) += vsp/vsp_mode_standby.o
vsp_mode_$(CONFIG_VSP_HAS_ACTIVE_MODE)  += vsp/vsp_mode_active.o
endif

vsp_mode_$(CONFIG_VSP_HAS_MODEM_MODE)   += vsp/vsp_mode_modem.o
vsp_mode_$(CONFIG_VSP_HAS_BYPASS_MODE)  += vsp/vsp_mode_bypass.o
vsp_mode_$(CONFIG_VSP_HAS_TEST_MODE)    += vsp/vsp_mode_test.o
vsp_mode_$(CONFIG_VSP_HAS_UPGRADE_MODE) += vsp/vsp_mode_upgrade.o

# Workmodes for GX8008
vsp_mode_$(CONFIG_VSP_HAS_CODEC_MODE)   += vsp/vsp_mode_codec.o

vsp_mode_$(CONFIG_VSP_HAS_PLC_MODE)     += vsp/vsp_mode_plc.o
vsp_mode_$(CONFIG_VSP_HAS_PLC_MODE)     += vsp/vsp_uac_fifo.o
vsp_mode_$(CONFIG_VSP_HAS_PLC_MODE)     += vsp/vsp_uac_fifo_manager.o
vsp_mode_$(CONFIG_VSP_HAS_PLC_MODE)     += vsp/vsp_plc_event.o

vsp_mode_$(CONFIG_VSP_HAS_UAC_MODE)     += vsp/vsp_mode_uac.o
vsp_mode_$(CONFIG_VSP_HAS_UAC_MODE)     += vsp/vsp_uac_fifo.o
vsp_mode_$(CONFIG_VSP_HAS_UAC_MODE)     += vsp/vsp_uac_fifo_manager.o

vsp_mode_$(CONFIG_VSP_HAS_FACTORY_MODE) += vsp/vsp_mode_factory.o

vsp_objs += $(vsp_mode_y)
