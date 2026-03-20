#
# Voice Signal Preprocess
# Copyright (C) 2001-2020 NationalChip Co., Ltd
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

ifeq ($(CONFIG_MCU_ENABLE_BOOT_TOOL), y)
dump_bin        = dump_dsp
else
dump_bin        = dump_dsp dump_mcu
endif

all_objs        = $(lib_objs) $(test_objs)
all_deps        = $(subst .o,.d,$(all_objs))

drv_c           = $(subst .o,.c,$(vsp-objs))
drv_deps        = $(addprefix driver/,$(drv_c))

#=================================================================================#
# Build Rules

.PHONY: clean export help

all: clean build

ifeq ($(CONFIG_MCU_ENABLE_BOOT_TOOL), y)
build: prepare $(dump_bin) output/dsp.fw export
else
build: prepare $(dump_bin) output/dsp.fw output/mcu.fw vsp.bin export
endif

prepare:
	@echo [Preparing vsp/bin ...]
	@mkdir -p output

output/dsp.fw: output/dump_dsp
	@echo [Dump DSP $@]
	@$^ -o $@
	@cp -f output/dsp.fw ../output

output/mcu.fw: output/dump_mcu
	@echo [Dump MCU $@]
	@$^ -o $@
	@cp -f output/mcu.fw ../output


IMAGE_VERSION               := $(shell cat ../mcu/boards/$(CONFIG_BOARD_VENDOR)/$(CONFIG_BOARD_MODEL)/image_version | \
                               awk -F . '{printf (lshift($$1, 16) + lshift($$2, 8) + $$3)}')

FLASH_MAP                   := "../mcu/boards/$(CONFIG_BOARD_VENDOR)/$(CONFIG_BOARD_MODEL)/flash_map.json"
FLAH_TOTAL_SIZE             := $(shell ../scripts/decode_json.sh $(FLASH_MAP) "flash_total_size")
FLAH_BLOCK_SIZE             := $(shell ../scripts/decode_json.sh $(FLASH_MAP) "flash_block_size")
MCU_NOR_BIN_OFFSET          := $(shell ../scripts/decode_json.sh $(FLASH_MAP) "mcu_nor.bin")
DSP_FW_OFFSET               := $(shell ../scripts/decode_json.sh $(FLASH_MAP) "dsp.fw")
IMAGE_INFO_OFFSET           := $(shell ../scripts/decode_json.sh $(FLASH_MAP) "imageinfo.bin")
MCU_MAIN_FACTORY_BIN_OFFSET := $(shell ../scripts/decode_json.sh $(FLASH_MAP) "mcu_main_factory.bin")
DSP_FACTORY_FW_OFFSET       := $(shell ../scripts/decode_json.sh $(FLASH_MAP) "dsp_factory.fw")
PROXY_OFFSET                := $(shell ../scripts/decode_json.sh $(FLASH_MAP) "proxy")
OEM_OFFSET                  := $(shell ../scripts/decode_json.sh $(FLASH_MAP) "oem")
# Get offset from flash_map.json, this file is necessary for vsp.bin
IS_INSIDE_WORK_TREE          = $(shell git rev-parse --is-inside-work-tree 2>/dev/null)

vsp.bin: output/dsp.fw
	@make -C ../tools/imageinfo mkimageinfo
	@rm -f output/ota.bin output/$@
	@echo "Start merge firmware to ota.bin and vsp.bin..."
	@echo
	@echo "---------------------------------------------------"
	@echo "| flash_total_size     " $(FLAH_TOTAL_SIZE)
	@echo "| flash_block_size     " $(FLAH_BLOCK_SIZE)
	@echo "| mcu_nor.bin          " $(MCU_NOR_BIN_OFFSET)
	@echo "| dsp.fw               " $(DSP_FW_OFFSET)
	@echo "| imageinfo.bin        " $(IMAGE_INFO_OFFSET)
	@echo "| mcu_main_factory.bin " $(MCU_MAIN_FACTORY_BIN_OFFSET)
	@echo "| dsp_factory.fw       " $(DSP_FACTORY_FW_OFFSET)
	@echo "| proxy                " $(PROXY_OFFSET)
	@echo "| oem                  " $(OEM_OFFSET)
	@echo "---------------------------------------------------"
	@echo
	@cp ../output/mcu_nor.bin ./output
	@../scripts/check_fw_size.sh output/mcu_nor.bin $$(($(MCU_NOR_BIN_OFFSET))) $$(($(DSP_FW_OFFSET)))
	@../scripts/mkimage.sh $$(($(IMAGE_INFO_OFFSET))) output/mcu_nor.bin $$(($(MCU_NOR_BIN_OFFSET))) output/ota.bin
	@../scripts/check_fw_size.sh output/dsp.fw $$(($(DSP_FW_OFFSET))) $$(($(IMAGE_INFO_OFFSET)))
	@../scripts/mkimage.sh $$(($(IMAGE_INFO_OFFSET))) output/dsp.fw $$(($(DSP_FW_OFFSET))) output/ota.bin
	@../tools/imageinfo/mkimageinfo -S $$(($(IMAGE_VERSION))) -f output/ota.bin -o output/imageinfo.bin
	@cat output/imageinfo.bin >> output/ota.bin
	@../scripts/mkimage.sh $$(($(FLAH_TOTAL_SIZE))) output/ota.bin 0 output/$@
    ifeq (../output/mcu_main_factory.bin,$(wildcard ../output/mcu_main_factory.bin))
    ifeq (../output/dsp_factory.fw,$(wildcard ../output/dsp_factory.fw))
	@cp ../output/mcu_main_factory.bin ../output/dsp_factory.fw ./output
	@../scripts/check_fw_size.sh output/mcu_main_factory.bin $$(($(MCU_MAIN_FACTORY_BIN_OFFSET))) $$(($(DSP_FACTORY_FW_OFFSET)))
	@../scripts/mkimage.sh $$(($(FLAH_TOTAL_SIZE))) ../output/mcu_main_factory.bin $$(($(MCU_MAIN_FACTORY_BIN_OFFSET))) output/$@
	@../scripts/check_fw_size.sh output/mcu_main_factory.bin $$(($(DSP_FACTORY_FW_OFFSET))) $$(($(PROXY_OFFSET)))
	@../scripts/mkimage.sh $$(($(FLAH_TOTAL_SIZE))) ../output/dsp_factory.fw $$(($(DSP_FACTORY_FW_OFFSET))) output/$@
    else
	@echo " _____________________________Warning__________________________________ "
	@echo "|Can not find dsp_factory.fw, vsp.bin is without factory firmware.     |"
	@echo " ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^ "
    endif
    else
	@echo " _____________________________Warning__________________________________ "
	@echo "|Can not find mcu_main_factory.bin, vsp.bin is without factory Firmware|"
	@echo " ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^ "
    endif
	@cp vsp_zip_readme.md output/README.md
    ifeq ($(IS_INSIDE_WORK_TREE), true)
	@git rev-parse HEAD >> output/README.md
	@echo "branch info:" >> output/README.md
	@git branch -v | awk '/\*/' >> output/README.md
    else
	@echo "Unknown git repository, can not find git info." >> output/README.md
    endif
	@echo "pc info:" >> output/README.md
	@echo $$USER >> output/README.md
	@pwd >> output/README.md
	@echo "time:" >> output/README.md
	@date >>  output/README.md
	@echo >>  output/README.md
	@rm -f ./output/vsp.zip
	@zip -q -j ./output/vsp.zip ../output/mcu_nor.bin ./output/dsp.fw ./output/vsp.bin ../mcu/boards/$(CONFIG_BOARD_VENDOR)/$(CONFIG_BOARD_MODEL)/flash_map.json ../.config ./output/README.md
	@cp $(FLASH_MAP) ../output
	@echo "---------------------------------------------------"
	@ls -l output/ota.bin
	@ls -l output/$@
	@ls -l output/vsp.zip
	@echo "---------------------------------------------------Done"
	@echo

checkbin:
	@echo
	@-ls -l output

ifeq ($(CONFIG_MCU_ENABLE_BOOT_TOOL), y)
export: output/dsp.fw
else
export: output/dsp.fw output/mcu.fw output/vsp.bin output/ota.bin output/vsp.zip
endif
	@echo "[Exporting $^]"
	@cp -f $^ ../output

clean:
	@rm output -rf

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
