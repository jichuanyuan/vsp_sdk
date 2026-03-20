#
# Voice Signal Preprocess
# Copyright (C) 2001-2022 NationalChip Co., Ltd
# ALL RIGHTS RESERVED!
#
# Makefile: drivers/ source list
#
#=================================================================================#

# Amplifers
ifeq ($(CONFIG_MCU_ENABLE_LIBMAD), y)
CCFLAGS       += -DHAVE_CONFIG_H -DFPM_DEFAULT -DNDEBUG
LIBMAD_PRE     = 3rdparty/libmad-0.15.1b
INCLUDE_DIR   += $(LIBMAD_PRE)
3rdparty_objs += $(LIBMAD_PRE)/bit.o
3rdparty_objs += $(LIBMAD_PRE)/decoder.o
3rdparty_objs += $(LIBMAD_PRE)/fixed.o
3rdparty_objs += $(LIBMAD_PRE)/frame.o
3rdparty_objs += $(LIBMAD_PRE)/huffman.o
3rdparty_objs += $(LIBMAD_PRE)/layer12.o
3rdparty_objs += $(LIBMAD_PRE)/layer3.o
#3rdparty_objs += $(LIBMAD_PRE)/minimad.o
3rdparty_objs += $(LIBMAD_PRE)/stream.o
3rdparty_objs += $(LIBMAD_PRE)/synth.o
3rdparty_objs += $(LIBMAD_PRE)/timer.o
3rdparty_objs += $(LIBMAD_PRE)/version.o
#3rdparty_objs += $(LIBMAD_PRE)/test_mad.o
endif

ifeq ($(CONFIG_MCU_ENABLE_HELIX_MP3), y)
HELIX_MP3_PRE = 3rdparty/helix_mp3
SRC_FILES = $(wildcard $(HELIX_MP3_PRE)/real/*.c) $(wildcard $(HELIX_MP3_PRE)/*.c)
OBJ_FILES = $(SRC_FILES:.c=.o)
3rdparty_objs += $(OBJ_FILES)
INCLUDE_DIR   += $(HELIX_MP3_PRE)/pub
endif

ifeq ($(CONFIG_MCU_ENABLE_EASY_FLASH), y)
EASYFLASH_PRE  = 3rdparty/easyflash
3rdparty_objs += $(EASYFLASH_PRE)/port/ef_port.o
3rdparty_objs += $(EASYFLASH_PRE)/src/easyflash.o
3rdparty_objs += $(EASYFLASH_PRE)/src/ef_utils.o
3rdparty_objs += $(EASYFLASH_PRE)/src/ef_env.o
# 3rdparty_objs += $(EASYFLASH_PRE)/src/ef_env_legacy.o
# 3rdparty_objs += $(EASYFLASH_PRE)/src/ef_env_legacy_wl.o
# 3rdparty_objs += $(EASYFLASH_PRE)/src/ef_iap.o
ifeq ($(CONFIG_ENABLE_EF_USING_LOG), y)
3rdparty_objs += $(EASYFLASH_PRE)/src/ef_log.o
endif
endif

# ArcLib hb1688
ifeq ($(CONFIG_MCU_ENABLE_ARCLIB), y)
ARCLIB_PRE     = 3rdparty/ArcLib
INCLUDE_DIR   += $(ARCLIB_PRE)
LIBS          += -lArcLib -lgcc
LIB_DIR       += $(ARCLIB_PRE)
endif

# multi-button
ifeq ($(CONFIG_MCU_ENABLE_MULTI_BUTTON), y)
MULTIBUTTON_PRE      = 3rdparty/MultiButton
INCLUDE_DIR         += $(MULTIBUTTON_PRE)
3rdparty_objs       += $(MULTIBUTTON_PRE)/multi_button.o
endif

# easylogger
ifeq ($(CONFIG_MCU_ENABLE_EASY_LOGGER), y)
EASYLOGGER_PRE = 3rdparty/easylogger
3rdparty_objs += $(EASYLOGGER_PRE)/port/elog_port.o
3rdparty_objs += $(EASYLOGGER_PRE)/src/elog.o
3rdparty_objs += $(EASYLOGGER_PRE)/src/elog_utils.o
# 3rdparty_objs += $(EASYLOGGER_PRE)/src/elog_async.o
# 3rdparty_objs += $(EASYLOGGER_PRE)/src/elog_buf.o
3rdparty_objs += $(EASYLOGGER_PRE)/plugins/flash/elog_flash.o
3rdparty_objs += $(EASYLOGGER_PRE)/plugins/flash/elog_flash_port.o
endif

