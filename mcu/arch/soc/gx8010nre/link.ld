/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * link.ld: link description
 *
 */

#include <autoconf.h>
#include <board_config.h>

ENTRY(ResetEntry);

MEMORY
{
    stage1_iram : ORIGIN = CONFIG_STAGE1_IRAM_BASE, LENGTH = CONFIG_STAGE1_IRAM_SIZE
    stage1_dram : ORIGIN = CONFIG_STAGE1_DRAM_BASE, LENGTH = CONFIG_STAGE1_DRAM_SIZE
    stage2_iram : ORIGIN = CONFIG_STAGE2_IRAM_BASE, LENGTH = CONFIG_STAGE2_IRAM_SIZE
    stage2_dram : ORIGIN = CONFIG_STAGE2_DRAM_BASE, LENGTH = CONFIG_STAGE2_DRAM_SIZE
}

SECTIONS
{

#ifdef CONFIG_MCU_ENABLE_JTAG_DEBUG
    .stage1_text :
#else
    .stage1_text : AT(0)
#endif
    {
        . = ALIGN(4);
        _stage1_start_text_ = .;
        arch/mcu/csky/ck802/boot.o(.text*)
        boot/boot.o(.text*)
        boot/boot_uart.o(.text*)
        boot/boot_spi.o(.text*)
        boot/boot_spi_nor.o(.text*)
        boot/boot_spi_nand.o(.text*)
        CONFIG_BOARD_PATH/boot_board.o(.text*)

        arch/mcu/csky/ck802/boot.o(.rodata*)
        boot/boot.o(.rodata*)
        boot/boot_uart.o(.rodata*)
        boot/boot_spi.o(.rodata*)
        boot/boot_spi_nor.o(.rodata*)
        boot/boot_spi_nand.o(.rodata*)
        CONFIG_BOARD_PATH/boot_board.o(.rodata*)
        . = ALIGN(4);
        _stage1_end_text = .;
    } > stage1_iram

    .dummy_for_stage1_text_place_hold :
    {
        . += SIZEOF(.stage1_text);
    } > stage1_dram

#ifdef CONFIG_MCU_ENABLE_JTAG_DEBUG
    .stage1_data :
#else
    .stage1_data : AT(SIZEOF(.stage1_text))
#endif
    {
        . = ALIGN(4);
        _stage1_start_data_ = .;
        arch/mcu/csky/ck802/boot.o(.data*)
        boot/boot.o(.data*)
        boot/boot_uart.o(.data*)
        boot/boot_spi.o(.data*)
        boot/boot_spi_nor.o(.data*)
        boot/boot_spi_nand.o(.data*)
        CONFIG_BOARD_PATH/boot_board.o(.data*)
        . = ALIGN(4);
        _stage1_end_data_ = .;
    } > stage1_dram

    . = ALIGN(2048);
#ifdef CONFIG_MCU_ENABLE_JTAG_DEBUG
    .stage2_text :
#else
    .stage2_text : AT(LENGTH(stage1_dram)-4)
#endif
    {
        _stage2_start_text_ = .;
        arch/mcu/csky/ck802/main.o(.text*)
        *(.text*)
        *(.rodata*)
        . = ALIGN(4);
        _stage2_end_text_ = .;
    } > stage2_iram

    .dummy_for_stage2_text_place_hold :
    {
        . += SIZEOF(.stage2_text);
    } > stage2_dram

#ifdef CONFIG_MCU_ENABLE_JTAG_DEBUG
    .stage2_data :
#else
    .stage2_data : AT(LENGTH(stage1_dram)-4+SIZEOF(.stage2_text))
#endif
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
}
