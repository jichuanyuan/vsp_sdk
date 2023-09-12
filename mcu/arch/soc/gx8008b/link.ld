/* Voice Signal Preprocess
 * Copyright (C) 2001-2020 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * link.ld: link description
 *
 */

#include <autoconf.h>
#include <board_config.h>

#define STAGE2_TEXT        *(.text*)
#define STAGE2_DATA        *(.data*)
#define STAGE2_RODATA      *(.rodata*)
#define STAGE2_SRAM_TEXT   *(.sram.text*)
#define STAGE2_SRAM_RODATA *(.sram.rodata*)
#define STAGE2_XIP_TEXT    *(.xip.text*)
#define STAGE2_XIP_RODATA  *(.xip.rodata*)

#ifdef CONFIG_MCU_ENABLE_BOOT_TOOL
#define BOOT_HEADER 0
#else
#define BOOT_HEADER 4
#endif

#ifdef CONFIG_MCU_ENABLE_JTAG_DEBUG
# define STAGE1_SRAM_TEXT_LMA
# define STAGE1_SRAM_DATA_LMA
# define STAGE2_XIP_TEXT_LMA
# define STAGE2_SRAM_TEXT_LMA
# define STAGE2_SRAM_DATA_LMA
#else
# define STAGE1_SRAM_TEXT_LMA  AT(0)
# define STAGE1_SRAM_DATA_LMA  AT(SIZEOF(.stage1_sram_text))
# ifdef CONFIG_MCU_ENABLE_XIP
#  define STAGE2_XIP_TEXT_LMA  AT(LENGTH(stage1_dram)-BOOT_HEADER)
#  define STAGE2_SRAM_TEXT_LMA AT(LENGTH(stage1_dram)-BOOT_HEADER+SIZEOF(.stage2_xip_text))
#  define STAGE2_SRAM_DATA_LMA AT(LENGTH(stage1_dram)-BOOT_HEADER+SIZEOF(.stage2_xip_text)+SIZEOF(.stage2_sram_text))
# else
#  define STAGE2_XIP_TEXT_LMA
#  define STAGE2_SRAM_TEXT_LMA AT(LENGTH(stage1_dram)-BOOT_HEADER)
#  define STAGE2_SRAM_DATA_LMA AT(LENGTH(stage1_dram)-BOOT_HEADER+SIZEOF(.stage2_sram_text))
# endif
#endif

ENTRY(boot_start);

MEMORY
{
    stage1_iram : ORIGIN = CONFIG_STAGE1_IRAM_BASE, LENGTH = CONFIG_STAGE1_IRAM_SIZE
    stage1_dram : ORIGIN = CONFIG_STAGE1_DRAM_BASE, LENGTH = CONFIG_STAGE1_DRAM_SIZE
    stage2_iram : ORIGIN = CONFIG_STAGE2_IRAM_BASE, LENGTH = CONFIG_STAGE2_IRAM_SIZE
    stage2_xip  : ORIGIN = CONFIG_STAGE2_XIP_BASE , LENGTH = CONFIG_STAGE2_XIP_SIZE
    stage2_dram : ORIGIN = CONFIG_STAGE2_DRAM_BASE, LENGTH = CONFIG_STAGE2_DRAM_SIZE
}

SECTIONS
{
    .stage1_sram_text : STAGE1_SRAM_TEXT_LMA
    {
        . = ALIGN(4);
        _stage1_sram_start_text_ = .;
        arch/mcu/csky/ck802/boot.o(.text*)
        boot/boot_*.o(.text*)
        CONFIG_BOARD_PATH/boot_board.o(.text*)

#ifdef CONFIG_MCU_ENABLE_BOOT_TOOL
        base/src/ctype.o(.text*)
        base/src/string.o(.text*)
        base/src/string.o(.sram.text*)
        base/src/div64.o(.text*)
        base/src/vsprintf.o(.text*)
        base/src/litelibc.o(.text*)

        drivers/counter/counter_delay.o(.text*)
        drivers/counter/counter_timer.o(.text*)
        drivers/intc/drv_intc.o(.text*)
        drivers/intc/drv_intc.o(.sram.text*)
        drivers/udc/core/udc_eva.o(.text*)
        drivers/udc/udc_comdev_config.o(.text*)
        drivers/udc/usbboot/usbboot.o(.text*)
        drivers/clock/clock.o(.text*)
# ifdef CONFIG_MCU_BUILD_SCHEMA_OPTIMIZED_SIZE
        *_csky_case_uqi.o(.text*)
        *_csky_case_uhi.o(.text*)
# endif
#endif

        arch/mcu/csky/ck802/boot.o(.rodata*)
        boot/boot_*.o(.rodata*)
        CONFIG_BOARD_PATH/boot_board.o(.rodata*)


#ifdef CONFIG_MCU_ENABLE_BOOT_TOOL
        base/src/ctype.o(.rodata*)
        base/src/string.o(.rodata*)
        base/src/div64.o(.rodata*)
        base/src/vsprintf.o(.rodata*)
        base/src/litelibc.o(.rodata*)

        drivers/counter/counter_delay.o(.rodata*)
        drivers/counter/counter_timer.o(.rodata*)
        drivers/intc/drv_intc.o(.rodata*)
        drivers/udc/core/udc_eva.o(.rodata*)
        drivers/udc/udc_comdev_config.o(.rodata*)
        drivers/udc/usbboot/usbboot.o(.rodata*)
        drivers/clock/clock.o(.rodata*)
#endif

        . = ALIGN(4);
        _stage1_sram_end_text = .;
    } > stage1_iram

    .dummy_for_stage1_sram_text_place_hold :
    {
        . += SIZEOF(.stage1_sram_text);
    } > stage1_dram

    .stage1_sram_data : STAGE1_SRAM_DATA_LMA
    {
        . = ALIGN(4);
        _stage1_sram_start_data_ = .;
        arch/mcu/csky/ck802/boot.o(.data*)
        boot/boot_*.o(.data*)
        CONFIG_BOARD_PATH/boot_board.o(.data*)

#ifdef CONFIG_MCU_ENABLE_BOOT_TOOL
        base/src/ctype.o(.data*)
        base/src/string.o(.data*)
        base/src/div64.o(.data*)
        base/src/vsprintf.o(.data*)
        base/src/litelibc.o(.data*)

        drivers/counter/counter_delay.o(.data*)
        drivers/counter/counter_timer.o(.data*)
        drivers/intc/drv_intc.o(.data*)
        drivers/udc/core/udc_eva.o(.data*)
        drivers/udc/udc_comdev_config.o(.data*)
        drivers/udc/usbboot/usbboot.o(.data*)
        drivers/clock/clock.o(.data*)
#endif

        . = ALIGN(4);
        _stage1_sram_end_data_ = .;
    } > stage1_dram

#ifdef CONFIG_MCU_ENABLE_XIP

    . = ALIGN(2048);
    .stage2_xip_text : STAGE2_XIP_TEXT_LMA
    {
        _stage2_xip_start_text_ = .;
    #if defined(CONFIG_MCU_DEFAULT_TEXT_IN_FLASH)
        *(EXCLUDE_FILE (arch/mcu/csky/ck802/main.o) .text*)
        STAGE2_XIP_TEXT
        STAGE2_RODATA
        STAGE2_XIP_RODATA
    #elif defined(CONFIG_MCU_DEFAULT_TEXT_IN_SRAM)
        STAGE2_XIP_TEXT
        STAGE2_XIP_RODATA
    #endif
        . = ALIGN(4);
        _stage2_xip_end_text_ = .;
    } > stage2_xip

    .dummy_for_stage2_xip_text_place_hold :
    {
        . += SIZEOF(.dummy_for_stage2_xip_text_place_hold);
    } > stage2_iram

    .stage2_sram_text ALIGN(4) : STAGE2_SRAM_TEXT_LMA
    {
        _stage2_sram_start_text_ = .;
        arch/mcu/csky/ck802/main.o(.text*)
    #if defined(CONFIG_MCU_DEFAULT_TEXT_IN_SRAM)
        STAGE2_TEXT
        STAGE2_SRAM_TEXT
        STAGE2_RODATA
        STAGE2_SRAM_RODATA
    #elif defined(CONFIG_MCU_DEFAULT_TEXT_IN_FLASH)
        STAGE2_SRAM_TEXT
        STAGE2_SRAM_RODATA
    #endif
        . = ALIGN(4);
        _stage2_sram_end_text_ = .;
    } > stage2_iram

    .dummy_for_stage2_sram_text_place_hold :
    {
        . += SIZEOF(.stage2_sram_text);
    } > stage2_dram

#ifdef CONFIG_MCU_ENABLE_JTAG_DEBUG
    .stage2_data :
#else
    .stage2_data ALIGN(4) : STAGE2_SRAM_DATA_LMA
#endif
    {
        _stage2_sram_start_data_ = .;
        STAGE2_DATA
        _stage2_sram_end_data_ = .;
    } > stage2_dram

#else /* CONFIG_MCU_ENABLE_XIP */

    . = ALIGN(2048);
    .stage2_sram_text : STAGE2_SRAM_TEXT_LMA
    {
        _stage2_sram_start_text_ = .;
        arch/mcu/csky/ck802/main.o(.text*)
        STAGE2_TEXT
        STAGE2_SRAM_TEXT
        STAGE2_XIP_TEXT
        STAGE2_RODATA
        STAGE2_SRAM_RODATA
        STAGE2_XIP_RODATA
        . = ALIGN(4);
        _stage2_sram_end_text_ = .;
    } > stage2_iram

    .dummy_for_stage2_sram_text_place_hold :
    {
        . += SIZEOF(.stage2_sram_text);
    } > stage2_dram

    .stage2_sram_data ALIGN(4) : STAGE2_SRAM_DATA_LMA
    {
        _stage2_sram_start_data_ = .;
        STAGE2_DATA
        _stage2_sram_end_data_ = .;
    } > stage2_dram

#endif /* CONFIG_MCU_ENABLE_XIP */

    . = ALIGN(4);
    .bss :
    {
        _start_bss_ = .;
        *(.bss)
        *(COMMON)
        . = ALIGN(4);
        _end_bss_ = .;
    } > stage2_dram
    .boot_switch :
    {
        _start_boot_switch_ = .;
        . += 4;
        . = ALIGN(4);
    } > stage2_dram
    .dummy_for_stage2_stack_hold :
    {
        _start_stack_section_ = .;
        . += CONFIG_MCU_MAIN_STACK_SIZE * 1024;
        _end_stack_section_ = .;
    } > stage2_dram
}

