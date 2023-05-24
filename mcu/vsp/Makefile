#
# Voice Signal Preprocess
# Copyright (C) 2001-2019 NationalChip Co., Ltd
# ALL RIGHTS RESERVED!
#
# Makefile: VSP source list
#
#=================================================================================#

-include vsp/common/Makefile
-include vsp/hook/Makefile

vsp_objs += ${common_objs}
vsp_objs += ${hook_objs}

ifeq ($(CONFIG_MCU_ENABLE_CPU), y)
vsp_objs += vsp/vsp_main.o
else
vsp_objs += vsp/vsp_main_standalone.o
endif


vsp_objs += vsp/vsp_buffer.o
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
vsp_mode_$(CONFIG_VSP_HAS_PLC_MODE)     += vsp/vsp_uac_fifo_manager.o

ifeq ($(CONFIG_VSP_UAC_PROGRAM_STANDARD), y)
vsp_mode_$(CONFIG_VSP_HAS_UAC_MODE)     += vsp/vsp_mode_uac.o
endif
ifeq ($(CONFIG_VSP_UAC_PROGRAM_POROS), y)
vsp_mode_$(CONFIG_VSP_HAS_UAC_MODE)     += vsp/vsp_mode_uac_poros.o
endif
vsp_mode_$(CONFIG_VSP_HAS_UAC_MODE)     += vsp/vsp_uac_fifo_manager.o

vsp_mode_$(CONFIG_VSP_HAS_FACTORY_MODE) += vsp/vsp_mode_factory.o

vsp_mode_$(CONFIG_VSP_HAS_OTP_MODE)     += vsp/vsp_mode_otp.o


vsp_objs += $(vsp_mode_y)
