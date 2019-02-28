/* Voice Signal Preprocess
 * Copyright (C) 1991-2017 NationalChip Co., Ltd
 *
 * uart.h: MCU UART driver
 *
 */

#include <common.h>
#include <base_addr.h>
#include <board_config.h>

#include <driver/uart.h>

#define  DSW_INTR_NUM 15
#define  DSW_SERIAL_BAUD_NUMS 22
#define  DSW_RBR  0x0
#define  DSW_THR  0x0
#define  DSW_DLL  0x0
#define  DSW_DLH  0x4
#define  DSW_IER  0x4
#define  DSW_FCR  0x8
#define  DSW_IIR  0x8
#define  DSW_LCR  0xc
#define  DSW_MCR  0x10
#define  DSW_LSR  0x14
#define  DSW_USR  0x7c
#define  DSW_TFL  0x80
#define  DSW_RFL  0x84
#define  DSW_UCV  0xf4

#define  DSW_UCV_FIFO_MODE 0xff
#define  DSW_UCV_FIFO_MODE_SHIFT 16

#define  DSW_IER_PTIME 0x7
#define  DSW_IER_ELSI  0x2
#define  DSW_IER_ETBEI 0x1
#define  DSW_IER_ERBFI 0x0

#define  DSW_IIR_RXVAIL 0x4
#define  DSW_IIR_RXTIMEOUT 0xC
#define  DSW_IIR_THRE  0x2


#define  DSW_LCR_DLAB  0x7
#define  DSW_LCR_PEN  0x3
#define  DSW_LCR_STOP  0x2
#define  DSW_LCR_DLS  0x0

#define  DSW_LSR_DR  0x0
#define  DSW_LSR_TEMT 0x6
#define  DSW_LSR_THRE 0x5

#define  DSW_MCR_RTS  0x1
#define  DSW_MCR_DTR  0x0

#define  DSW_FCR_FIFOE  0x0
#define  DSW_FCR_RFIFOR  0x01
#define  DSW_FCR_XFIFOR  0x2
#define  DSW_FCR_TET  0x4
#define  DSW_FCR_RCVR  0x6

#define  DSW_USR_TFNF  0x1
#define  DSW_USR_RFNE  0x3
#define  DSW_USR_BUSY  0x0

#define DW_WAIT_IDLE(base, offset, state, bit) do {\
	state = readl(((base) + (offset)));\
} while( ((state) & (1 << (bit))) )

#if CONFIG_SERIAL_PORT == 0
static unsigned int dw_serialbase = MCU_REG_BASE_UART0;
#elif CONFIG_SERIAL_PORT == 1
static unsigned int dw_serialbase = MCU_REG_BASE_UART1;
#else
static unsigned int dw_serialbase = MCU_REG_BASE_UART0;
#endif

static void dw_serial_set_pin_multip(void)
{
}

void serial_init_port(int baudrate)
{
	int clkdiv = 0;
	unsigned int _usr = 0;

	dw_serial_set_pin_multip();
	clkdiv = (CONFIG_DW_UART_CLK + (8 * baudrate)) / (16 * baudrate);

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

static inline void serial_raw_putc(int ch)
{
	unsigned int  state;
	do {
		state = readl(dw_serialbase + DSW_USR);
	} while (!(state & (1 << DSW_USR_TFNF)));

	writel((unsigned int)ch, (dw_serialbase + DSW_THR));
}

void UartPut(int ch)
{
	serial_raw_putc(ch);
}

void serial_compatible_putc(int ch)
{
	/* If \n, also do \r, In order to compatible with the printf of Windows*/
	if (ch == '\n')
		serial_raw_putc('\r');
	serial_raw_putc(ch);
}

int UartGet(void)
{
#ifndef CONFIG_NO_GETC
	unsigned int state;
	unsigned int ch;

	do {
		state = readl(dw_serialbase + DSW_LSR);
	}while (!(state & (1 << DSW_LSR_DR)));

	ch = readl(dw_serialbase + DSW_RBR);

	return (ch & 0xff);
#else
	return 0;
#endif
}

int UartTryGet(char *c)
{
#ifndef CONFIG_NO_GETC
	unsigned int state;

	state = readl(dw_serialbase + DSW_LSR);
	if (state & (1 << DSW_LSR_DR)) {
		*c = (0xff & readl(dw_serialbase + DSW_RBR));
		return 0;
	}
	else
		return -1;
#else
	return -1;
#endif
}

int serial_tstc(void)
{
	unsigned int state;
	state = readl(dw_serialbase + DSW_LSR);
	if (state & (1 << DSW_LSR_DR))
		return 1;
	return 0;
}

void UartInit(void)
{
	serial_init_port(CONFIG_SERIAL_BAUD_RATE);
}

void UartReset(void)
{
	serial_init_port(CONFIG_SERIAL_BAUD_RATE);
}

void UartSetBaudrate(int baudrate)
{
	serial_init_port(baudrate);
}

static int _UartGetUsedRxFifoLen(void)
{
	unsigned int len;
	len = readl(dw_serialbase + DSW_RFL);
	return len;
}

int UartGetUsedRxFifoLen(void)
{
	return _UartGetUsedRxFifoLen();
}

int UartGetFreeTxFifoLen(void)
{
	unsigned int fifo_len;
	unsigned int fifo_mode;
	fifo_len  = readl(dw_serialbase + DSW_TFL);
	fifo_mode = (readl(dw_serialbase + DSW_UCV) >> DSW_UCV_FIFO_MODE_SHIFT) & DSW_UCV_FIFO_MODE;
	fifo_len  = fifo_mode * 16 - fifo_len;
	return fifo_len;
}

int UartWrite(char *data, unsigned int len)
{
	unsigned int real_len = len;

	if ((data == NULL) || (len == 0)) {
		return -1;
	}

	while (real_len--) {
		serial_raw_putc(*data++);
	}
	return len - real_len;
}

int UartRead(char *data, unsigned int len)
{
	unsigned int fifo_len = 0;
	unsigned int real_len = 0;

	if ((data == NULL) || (len == 0)) {
		return -1;
	}

	while (1) {
		fifo_len = _UartGetUsedRxFifoLen();
		while (fifo_len) {
			*data++ = readl(dw_serialbase + DSW_RBR) & 0xff;
			fifo_len--;
			real_len++;
			if (real_len == len) {
				return real_len;
			}
		}
	}
}
