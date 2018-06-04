#
# Voice Signal Preprocess
# Copyright (C) 1991-2017 Nationalchip Co., Ltd
#
# Makefile: source list in dsp/example
#
#=================================================================================#

ifneq ($(VSP_PROCESS_IMPLEMENTED), true)
VSP_PROCESS_IMPLEMENTED = true

include example/src/Makefile
include example/base/Makefile

INCLUDE_DIR += example/include
#LIB_DIR     += example/lib

proc_objs   += $(algorithm_objs)
proc_objs   += $(malloc_objs)
proc_objs   += $(test_objs)
proc_objs   += example/src/vsp_algorithm_implement.o
proc_objs   += example/src/vsp_process.o

endif
