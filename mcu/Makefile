#
# Voice Signal Preprocess
# Copyright (C) 2001-2020 NationalChip Co., Ltd
# ALL RIGHTS RESERVED!
#
# Makefile: MCU Top Makefile
#
#=================================================================================#
# Toolchain Configurations

include ../.config

ifeq ($(CONFIG_MCU_ARCH), "csky")
    CROSS_COMPILE   = csky-abiv2-elf-
else
    $(error Unspport MCU_ARCH)
endif

AR              = $(CROSS_COMPILE)ar
AS              = $(CROSS_COMPILE)as
CC              = $(CROSS_COMPILE)gcc
LD              = $(CROSS_COMPILE)ld
OBJCOPY         = $(CROSS_COMPILE)objcopy
OBJDUMP         = $(CROSS_COMPILE)objdump
NM              = $(CROSS_COMPILE)nm
STRIP           = $(CROSS_COMPILE)strip
READELF         = $(CROSS_COMPILE)readelf -a

SHELL           = /bin/bash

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

ifeq ($(CONFIG_MCU_TYPE), "ck802")
    CCFLAGS     = -mcpu=ck802 -Wpointer-arith -Wundef -Wall -Wundef \
                  -Wstrict-prototypes -pipe -fno-builtin -std=gnu99 \
                  -fstrict-volatile-bitfields

    ASFLAGS     = -mcpu=ck802 -Wa,--defsym=ck802=1 -EL
else
    $(error Unspport MCU_TYPE)
endif

# Schema Flags
ifeq ($(CONFIG_MCU_BUILD_SCHEMA_DEBUG), y)
    CCFLAGS    += -O0 -g
endif
ifeq ($(CONFIG_MCU_BUILD_SCHEMA_RELEASE), y)
    CCFLAGS    += -O2
endif
ifeq ($(CONFIG_MCU_BUILD_SCHEMA_OPTIMIZED_SPEED), y)
    CCFLAGS    += -O3
endif
ifeq ($(CONFIG_MCU_BUILD_SCHEMA_OPTIMIZED_SIZE), y)
    CCFLAGS    += -Os
endif

# The git version of mcu
IS_INSIDE_WORK_TREE = $(shell git rev-parse --is-inside-work-tree 2>/dev/null)
ifeq ($(IS_INSIDE_WORK_TREE), true)
    MCU_VERSION = "$(shell git describe --dirty --always --tags)"
else
    MCU_VERSION = "Unknown"
endif
CCFLAGS        += -DMCU_VERSION=\"$(MCU_VERSION)\"
ASFLAGS        += -DMCU_VERSION=\"$(MCU_VERSION)\"

# Get flash map for gx8008/gx8008b/gx8008c
ifneq ($(CONFIG_MCU_ENABLE_CPU), y)
FLASH_MAP               := "./boards/$(CONFIG_BOARD_VENDOR)/$(CONFIG_BOARD_MODEL)/flash_map.json"
FLAH_TOTAL_SIZE         := $(shell ../scripts/decode_json.sh $(FLASH_MAP) "flash_total_size")
FLAH_BLOCK_SIZE         := $(shell ../scripts/decode_json.sh $(FLASH_MAP) "flash_block_size")
USER_STORAGE_OFFSET     := $(shell ../scripts/decode_json.sh $(FLASH_MAP) "user_storage")
PROXY_OFFSET            := $(shell ../scripts/decode_json.sh $(FLASH_MAP) "proxy")
DSP_FW_OFFSET           := $(shell ../scripts/decode_json.sh $(FLASH_MAP) "dsp.fw")
IMAGE_INFO_OFFSET       := $(shell ../scripts/decode_json.sh $(FLASH_MAP) "imageinfo.bin")
DSP_FACTORY_FW_OFFSET   := $(shell ../scripts/decode_json.sh $(FLASH_MAP) "dsp_factory.fw")
OEM_OFFSET              := $(shell ../scripts/decode_json.sh $(FLASH_MAP) "oem")

CCFLAGS += -DFLASH_TOTAL_SIZE=$(FLAH_TOTAL_SIZE)
CCFLAGS += -DFLASH_BLOCK_SIZE=$(FLAH_BLOCK_SIZE)
CCFLAGS += -DUSER_STORAGE_OFFSET=$(USER_STORAGE_OFFSET)
CCFLAGS += -DPROXY_OFFSET=$(PROXY_OFFSET)
CCFLAGS += -DDSP_FW_OFFSET=$(DSP_FW_OFFSET)
CCFLAGS += -DIMAGE_INFO_OFFSET=$(IMAGE_INFO_OFFSET)
CCFLAGS += -DDSP_FACTORY_FW_OFFSET=$(DSP_FACTORY_FW_OFFSET)
CCFLAGS += -DOEM_OFFSET=$(OEM_OFFSET)
endif

# The build time of mcu
BUILD_TIME      = $(shell date +"%Y-%m-%d,\ %H:%M:%S")
CCFLAGS        += -DBUILD_TIME=\"$(BUILD_TIME)\"

# The options used in linking as well as in any direct use of ld.
LDFLAGS         = -nostdlib -EL

# The options used in archive as well as in any direct use of ar.
ARFLAGS         = -rcs

ifneq ($(CONFIG_MCU_ENABLE_JTAG_DEBUG), y)
    CCFLAGS    += -ffunction-sections
    LDFLAGS    += --gc-sections
endif

#---------------------------------------------------------------------------------#

INCLUDE_DIR     = ../include
INCLUDE_DIR    += arch/soc/$(CONFIG_SOC_MODEL)/include
INCLUDE_DIR    += boards/$(CONFIG_BOARD_VENDOR)/$(CONFIG_BOARD_MODEL)/include
INCLUDE_DIR    += include
INCLUDE_DIR    += base/include
ifeq ($(CONFIG_MCU_ENABLE_EASY_FLASH), y)
INCLUDE_DIR    += 3rdparty/easyflash/inc
endif

ifeq ($(CONFIG_MCU_ENABLE_EASY_LOGGER), y)
INCLUDE_DIR    += 3rdparty/easylogger/inc
INCLUDE_DIR    += 3rdparty/easylogger/plugins/flash
endif

ifeq ($(CONFIG_MCU_LINK_DSP_FIRMWARE), y)
INCLUDE_DIR    += ../output
endif

LIBS            = -lgcc
LIB_DIR         = lib $(shell $(CC) -print-file-name=ck802)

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

include arch/Makefile
include boot/Makefile
include base/Makefile
include drivers/Makefile
include boards/Makefile
include vsp/Makefile
include 3rdparty/Makefile

lib_objs        = $(dev_objs) $(base_objs) $(boot_objs) $(3rdparty_objs)

all_objs        = $(vsp_objs) $(uac_objs) $(lib_objs) $(otp_objs) $(snpu_objs)
all_deps        = $(subst .o,.d,$(all_objs))

#=================================================================================#
# Build Rules

.PHONY: clean export help

all: build

build: prepare lib/libotp.a lib/libuac.a output/libmcu.a output/mcu.elf output/mcu.info.txt output/mcu.dump.txt

ifneq ($(CONFIG_GX8008B), y)
build: lib/libsnpu.a
endif

ifneq ($(CONFIG_MCU_ENABLE_JTAG_DEBUG), y)
ifeq ($(CONFIG_MCU_ENABLE_BOOT_TOOL), y)
build: output/mcu.boot
else
build: output/mcu.bin
endif
endif

build: export

prepare:
	@echo [Preparing vsp/mcu ...]
	@mkdir -p output
	@$(CC) $(CCFLAGS) -E -x assembler-with-cpp -P -o output/mcu.ld arch/soc/$(CONFIG_SOC_MODEL)/link.ld

ifdef snpu_objs
lib/libsnpu.a: $(snpu_objs)
	@echo [$(AR) archiving $@]
	@$(AR) $(ARFLAGS) $@ $^
endif

ifdef otp_objs
lib/libotp.a: $(otp_objs)
	@echo [$(AR) archiving $@]
	@$(AR) $(ARFLAGS) $@ $^
endif

ifdef uac_objs
lib/libuac.a: $(uac_objs)
	@echo [$(AR) archiving $@]
	@$(AR) $(ARFLAGS) $@ $^
endif

output/libmcu.a: $(lib_objs)
	@echo [$(AR) archiving $@]
	@$(AR) $(ARFLAGS) $@ $^

ifeq ($(CONFIG_GX8008B), y)
output/mcu.elf: output/mcu.ld $(all_objs) lib/libotp.a lib/libuac.a
else
output/mcu.elf: output/mcu.ld $(all_objs) lib/libotp.a lib/libuac.a lib/libsnpu.a
endif
	@echo [$(LD) linking $@]
	@$(LD) -o $@ -T $^ $(LDFLAGS)
	@size $@

#---------------------------------------------------------------------------------#
BOOTLOADER_MAGIC_NAND='BB55BB55'
BOOTLOADER_MAGIC_NOR='AA55AA55'
BOOTLOADER_MAGIC_UART='08800101'
LONG=$(INT)$(INT)
INT='00000000'
CHAR='00'
CONFIG_BOOT_DELAY=0
CONFIG_BOOT_HEADER_SERIAL_BAUD_RATE=7
CONFIG_STAGE1_SRAM_SIZE=0x8000
TMP=$(shell printf "%04x" $(CONFIG_BOOT_DELAY))
BOOT_DELAY=$(shell echo $(TMP) | cut -b 3-4)$(shell echo $(TMP) | cut -b 1-2)
BOOT_HEAD_SERIAL_BAUD_RATE=$(shell printf "%02x" $(CONFIG_BOOT_HEADER_SERIAL_BAUD_RATE))
BOOT_HEAD_STAGE1_SIZE=$(shell printf "%08x" $(CONFIG_STAGE1_SRAM_SIZE))
BOOT_HEAD_UART=$(BOOTLOADER_MAGIC_UART)$(BOOT_DELAY)$(BOOT_HEAD_SERIAL_BAUD_RATE)$(CHAR)$(BOOT_HEAD_STAGE1_SIZE)$(INT)$(LONG)$(LONG)
PATCH_BOOT_STAGE2_CMD=0xffff0001

ifeq ($(CONFIG_GX8008B), y)
    SOC_STAGE1_SIZE=0x4000
else
    SOC_STAGE1_SIZE=0x8000
endif

# 生成经过CRC校验的bin文件
# $1 name (spi_nor/spi_nand/boot......)
# $2 boot_head
# $3 stage1备份的数量，spi_nand备份4份
# $4 目标文件的名称
define CREATE_MCU
	@gcc scripts/loader_write.c -o loader_write
	@mkdir -p output/$1
	@sed '1i$2' output/TEMP_FILE1 > output/TEMP_FILE2
	@xxd -r -c4 -p output/TEMP_FILE2 > tmp.bin
	@./loader_write tmp.bin output/$1/$4 4 $(SOC_STAGE1_SIZE) $3
	@rm -rf tmp.bin loader_write
endef

# 生成经过CRC校验的boot文件
# $1 name (boot)
# $2 boot_head
# S3 header_len
# $4 stage1备份的数量
# $5 目标文件的名称
define CREATE_BOOT
	@gcc scripts/loader_write.c -o loader_write
	@mkdir -p output/$1
	@xxd -r -c4 -p output/TEMP_FILE1 > tmp.bin
	@./loader_write tmp.bin output/TEMP_FILE2 $3 $(CONFIG_STAGE1_SRAM_SIZE) $4
	@xxd -c4 -p output/TEMP_FILE2 > output/TEMP_FILE3
	@sed '1i$2' output/TEMP_FILE3 > output/TEMP_FILE4
	@xxd -r -c4 -p output/TEMP_FILE4 > output/$1/$5
	@gcc scripts/patch_boot.c -o patch_boot
	@./patch_boot output/$1/$5 $(PATCH_BOOT_STAGE2_CMD)
	rm patch_boot tmp.bin loader_write
endef

output/mcu.bin: output/mcu.elf
	@echo [$(OBJCOPY) dump $@]
	@$(OBJCOPY) -O binary --remove-section=.dummy_for_stage1_text_place_hold --remove-section=.dummy_for_stage2_text_place_hold $< $@
	@xxd -c4 -p $@ > output/TEMP_FILE1
	@$(call CREATE_MCU,"spi_nor",$(BOOTLOADER_MAGIC_NOR),1,"mcu_nor.bin")
	@$(call CREATE_MCU,"spi_nand",$(BOOTLOADER_MAGIC_NAND),4,"mcu_nand.bin")
	@$(call CREATE_MCU,"main",$(BOOTLOADER_MAGIC_NOR),0,"mcu_main.bin")
	@cd output/main;xxd -i mcu_main.bin > mcu_main.h;cd -
	@rm -rf output/TEMP_FILE* $@

output/mcu.dump.txt: output/mcu.elf
	@echo [$(OBJDUMP) disassemble $^]
	@$(OBJDUMP) -Sa $^ > $@

output/mcu.info.txt: output/mcu.elf
	@echo [$(READELF) dump sections $^]
	@$(READELF) $^ > $@

output/mcu.boot: output/mcu.elf
	@echo [$(OBJCOPY) dump $@]
	@$(OBJCOPY) -O binary --remove-section=.dummy_for_stage1_text_place_hold --remove-section=.dummy_for_stage2_text_place_hold $< $@
	@xxd -c4 -p $@ > output/TEMP_FILE1
	@$(call CREATE_BOOT,"boot",$(BOOT_HEAD_UART),0,1,"mcu.boot")
	@rm -rf output/TEMP_FILE* $@

ifeq ($(CONFIG_MCU_ENABLE_JTAG_DEBUG), y)
export: output/mcu.elf
else
ifeq ($(CONFIG_MCU_ENABLE_BOOT_TOOL), y)
export: output/mcu.elf output/boot/mcu.boot
else
export: output/mcu.elf output/spi_nor/mcu_nor.bin output/spi_nand/mcu_nand.bin output/main/mcu_main.bin output/main/mcu_main.h
endif
endif
	@echo "[Exporting $^]"
	@cp -f $^ ../output

checkbin:
	@echo
	@-ls -l output/* | awk '{ print $$9 ":\t" $$5 }'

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

%.d:%.S
	@echo [$(CC) creating $@]
	@$(CC) $(CCFLAGS) -M $< > $@.$$$$;\
	sed 's,\(.*\)\.o[ :]*,$(shell dirname $@)/\1.o $@ : ,g' <$@.$$$$ > $@;\
	$(RM) $@.$$$$

%.o:%.c
	@echo [$(CC) compiling $@]
	@$(CC) $(CCFLAGS) -c $< -o $@

%.o:%.S
	@echo [$(CC) assembling $@]
	@$(CC) $(ASFLAGS) -c $< -o $@

clean:
	@rm -f $(all_objs) $(all_deps) $(snpu_objs)
	@rm -rf output
	@echo [Clean all]

help:
	@echo 'Generic Makefile for C/C++ Programs (GNU/linux makefile) version 0.1'
	@echo 'Copyright (C) 2001-2018 NationalChip Co., Ltd'
	@echo 'ALL RIGHTS RESERVED!'
	@echo
	@echo 'Usage: make [TARGET]'
	@echo 'TARGETS:'
	@echo '  all       compile and create elf files(.elf)'
	@echo '  clean     clean all objects and the executable file.'
	@echo '  help      print this message.'
	@echo
