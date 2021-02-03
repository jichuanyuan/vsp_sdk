#
# Voice Signal Preprocess
# Copyright (C) 2001-2020 NationalChip Co., Ltd
# ALL RIGHTS RESERVED!
#
# Makefile: CPU Top Makefile
#
#=================================================================================#
# Toolchain Configurations

include ../.config

ifeq ($(CONFIG_CPU_ARCH), "arm")
    ARCH = arm
    ifeq ($(CONFIG_CPU_TOOLCHAIN_OPENWRT), y)
        CROSS_COMPILE = "arm-openwrt-linux-"
    endif
    ifeq ($(CONFIG_CPU_TOOLCHAIN_GNUEABIHF), y)
        CROSS_COMPILE = "arm-linux-gnueabihf-"
    endif
    ifeq ($(CONFIG_CPU_TOOLCHAIN_OTHER), y)
        CROSS_COMPILE = $(CONFIG_CPU_TOOLCHAIN_OTHER_PREFIX)
    endif
else
    $(error Unsupport CPU_ARCH)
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
CCFLAGS        += -std=gnu99 -Wall -Wundef

ifeq ($(CONFIG_CPU_ENABLE_DEBUG), y)
    CCFLAGS    += -O0 -g
else
    CCFLAGS    += -O2
endif

# The options used in archive as well as in any direct use of ar.
ARFLAGS         = -rcs

# Compile mode option for demo in test directory
ifneq ($(CONFIG_CPU_EXTRA_COMPILE_FLAGS), "")
    CCFLAGS    +=  $(CONFIG_CPU_EXTRA_COMPILE_FLAGS)
endif

#---------------------------------------------------------------------------------#

INCLUDE_DIR     = ../include
INCLUDE_DIR    += include

#ifeq ($(CONFIG_CPU_LINK_DSP_FIRMWARE), y)
#    INCLUDE_DIR    += ../output
#endif

LIB_DIR        += lib
LIBS           += -lolab_vma
LIBS           += -lm
ifeq ($(CONFIG_CPU_TOOLCHAIN_OTHER), y)
LIBS           += -lgx_logfbank_android.a
else
LIBS           += -lgx_logfbank
endif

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

-include test/Makefile
-include driver/Makefile
-include test/olab_vma/Makefile

lib_objs        = $(vsp_objs)

all_objs        = $(lib_objs) $(test_objs)
all_deps        = $(subst .o,.d,$(all_objs))
vma_deps        = $(subst .o,.d,$(vma_objs))

drv_c           = $(subst .o,.c,$(vsp-objs))
drv_deps        = $(addprefix driver/,$(drv_c))

inc_deps        = ../include/vsp_led.h ../include/vsp_ioctl.h
inc_deps       += ../include/vsp_message.h ../include/vsp_context.h
inc_deps       += ../include/autoconf.h

#=================================================================================#
# Build Rules

.PHONY: clean export help

all: build

build: prepare output/vsp.ko $(test_bin) export
olab_vma: prepare lib/libolab_vma.a $(gx_api_test_bin)

prepare:
	@echo [Preparing vsp/cpu ...]
	@mkdir -p output

$(inc_deps):

output/vsp.ko: $(drv_deps) ../output/dsp.elf $(inc_deps)
	@echo [Building $@]
	@$(MAKE) ARCH=$(ARCH) CROSS_COMPILE=$(CROSS_COMPILE) -C $(CONFIG_CPU_KERNEL_PATH) SUBDIRS=`pwd`/driver
	@cp driver/vsp.ko output/vsp.ko

lib/libolab_vma.a: $(vma_deps) $(vma_objs)
	@echo [$(AR) archiving $@]
	@$(AR) $(ARFLAGS) $@ $^
#output/libvsp.a: $(lib_objs)
#    @echo [$(AR) archiving $@]
#    @$(AR) $(ARFLAGS) $@ $^

checkbin:
	@echo
	@-ls -l output

export: output/vsp.ko output/vspdump output/loaddsp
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

$(test_bin):%:test/%.c
	@echo [$(CC) compiling $@]
	@$(CC) $(CCFLAGS) $< -o output/$@

$(gx_api_test_bin):%:test/olab_vma/%.c
	@echo [$(CC) compiling $@]
	@$(CC) $(CCFLAGS) $< -L $(LIB_DIR) $(LIBS) -o output/$@

%.o:%.S
	@echo [$(CC) assembling $@]
	@$(CC) $(ASFLAGS) -c $< -o $@

clean:
	@rm -f $(all_objs) $(all_deps) $(vma_deps) $(vma_objs)
	@$(MAKE) ARCH=$(ARCH) CROSS_COMPILE=$(CROSS_COMPILE) -C $(CONFIG_CPU_KERNEL_PATH) SUBDIRS=`pwd`/driver clean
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
