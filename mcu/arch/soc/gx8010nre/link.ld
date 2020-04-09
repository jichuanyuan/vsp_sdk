/* Voice Signal Preprocess
 * Copyright (C) 2001-2020 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * link.ld: link description
 *
 */

#include <autoconf.h>
#include <board_config.h>

#ifdef CONFIG_MCU_ENABLE_JTAG_DEBUG
# define STAGE1_TEXT_LMA
# define STAGE1_DATA_LMA
# define STAGE2_TEXT_LMA
# define STAGE2_DATA_LMA
#else
# define STAGE1_TEXT_LMA AT(0)
# define STAGE1_DATA_LMA AT(SIZEOF(.stage1_text))
# define STAGE2_TEXT_LMA AT(LENGTH(stage1_dram)-4)
# define STAGE2_DATA_LMA AT(LENGTH(stage1_dram)-4+SIZEOF(.stage2_text))
#endif

ENTRY(boot_start);

MEMORY
{
    stage1_iram : ORIGIN = CONFIG_STAGE1_IRAM_BASE, LENGTH = CONFIG_STAGE1_IRAM_SIZE
    stage1_dram : ORIGIN = CONFIG_STAGE1_DRAM_BASE, LENGTH = CONFIG_STAGE1_DRAM_SIZE
    stage2_iram : ORIGIN = CONFIG_STAGE2_IRAM_BASE, LENGTH = CONFIG_STAGE2_IRAM_SIZE
    stage2_dram : ORIGIN = CONFIG_STAGE2_DRAM_BASE, LENGTH = CONFIG_STAGE2_DRAM_SIZE
}

SECTIONS
{
    .stage1_text : STAGE1_TEXT_LMA
    {
        . = ALIGN(4);
        _stage1_start_text_ = .;
        arch/mcu/csky/ck802/boot.o(.text*)
        boot/boot_*.o(.text*)
        CONFIG_BOARD_PATH/boot_board.o(.text*)

        arch/mcu/csky/ck802/boot.o(.rodata*)
        boot/boot_*.o(.rodata*)
        CONFIG_BOARD_PATH/boot_board.o(.rodata*)
        . = ALIGN(4);
        _stage1_end_text = .;
    } > stage1_iram

    .dummy_for_stage1_text_place_hold :
    {
        . += SIZEOF(.stage1_text);
    } > stage1_dram

    .stage1_data : STAGE1_DATA_LMA
    {
        . = ALIGN(4);
        _stage1_start_data_ = .;
        arch/mcu/csky/ck802/boot.o(.data*)
        boot/boot_*.o(.data*)
        CONFIG_BOARD_PATH/boot_board.o(.data*)
        . = ALIGN(4);
        _stage1_end_data_ = .;
    } > stage1_dram

    . = ALIGN(2048);
    .stage2_text : STAGE2_TEXT_LMA
    {
        _stage2_start_text_ = .;
        arch/mcu/csky/ck802/main.o(.text*)
        *(.text*)
        *(.sram.text*)
        *(.xip.text*)

        *(.rodata*)
        *(.sram.rodata*)
        *(.xip.rodata*)

        . = ALIGN(4);
        _stage2_end_text_ = .;
    } > stage2_iram

    .dummy_for_stage2_text_place_hold :
    {
        . += SIZEOF(.stage2_text);
    } > stage2_dram

    .stage2_data ALIGN(4) : STAGE2_DATA_LMA
    {
        _stage2_start_data_ = .;
        *(.data*)
        _stage2_end_data_ = .;
    } > stage2_dram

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
        . += CONFIG_MCU_MAIN_STACK_SIZE * 1024;
    } > stage2_dram
}
