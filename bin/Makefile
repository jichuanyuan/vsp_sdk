#
# Voice Signal Preprocess
# Copyright (C) 2001-2018 NationalChip Co., Ltd
# ALL RIGHTS RESERVED!
#
# Makefile: Firmware Binary Dumper
#
#=================================================================================#
# Toolchain Configurations

include ../.config

AR              = ar
AS              = as
CC              = gcc
LD              = ld
OBJCOPY         = objcopy
OBJDUMP         = objdump
NM              = nm
STRIP           = strip
READELF         = readelf -a

SHELL           = /bin/bash
MAKE            = make

#=================================================================================#
# Flags Configurations
#---------------------------------------------------------------------------------#
#       Optimization options (add to CCFLAGS ):
#       -O0 -g  = Level 0       no optimization, debug info is enabled
#       -O1     = Level 1       (incompatible with -g option (gebug info))
#       -O2     = Level 2       (incompatible with -g option)
#       -O3     = Level 3       (incompatible with -g option)
#---------------------------------------------------------------------------------#
# The pre-processor and compiler options.
CCFLAGS        += -std=gnu99 -Wall -Wundef -O2
ARFLAGS         = -rcs

#---------------------------------------------------------------------------------#

INCLUDE_DIR     = ../output
INCLUDE_DIR    += ../include

# The directories in which header files reside.
# If not specified, only the current directory will be serached.
INCLUDE_FLAGS   = $(addprefix -I , $(INCLUDE_DIR))
LIB_FLAGS       = $(addprefix -L , $(LIB_DIR))

#---------------------------------------------------------------------------------#

ASFLAGS        += $(INCLUDE_FLAGS)
CCFLAGS        += $(INCLUDE_FLAGS)
LDFLAGS        += $(LIB_FLAGS) $(LIBS)

#=================================================================================#
# Source List

dump_bin        = dump_dsp dump_mcu

all_objs        = $(lib_objs) $(test_objs)
all_deps        = $(subst .o,.d,$(all_objs))

drv_c           = $(subst .o,.c,$(vsp-objs))
drv_deps        = $(addprefix driver/,$(drv_c))

#=================================================================================#
# Build Rules

.PHONY: clean export help

all: clean build

build: prepare $(dump_bin) output/dsp.fw output/mcu.fw export

prepare:
	@echo [Preparing vsp/bin ...]
	@mkdir -p output

output/dsp.fw: output/dump_dsp
	@echo [Dump DSP $@]
	@$^ -o $@

output/mcu.fw: output/dump_mcu
	@echo [Dump MCU $@]
	@$^ -o $@

checkbin:
	@echo
	@-ls -l output

export: output/dsp.fw output/mcu.fw
	@echo "[Exporting $^]"
	@cp -f $^ ../output

#---------------------------------------------------------------------------------#
# Include dependance

ifeq ($(MAKECMDGOALS), clean)
NOT_INCLUDE_DEP = true
endif
ifeq ($(MAKECMDGOALS), help)
NOT_INCLUDE_DEP = true
endif
ifneq ($(NOT_INCLUDE_DEP), true)
-include $(all_deps)
endif

#---------------------------------------------------------------------------------#
# Common Build Rules

%.d:%.c
	@echo [$(CC) creating $@]
	@$(CC) $(CCFLAGS) -M $< > $@.$$$$;\
	sed 's,\(.*\)\.o[ :]*,$(shell dirname $@)/\1.o $@ : ,g' <$@.$$$$ > $@;\
	$(RM) $@.$$$$

%.o:%.c
	@echo [$(CC) compiling $@]
	@$(CC) $(CCFLAGS) -c $< -o $@

$(dump_bin):%:%.c
	@echo [$(CC) compiling $@]
	@$(CC) $(CCFLAGS) $< -o output/$@

%.o:%.S
	@echo [$(CC) assembling $@]
	@$(CC) $(ASFLAGS) -c $< -o $@

clean:
	@rm -f $(all_objs) $(all_deps)
	@rm -rf output
	@echo [Clean all]

help:
	@echo 'Generic Makefile for C/C++ Programs (GNU/linux makefile) version 0.1'
	@echo 'Copyright (C) 1991-2017 Nationalchip Co., Ltd'
	@echo
	@echo 'Usage: make [TARGET]'
	@echo 'TARGETS:'
	@echo '  all       compile and create elf files(.elf)'
	@echo '  clean     clean all objects and the executable file.'
	@echo '  help      print this message.'
	@echo
