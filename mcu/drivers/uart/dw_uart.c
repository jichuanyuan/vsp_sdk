/* Voice Signal Preprocess
 * Copyright (C) 2001-2019 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * dw_uart.c MCU DESIGNWARE UART driver
 *
 */
#include <common.h>
#include <base_addr.h>
#include <board_config.h>
#include <driver/dma_axi.h>
#include <driver/uart.h>
#include <driver/irq.h>
#include <driver/sw_fifo.h>

#include "dw_uart.h"

#define UART_PORT_MAX 2

#define ENABLE_UART_INTERRUPT 0

#define UART_PORT0_BASE    MCU_REG_BASE_UART0
#define UART_PORT1_BASE    MCU_REG_BASE_UART1
#define UART_PORT0_IRQ_NUM MCU_IRQ_DW_UART0
#define UART_PORT1_IRQ_NUM MCU_IRQ_DW_UART1

static DW_UART uart_config[UART_PORT_MAX] = {
    {
        .port = UART_PORT0,
        .regs = (void *)UART_PORT0_BASE,
        .pclk = CONFIG_DW_UART_CLK,
        .baudrate = CONFIG_SERIAL_BAUD_RATE,
        .data_bits = 8,
        .stop_bits = 1,
        .flow = 0,
        .parity = 0,
        .dma_mode = 0,
        .irq_num = UART_PORT0_IRQ_NUM,
        .rx_buf = {0},
        .rx_fifo = {0},
    }, {
        .port = UART_PORT1,
        .regs = (void *)UART_PORT1_BASE,
        .pclk = CONFIG_DW_UART_CLK,
        .baudrate = CONFIG_SERIAL_BAUD_RATE,
        .data_bits = 8,
        .stop_bits = 1,
        .flow = 0,
        .parity = 0,
        .dma_mode = 0,
        .irq_num = UART_PORT1_IRQ_NUM,
        .rx_buf = {0},
        .rx_fifo = {0},
    },
};

static inline void DwUartWritel(DW_UART *dev, int reg, uint32_t val)
{
    writel(val, (uint32_t)dev->regs + reg);
}

static inline uint32_t DwUartReadl(DW_UART *dev, int reg)
{
    return readl((uint32_t)dev->regs + reg);
}

static int DwUartCalcDivisor(DW_UART *dev)
{
    const uint32_t mode_div = 16;
    uint32_t clock, baudrate;

    if (!dev)
        return -1;

    clock    = dev->pclk;
    baudrate = dev->baudrate;

#ifdef CONFIG_GX8008B
    dev->div = clock / (mode_div * baudrate);
    dev->dlf = (uint32_t)( ((clock % (mode_div * baudrate) * 1.0)) / (mode_div * baudrate) * (1 << UART_DLF_SIZE) );
#else
    dev->div = (clock + mode_div * baudrate / 2) / (mode_div * baudrate);
#endif

    return 0;
}

static void DwUartEnableInterrupt(DW_UART *dev, int en)
{
    DwUartWritel(dev, DW_UART_IER, en);
}

static void DwUartSetLineControl(DW_UART *dev, int cr)
{
    uint32_t value;

    DwUartWritel(dev, DW_UART_FCR, 0);
    value = DwUartReadl(dev, DW_UART_LCR);
    value &= ~0x1F;
    value |= cr;
    DwUartWritel(dev, DW_UART_LCR, value);
    DwUartWritel(dev, DW_UART_FCR, dev->flow ? UART_FCRVAL_AFCE : UART_FCRVAL);
}

static void DwUartSetModemCtrl(DW_UART *dev, int mode)
{
    DwUartWritel(dev, DW_UART_MCR, mode);
}

#ifdef UART_ADVANCED
static void DwUartSetModemCtlBits(DW_UART *dev, int bits, int mode)
{
    uint32_t value;

    value = DwUartReadl(dev, DW_UART_MCR);
    value &= ~(1 << bits);
    value |= (mode ? 1 : 0) << bits;
    DwUartWritel(dev, DW_UART_MCR, value);
}

static void DwUartSetBreak(DW_UART *dev, int set)
{
    uint32_t value = DwUartReadl(dev, DW_UART_LCR);

    value &= ~UART_LCR_SBRK;
    value |= (set ? UART_LCR_SBRK : 0);
    DwUartWritel(dev, DW_UART_LCR, value);
}
#endif

static void DwUartSetBrg(DW_UART *dev)
{
    uint32_t value;
    int baud_divisor = dev->div;

    DwUartWritel(dev, DW_UART_FCR, 0); /* Disable & reset fifo*/
    value = DwUartReadl(dev, DW_UART_LCR);
    DwUartWritel(dev, DW_UART_LCR, value | UART_LCR_DLAB);
#ifdef CONFIG_GX8008B
    DwUartWritel(dev, DW_UART_DLL, baud_divisor & 0xFF);
    DwUartWritel(dev, DW_UART_DLH, (baud_divisor >> 8) & 0xFF);
    DwUartWritel(dev, DW_UART_DLF, dev->dlf & 0xff);
#else
    DwUartWritel(dev, DW_UART_DLL, baud_divisor & 0xFF);
    DwUartWritel(dev, DW_UART_DLH, (baud_divisor >> 8) & 0xFF);
#endif

    DwUartWritel(dev, DW_UART_LCR, value);
    DwUartWritel(dev, DW_UART_FCR, dev->flow ? UART_FCRVAL_AFCE : UART_FCRVAL);
}

static uint32_t DwUartGetRcvFifoLevel(DW_UART *dev)
{
    return DwUartReadl(dev, DW_UART_RFL);
}

static int DwUartGetFreeTxFifoLen(DW_UART *dev)
{
    uint32_t fifo_len = DwUartReadl(dev, DW_UART_TFL);
    uint32_t uart_cpr = DwUartReadl(dev, DW_UART_CPR);
    uint32_t fifo_mode = (uart_cpr >> UART_CPR_FIFO_MODE_SHIFT) & UART_FCR_RX_TRIGGER_MASK;

    return fifo_mode * 16 - fifo_len;
}

#ifdef UART_ADVANCED
static void DwUartSetFcrRxThres(DW_UART *dev, uint32_t rx_thres)
{
    uint32_t fcr;

    fcr = DwUartReadl(dev, DW_UART_FCR);
    fcr &= ~UART_FCR_RX_TRIGGER_MASK;
    fcr |= rx_thres;
    DwUartWritel(dev, DW_UART_FCR, fcr);
}

static uint32_t DwUartGetLineStatus(DW_UART *dev)
{
    return DwUartReadl(dev, DW_UART_LSR);
}

static uint32_t DwUartGetModemStatus(DW_UART *dev)
{
    return DwUartReadl(dev, DW_UART_MSR);
}

static void DwUartFlash(DW_UART *dev)
{
    /* Wait transmit fifo empty */
    while ((DwUartReadl(dev, DW_UART_LSR) & UART_LSR_TEMT) == 0)
        continue;
}
#endif

#if ENABLE_UART_INTERRUPT
static uint32_t DwUartGetIntStatus(DW_UART *dev)
{
    uint32_t type;

    type = DwUartReadl(dev, DW_UART_IIR);

    return type & 0xF;
}
#endif

static int DwUartDmaTransfer(DW_UART *dev, const uint8_t *buf, int len)
{
    int dma_channel;
    DW_DMAC_CH_CONFIG dma_config;
    uint32_t dst = (uint32_t)dev->regs + DW_UART_THR;

    dma_channel = dw_dma_select_channel();
    if (dma_channel < 0)
        return -1;

    /* dma source config */
    dma_config.src_addr_update = DWAXIDMAC_CH_CTL_L_INC;
    dma_config.src_hs_select = DWAXIDMAC_HS_SEL_HW;
    dma_config.src_master_select = AXI_MASTER_2;
    dma_config.src_msize = DWAXIDMAC_BURST_TRANS_LEN_32;
    dma_config.src_per = 0;
    dma_config.src_trans_width = DWAXIDMAC_TRANS_WIDTH_8;

    /* dma destination config */
    dma_config.dst_addr_update = DWAXIDMAC_CH_CTL_L_NOINC;
    dma_config.dst_hs_select = DWAXIDMAC_HS_SEL_HW;
    dma_config.dst_master_select = AXI_MASTER_1;
    dma_config.dst_msize = DWAXIDMAC_BURST_TRANS_LEN_32;
    if (dev->port == 0)
        dma_config.dst_per = 0x07;
    else
        dma_config.dst_per = 0x05;
    dma_config.dst_trans_width = DWAXIDMAC_TRANS_WIDTH_8;

    dma_config.flow_ctrl = DWAXIDMAC_TT_FC_MEM_TO_PER_DMAC;

    dw_dma_channel_config(dma_channel, dma_config);

    dw_dma_xfer_poll((void *)dst, (void *)buf, len, dma_channel);

    return 0;
}

static int DwUartDmaReceive(DW_UART *dev, uint8_t *buf, int len)
{
    int dma_channel;
    DW_DMAC_CH_CONFIG dma_config;
    uint32_t src = (uint32_t)dev->regs + DW_UART_RBR;

    dma_channel = dw_dma_select_channel();
    if (dma_channel < 0)
        return -1;

    /* dma source config */
    dma_config.src_addr_update = DWAXIDMAC_CH_CTL_L_NOINC;
    dma_config.src_hs_select = DWAXIDMAC_HS_SEL_HW;
    dma_config.src_master_select = AXI_MASTER_1;
    dma_config.src_msize = DWAXIDMAC_BURST_TRANS_LEN_32;
    if (dev->port == 0)
        dma_config.src_per = 0x06;
    else
        dma_config.src_per = 0x04;
    dma_config.src_trans_width = DWAXIDMAC_TRANS_WIDTH_8;

    /* dma destination config */
    dma_config.dst_addr_update = DWAXIDMAC_CH_CTL_L_INC;
    dma_config.dst_hs_select = DWAXIDMAC_HS_SEL_HW;
    dma_config.dst_master_select = AXI_MASTER_2;
    dma_config.dst_msize = DWAXIDMAC_BURST_TRANS_LEN_32;
    dma_config.dst_per = 0;
    dma_config.dst_trans_width = DWAXIDMAC_TRANS_WIDTH_8;

    dma_config.flow_ctrl = DWAXIDMAC_TT_FC_PER_TO_MEM_DMAC;

    dw_dma_channel_config(dma_channel, dma_config);

    dw_dma_xfer_poll((void *)buf, (void *)src, len, dma_channel);

    return 0;
}

static void DwUartPutChar(DW_UART *dev, char c)
{
    /* Wait transmit fifo idle */
    while ((DwUartReadl(dev, DW_UART_LSR) & UART_LSR_THRE) == 0)
        continue;
    DwUartWritel(dev, DW_UART_THR, c);
}

static char DwUartGetChar(DW_UART *dev)
{
#if ENABLE_UART_INTERRUPT
    uint32_t ch;
    while (SwFifoUserGet(&dev->rx_fifo, &ch, 1) == 0)
        continue;
    DwUartEnableInterrupt(dev, UART_IER_RDI | UART_IER_RLSI);

    return ch & 0xFF;
#else
    /* Wait data ready */
    while ((DwUartReadl(dev, DW_UART_LSR) & UART_LSR_DR) == 0)
        continue;
    return DwUartReadl(dev, DW_UART_RBR);
#endif
}

static char DwUartRead_rbr(DW_UART *dev)
{
    return DwUartReadl(dev, DW_UART_RBR);
}

static int DwUartTstc(DW_UART *dev)
{
#if ENABLE_UART_INTERRUPT
    return SwFifoLen(&dev->rx_fifo);
#else
    return (DwUartReadl(dev, DW_UART_LSR) & UART_LSR_DR) != 0;
#endif
}

static void DwUartEmptyFifo(DW_UART *dev)
{
    while (DwUartTstc(dev))
        DwUartGetChar(dev);
    /* Force read RBR register to rresolve previous deadlock condition */
    DwUartRead_rbr(dev);
}

static int DwUartWrite(DW_UART *dev, const uint8_t *buf, int len)
{
    int i = 0;

    if (!dev->dma_mode) {
        for (i = 0; i < len; i++)
            DwUartPutChar(dev, buf[i]);
    } else {
        i = DwUartDmaTransfer(dev, buf, len);
    }

    return i;
}

static int DwUartRead(DW_UART *dev, uint8_t *buf, int len)
{
    int i = 0;

    if(!dev->dma_mode) {
        for (i = 0; i < len; i++)
            buf[i] = DwUartGetChar(dev);
    } else {
        i = DwUartDmaReceive(dev, buf, len);
    }

    return i;
}

#if ENABLE_UART_INTERRUPT
static int DwUartIsr(int irq, void *pdata)
{
    uint8_t ch;
    DW_UART *dev = pdata;
    uint32_t int_status = DwUartGetIntStatus(dev);

    if ((int_status & UART_IIR_RDI) ||
        (int_status & UART_IIR_CHTO) ||
        (int_status & UART_IIR_RLSI)) {
        do {
            if ((DwUartReadl(dev, DW_UART_LSR) & UART_LSR_DR) == 1) {
                if (SwFifoFreeLen(&dev->rx_fifo) >= 0) {
                    ch = (uint8_t)DwUartReadl(dev, DW_UART_RBR) & 0xFF;
                    SwFifoUserPut(&dev->rx_fifo, &ch, 1);
                } else {
                    DwUartEnableInterrupt(dev, 0);
                    break;
                }
            } else {
                break;
            }
        } while (1);
    }

    return 0;
}
#endif

static int DwUartInit(DW_UART *dev)
{
    if(!dev->data_bits)
        dev->data_bits = 8;
    if(!dev->stop_bits)
        dev->stop_bits = 1;

    DwUartEnableInterrupt(dev, 0); /* Disable all interrupt */
    DwUartSetModemCtrl(dev, dev->flow ? UART_FLOWCTRL_AUTO : UART_FLOWCTRL_NONE);
    /* Reset and enable fifo */
    DwUartWritel(dev, DW_UART_FCR, dev->flow ? UART_FCRVAL_AFCE : UART_FCRVAL);
    if (dev->baudrate > 0) {
        if (DwUartCalcDivisor(dev))
            return -1;
        DwUartSetBrg(dev);
    }
    /* Default line control set n 8 1 */
    DwUartSetLineControl(dev, LCR_DATA_8BIT | LCR_STOP_1BIT | LCR_PARITY_NONE);

#if ENABLE_UART_INTERRUPT
    memset(dev->rx_buf, 0, sizeof(dev->rx_buf));
    SwFifoInit(&dev->rx_fifo, dev->rx_buf, sizeof(dev->rx_buf));
    gx_request_irq(dev->irq_num, DwUartIsr, dev);
    DwUartEnableInterrupt(dev, UART_IER_RDI | UART_IER_RLSI);
#endif
    return 0;
}

int UartInit(int port, uint32_t baudrate)
{
    if (port >= UART_PORT_MAX || port < 0)
        return -1;

    uart_config[port].baudrate = baudrate;

    return DwUartInit(&uart_config[port]);
}

void UartPutChar(int port, int ch)
{
    DwUartPutChar(&uart_config[port], ch);
}

int UartGetChar(int port)
{
    return DwUartGetChar(&uart_config[port]);
}

void UartCompatiblePutChar(int port, int ch)
{
    if (ch == '\n')
        DwUartPutChar(&uart_config[port], '\r');
    DwUartPutChar(&uart_config[port], ch);
}

int UartTryGetChar(int port, char *c)
{
    if ((DwUartReadl(&uart_config[port], DW_UART_LSR) & UART_LSR_DR) != 0) {
        *c = DwUartReadl(&uart_config[port], DW_UART_RBR) & 0xFF;
        return 0;
    } else {
        return -1;
    }
}

int UartTstc(int port)
{
    return DwUartTstc(&uart_config[port]);
}

void UartEmptyFifo(int port)
{
    DwUartEmptyFifo(&uart_config[port]);
}

int UartRead(int port, uint8_t *buf, uint32_t len)
{
    return DwUartRead(&uart_config[port], buf, len);
}

int UartWrite(int port, const uint8_t *buf, uint32_t len)
{
    return DwUartWrite(&uart_config[port], buf, len);
}

int UartSetBaudrate(int port, uint32_t baudrate)
{
    return UartInit(port, baudrate);
}

int UartGetUsedRxFifoLen(int port)
{
    return DwUartGetRcvFifoLevel(&uart_config[port]);
}

int UartGetFreeTxFifoLen(int port)
{
    return DwUartGetFreeTxFifoLen(&uart_config[port]);
}
