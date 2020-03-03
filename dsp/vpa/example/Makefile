#
# Voice Signal Preprocess
# Copyright (C) 2001-2018 NationalChip Co., Ltd
# ALL RIGHTS RESERVED!
#
# Makefile: source list in dsp/vpa/example
#
#=================================================================================#

ifeq ($(CONFIG_VSP_VPA_EXAMPLE), y)

include vpa/example/src/Makefile
include vpa/example/base/Makefile

INCLUDE_DIR += vpa/example/include
LIB_DIR     += output vpa/example/lib
LIBS        += -lkws

proc_objs   += $(algorithm_objs)
proc_objs   += $(malloc_objs)
proc_objs   += $(vector_objs)
proc_objs   += $(test_objs)

proc_objs   += vpa/example/src/vsp_algorithm.o
proc_objs   += vpa/example/src/vsp_process.o

endif
