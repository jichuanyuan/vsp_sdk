/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED
 *
 * boot_uart.c: VSP Boot Main Function
 *
 */

#include <autoconf.h>
#include <base_addr.h>
#include <board_config.h>
#include <common.h>
#include <cpu_regs.h>
#include <misc_regs.h>

#include "boot.h"

unsigned int spl_boot_device(void)
{
	volatile struct leo_boot_mode *mode;

	mode = (volatile struct leo_boot_mode *)MISC_REG_BOOT_MODE;

	if(mode->boot_spi == BOOT_MODE_SPI_NAND)
		return BOOT_DEVICE_SPINAND;
	else if(mode->boot_spi == BOOT_MODE_SPI_NOR_3B||\
		mode->boot_spi == BOOT_MODE_SPI_NOR_4B)
		return BOOT_DEVICE_NOR;
	else if(mode->boot_uart == BOOT_MODE_UART)
		return BOOT_DEVICE_UART;
	else if(mode->boot_usb == BOOT_MODE_USB_HIGH)
		return BOOT_DEVICE_USB_HIGH;
	else if(mode->boot_usb == BOOT_MODE_USB_FULL)
		return BOOT_DEVICE_USB_FULL;

#ifdef CONFIG_MCU_SPL_RAM_SUPPORT
	return BOOT_DEVICE_RAM;
#endif

#ifdef CONFIG_MCU_SPL_MMC_SUPPORT
	return BOOT_DEVICE_MMC;
#endif
	return -1;
}

#ifdef CONFIG_MCU_SPL_UART_SUPPORT
#define  DSW_RBR  0x0
#define  DSW_DLL  0x0
#define  DSW_THR  0x0
#define  DSW_DLH  0x4
#define  DSW_IER  0x4
#define  DSW_FCR  0x8
#define  DSW_LSR  0x14
#define  DSW_MCR  0x10
#define  DSW_USR  0x7c
#define  DSW_LCR  0xc

#define  DSW_USR_BUSY 0x0
#define  DSW_LSR_TEMT 0x6
#define  DSW_LSR_DR   0x0

#define DW_WAIT_IDLE(base, offset, state, bit) do {\
	state = readl(((base) + (offset)));\
} while( ((state) & (1 << (bit))) )

#if CONFIG_SERIAL_PORT == 0
static unsigned int dw_serialbase = GXMCU_REG_BASE_UART0;
#elif CONFIG_SERIAL_PORT == 1
static unsigned int dw_serialbase = GXMCU_REG_BASE_UART1;
#else
static unsigned int dw_serialbase = GXMCU_REG_BASE_UART0;
#endif

static void serial_init_port(int baudrate)
{
	int clkdiv = 0;
	unsigned int _usr = 0;

	clkdiv = CONFIG_SPL_DESIGNWARE_UART_CLKDIV;

	writel(0x0, (dw_serialbase + DSW_IER));
	writel(0x3, (dw_serialbase + DSW_MCR));

	DW_WAIT_IDLE(dw_serialbase, DSW_USR, _usr, DSW_USR_BUSY);
	writel(0x80, (dw_serialbase + DSW_LCR));
	writel(clkdiv & 0xff, (dw_serialbase + DSW_DLL));
	writel((clkdiv >> 8) & 0xff, (dw_serialbase + DSW_DLH));

	DW_WAIT_IDLE(dw_serialbase, DSW_USR, _usr, DSW_USR_BUSY);
	writel(0x03, (dw_serialbase + DSW_LCR));
	writel(0x01, (dw_serialbase + DSW_FCR));
}

static void serial_put(int ch)
{
	unsigned int  state;
	do {
		state = readl(dw_serialbase + DSW_LSR);
	} while ( !(state & (1 << DSW_LSR_TEMT)) );

	writel((unsigned int)ch, (dw_serialbase + DSW_THR));
}

void serial_init(void)
{
	serial_init_port(CONFIG_SERIAL_BAUD_RATE);
}

#endif


