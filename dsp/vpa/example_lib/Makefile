#
# Voice Signal Preprocess
# Copyright (C) 2001-2023 NationalChip Co., Ltd
# ALL RIGHTS RESERVED!
#
# Makefile: source list in dsp/vpa/example_lib
#
#=================================================================================#

ifeq ($(CONFIG_VSP_VPA_EXAMPLE_LIB), y)
SRC_DIR     = vpa/example_lib

-include $(SRC_DIR)/src/usr_alg/Makefile

LIBS        += -lusr_alg
LIB_DIR     += $(SRC_DIR)/lib/
INCLUDE_DIR += $(SRC_DIR)/include/

proc_objs	+= $(alg_objs)

proc_objs   += $(SRC_DIR)/src/vsp_algorithm.o
proc_objs   += $(SRC_DIR)/src/vsp_process.o

endif
