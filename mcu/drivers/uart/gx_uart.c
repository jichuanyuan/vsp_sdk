#include <common.h>
#include <base_addr.h>
#include "autoconf.h"

/* GXMCU UART */
#if CONFIG_SERIAL_PORT == 0
static unsigned int gx_serialbase = MCU_REG_BASE_UART0;
#elif CONFIG_SERIAL_PORT == 1
static unsigned int gx_serialbase = MCU_REG_BASE_UART1;
#else
static unsigned int gx_serialbase = MCU_REG_BASE_UART0;
#endif
#define GXUART_SCICR               (gx_serialbase + 0x00)
#define GXUART_SCISR               (gx_serialbase + 0x04)
#define GXUART_SCIDR               (gx_serialbase + 0x08)
#define GXUART_SCIBR               (gx_serialbase + 0x0c)
#define GXUART_SCICFG              (gx_serialbase + 0x10)

static int serial_getclkdiv(int baudrate)
{
	int clkdiv;
	unsigned int serial_srcclk;

	serial_srcclk = 23040000;
	clkdiv = serial_srcclk / (16 * baudrate);
	return clkdiv;
}

void serial_init_port(int baudrate)
{
	int clkdiv;
	clkdiv = serial_getclkdiv(baudrate);
	writel(0x0, + GXUART_SCICR);
	writel(clkdiv, GXUART_SCIBR);
	writel(0x600, + GXUART_SCICR);
}

void UartInit(void)
{
	serial_init_port(CONFIG_SERIAL_BAUD_RATE);
}

static inline void serial_raw_putc(int ch)
{
	while (!(readl(GXUART_SCISR) & (0x01 << 7)));
	writel(ch, GXUART_SCIDR);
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
	while (!(readl(GXUART_SCISR) & 0x20));
	return (readl(GXUART_SCIDR) & 0xff);
}

int UartTryGet(char *c)
{
	if(readl(GXUART_SCISR) & 0x20){
		*c = (readl(GXUART_SCIDR) & 0xff);
		return 0;
	}else{
		return -1;
	}
}

