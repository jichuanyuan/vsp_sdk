#
# Voice Signal Preprocess
# Copyright (C) 2001-2019 Nationalchip Co., Ltd
# ALL RIGHTS RESERVED!
#
# Makefile: VSP DSP Makefile
#
#=================================================================================#
# Toolchain Configurations

include ../.config

AR              = xt-ar
CC              = xt-xcc
CPP             = xt-xc++
OBJDUMP         = xt-objdump --disassemble
READELF         = xt-readelf -a
DUMPELF         = xt-dumpelf
STRIP           = xt-strip
GENLDSCRIPTS    = xt-genldscripts

RM              = rm -f
SHELL           = /bin/bash

#=================================================================================#
# Flags Configurations

XTENSA          = $(CONFIG_DSP_TOOLCHAIN_PATH)

XTENSA_CORE     = $(CONFIG_DSP_CORE_CONFIG)
XTENSA_SYSTEM   = $(XTENSA)/XtDevTools/install/builds/RG-2017.8-linux/$(XTENSA_CORE)/config

ifeq ($(CONFIG_DSP_ENABLE_XIP), y)
FLASH_MAP       := "./../mcu/boards/$(CONFIG_BOARD_VENDOR)/$(CONFIG_BOARD_MODEL)/flash_map.json"
DSP_FW_OFFSET   := $(shell ../scripts/decode_json.sh $(FLASH_MAP) "dsp.fw")
LSP_PATH        = arch/$(CONFIG_DSP_ARCH)/$(CONFIG_DSP_TYPE)/$(CONFIG_DSP_LSP_XIP)
else
LSP_PATH        = arch/$(CONFIG_DSP_ARCH)/$(CONFIG_DSP_TYPE)/$(CONFIG_DSP_LSP)
endif

ifeq ($(CONFIG_DSP_ENABLE_DDR), y)
LSP_PATH        = arch/$(CONFIG_DSP_ARCH)/$(CONFIG_DSP_TYPE)/$(CONFIG_DSP_LSP_DDR)
endif

LSP_FLAGS       = -mlsp=./output/lsp

CORE_FLAGS      = --xtensa-system=$(XTENSA_SYSTEM) --xtensa-core=$(XTENSA_CORE)
LDFLAGS         = $(CORE_FLAGS) $(LSP_FLAGS) -lstdc++ -lreftb -Wl,-gc-sections
CFLAGS          = $(CORE_FLAGS) -std=gnu99 -Wall -ffunction-sections -mlongcalls -mcoproc
CPPFLAGS        = $(CORE_FLAGS) -std=gnu++98 -Wall -ffunction-sections -fexceptions -mlongcalls -mcoproc

# The git version of dsp
DSP_VERSION     = `git describe --tags`
CFLAGS         += -DDSP_VERSION=\"$(DSP_VERSION)\"
CPPFLAGS       += -DDSP_VERSION=\"$(DSP_VERSION)\"

# The build time of dsp
BUILD_TIME      = $(shell date +"%Y-%m-%d,\ %H:%M:%S")
CFLAGS         += -DBUILD_TIME=\"$(BUILD_TIME)\"
CPPFLAGS       += -DBUILD_TIME=\"$(BUILD_TIME)\"

# Schema Flags
ifeq ($(CONFIG_DSP_BUILD_SCHEMA_DEBUG), y)
    CFLAGS     += -g
    CPPFLAGS   += -g
endif
ifeq ($(CONFIG_DSP_BUILD_SCHEMA_RELEASE), y)
    CFLAGS     += -O2
    CPPFLAGS   += -O2
endif
ifeq ($(CONFIG_DSP_BUILD_SCHEMA_OPTIMIZED), y)
    CFLAGS     += -O3 -LNO:simd
    CPPFLAGS   += -O3 -LNO:simd
endif

# Extra Flags
ifneq ($(CONFIG_DSP_EXTRA_COMPILE_FLAGS), "")
    CFLAGS     += $(CONFIG_DSP_EXTRA_COMPILE_FLAGS)
    CPPFLAGS   += $(CONFIG_DSP_EXTRA_COMPILE_FLAGS)
endif

INCLUDE_DIR     = ../include
INCLUDE_DIR    += include
INCLUDE_DIR    += arch/$(CONFIG_DSP_ARCH)/$(CONFIG_DSP_TYPE)/include

#---------------------------------------------------------------------------------#
ifneq ($(CONFIG_VSP_VPA_BINARY), y)

# Source List
include base/Makefile
include vsp/Makefile

endif

include vpa/*/Makefile

#---------------------------------------------------------------------------------#

LIBS           += -lhifi4-vfpu -lm
LIB_DIR        += lib/$(CONFIG_DSP_CORE_CONFIG) lib

INCLUDE_FLAGS   = $(addprefix -I , $(INCLUDE_DIR))
CFLAGS         += $(INCLUDE_FLAGS)
CPPFLAGS       += $(INCLUDE_FLAGS)

LIB_FLAGS       = $(addprefix -L , $(LIB_DIR))
LDFLAGS        += $(LIBS) $(LIB_FLAGS)

DUMPELF_FLAGS   = --width=64 --little-endian --default=0x0000000000000000

# The options used in archive as well as in any direct use of ar.
ARFLAGS         = -rcs

#---------------------------------------------------------------------------------#
# Flags for generating LSP
#
DSP_SRAM_SIZE   = $$(( $(CONFIG_DSP_SRAM_SIZE_KB) * 1024 ))
DSP_SRAM_BASE   = $$(( $(CONFIG_SOC_SRAM_SIZE_KB) * 1024 - $(DSP_SRAM_SIZE) ))
DSP_SRAM_END    = $$(( $(DSP_SRAM_BASE) + $(DSP_SRAM_SIZE) - 1 ))

LSP_CPP_FLAGS   = $(CFLAGS) -E -x assembler-with-cpp -P

LSP_CPP_FLAGS  += -DCONFIG_DSP_SRAM_BASE=$(shell printf "0x%x" $(DSP_SRAM_BASE))
LSP_CPP_FLAGS  += -DCONFIG_DSP_SRAM_SIZE=$(shell printf "0x%x" $(DSP_SRAM_SIZE))
LSP_CPP_FLAGS  += -DCONFIG_DSP_SRAM_END=$(shell printf "0x%x" $(DSP_SRAM_END))

ifeq ($(CONFIG_DSP_ENABLE_XIP), y)
#DSP_HEAD_SIZE is VSP_FIRMWARE_DSP_HEADER struct size.DSP_XIP_BASE must 64 align
DSP_HEADER_SIZE = 0x40
DSP_XIP_OFFSET  = 0x10000000
DSP_XIP_BASE    = $$(( $(DSP_FW_OFFSET) + $(DSP_HEADER_SIZE) + $(DSP_XIP_OFFSET) ))
DSP_XIP_SIZE    = $$(( $(CONFIG_DSP_XIP_SIZE_KB) * 1024 ))
DSP_XIP_END     = $$(( $(DSP_XIP_BASE) + $(DSP_XIP_SIZE) - 1 ))

LSP_CPP_FLAGS  += -DCONFIG_DSP_XIP_BASE=$(shell printf "0x%x" $(DSP_XIP_BASE))
LSP_CPP_FLAGS  += -DCONFIG_DSP_XIP_SIZE=$(shell printf "0x%x" $(DSP_XIP_SIZE))
LSP_CPP_FLAGS  += -DCONFIG_DSP_XIP_END=$(shell printf "0x%x" $(DSP_XIP_END))
endif

ifeq ($(CONFIG_DSP_ENABLE_DDR), y)
DSP_DDR_BASE    = $$(( $(CONFIG_DSP_LOAD_FRAM_DDR) ))
DSP_DDR_SIZE    = $$(( $(CONFIG_DSP_DDR_SIZE_KB) * 1024 ))
DSP_DDR_END     = $$(( $(DSP_DDR_BASE) + $(DSP_DDR_SIZE) - 1 ))

LSP_CPP_FLAGS  += -DCONFIG_DSP_DDR_BASE=$(shell printf "0x%x" $(DSP_DDR_BASE))
LSP_CPP_FLAGS  += -DCONFIG_DSP_DDR_SIZE=$(shell printf "0x%x" $(DSP_DDR_SIZE))
LSP_CPP_FLAGS  += -DCONFIG_DSP_DDR_END=$(shell printf "0x%x" $(DSP_DDR_END))
endif
#=================================================================================#

#lib_objs        = $(base_objs)
all_objs        = $(vsp_objs) $(base_objs) $(proc_objs)
all_deps        = $(subst .o,.d,$(all_objs))

#=================================================================================#
# Build Rules

.PHONY: clean export help

all: build

ifneq ($(CONFIG_VSP_VPA_BINARY), y)
build: prepare output/dsp.elf output/dsp.dump.txt output/dsp.info.txt export
else
build: export_bin
endif

prepare:
	@echo "[Preparing vsp/dsp ...]"
	@mkdir -p output/lsp
	@cp $(LSP_PATH)/* ./output/lsp -rf
	@$(CC) $(LSP_CPP_FLAGS) -o output/lsp/memmap.xmm output/lsp/memmap.xmm.h
	@$(GENLDSCRIPTS) $(CORE_FLAGS) -b ./output/lsp

output/dsp.elf: $(all_objs) output/lsp/memmap.xmm
	@echo "[$(CC) Linking $@]"
	@$(CPP) -o $@ $(all_objs) $(LDFLAGS) -Wl,-Map -Wl,$@.map
	@size $@

output/dsp.dump.txt: output/dsp.elf
	@$(OBJDUMP) $(CORE_FLAGS) -S $^ > $@

output/dsp.info.txt: output/dsp.elf
	@$(READELF) $^ > $@

output/dsp_ptcm.h: output/dsp.elf
	@echo "[$(DUMPELF) Dumping $@]"
	@$(DUMPELF) --base=$(CONFIG_DSP_PTCM_BASE) --size=$(CONFIG_DSP_PTCM_SIZE) $(DUMPELF_FLAGS) --full $^ > $@.txt
	@sed -e '1iconst long long dsp_ptcm[] = {' -e 's/^/0x/' -e 's/$$/,/' -e '$$a};' -e '/@/d' $@.txt > $@

output/dsp_dtcm.h: output/dsp.elf
	@echo "[$(DUMPELF) Dumping $@]"
	@$(DUMPELF) --base=$(CONFIG_DSP_DTCM_BASE) --size=$(CONFIG_DSP_DTCM_SIZE) $(DUMPELF_FLAGS) --full $^ > $@.txt
	@sed -e '1iconst long long dsp_dtcm[] = {' -e 's/^/0x/' -e 's/$$/,/' -e '$$a};' -e '/@/d' $@.txt > $@

output/dsp_sram.h: output/dsp.elf
	@echo "[$(DUMPELF) Dumping $@]"
	@$(DUMPELF) --base=$(DSP_SRAM_BASE) --size=$(DSP_SRAM_SIZE) $(DUMPELF_FLAGS) --sparse  $^ > $@.txt
	@sed -e '1iconst long long dsp_sram[] = {' -e 's/^/0x/' -e 's/$$/,/' -e '$$a};' -e '/@/d' $@.txt > $@

ifeq ($(CONFIG_DSP_ENABLE_XIP), y)
output/dsp_xip.h: output/dsp.elf
	@echo "[$(DUMPELF) Dumping $@]"
	@$(DUMPELF) --base=$(DSP_XIP_BASE) --size=$(DSP_XIP_SIZE) $(DUMPELF_FLAGS) --sparse  $^ > $@.txt
	@sed -e '1ilong long dsp_xip[] = {' -e 's/^/0x/' -e 's/$$/,/' -e '$$a};' -e '/@/d' $@.txt > $@
endif

ifeq ($(CONFIG_DSP_ENABLE_DDR), y)
output/dsp_ddr.h: output/dsp.elf
	@echo "[$(DUMPELF) Dumping $@]"
	@$(DUMPELF) --base=$(DSP_DDR_BASE) --size=$(DSP_DDR_SIZE) $(DUMPELF_FLAGS) --sparse  $^ > $@.txt
	@sed -e '1ilong long dsp_ddr[] = {' -e 's/^/0x/' -e 's/$$/,/' -e '$$a};' -e '/@/d' $@.txt > $@
endif

ifeq ($(CONFIG_DSP_ENABLE_XIP), y)
export: output/dsp_xip.h
endif
ifeq ($(CONFIG_DSP_ENABLE_DDR), y)
export: output/dsp_ddr.h
endif
export: output/dsp_ptcm.h output/dsp_dtcm.h output/dsp_sram.h output/dsp.elf
	@echo "[Exporting $^]"
	@cp -f $^ ../output

export_bin:
	@echo "[Exporting Binary]"
	@cp -f $(bin_file) ../output
	@touch ../output/dsp.elf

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

%.d:%.cpp
	@echo [$(CPP) creating $@]
	@$(CPP) $(CPPFLAGS) -M $< > $@.$$$$;\
		sed 's,\(.*\)\.o[ :]*,$(shell dirname $@)/\1.o $@ : ,g' <$@.$$$$ > $@;\
		$(RM) $@.$$$$

%.d:%.cc
	@echo [$(CPP) creating $@]
	@$(CPP) $(CPPFLAGS) -M $< > $@.$$$$;\
		sed 's,\(.*\)\.o[ :]*,$(shell dirname $@)/\1.o $@ : ,g' <$@.$$$$ > $@;\
		$(RM) $@.$$$$

%.d:%.c
	@echo [$(CC) creating $@]
	@$(CC) $(CFLAGS) -M $< > $@.$$$$;\
		sed 's,\(.*\)\.o[ :]*,$(shell dirname $@)/\1.o $@ : ,g' <$@.$$$$ > $@;\
		$(RM) $@.$$$$

%.o:%.cpp
	@echo [$(CPP) compiling $@]
	@$(CPP) $(CPPFLAGS) -c $< -o $@

%.o:%.cc
	@echo [$(CPP) compiling $@]
	@$(CPP) $(CPPFLAGS) -c $< -o $@

%.o:%.c
	@echo [$(CC) compiling $@]
	@$(CC) $(CFLAGS) -c $< -o $@

clean:
	@$(RM) $(all_objs) $(all_deps)
	@$(RM) -r output
	@echo "[clean done]"

help:
	@echo 'Makefile for Voice Signal Preprocess'
	@echo 'Copyright (C) 2001-2018 Nationalchip Co., Ltd'
	@echo 'ALL RIGHTS RESERVED!'
	@echo
	@echo 'Usage: make [TARGET]'
	@echo 'TARGETS:'
	@echo '  all       compile and create elf files(.elf)'
	@echo '  export    export output to ../output'
	@echo '  clean     clean all objects and the executable file.'
	@echo '  help      print this message.'
	@echo
