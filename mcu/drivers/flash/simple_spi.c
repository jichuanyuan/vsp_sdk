/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * simple_spi.c
 *
 */

#include "spi_flash.h"
#include <board_config.h>
#include "simple_spi.h"
#include <driver/irq.h>
#include <common.h>
#include <base_addr.h>
#include <cpu_regs.h>
#include <driver/cpu.h>

#define cpu_addr_to_dma(_addr) ({                                   \
        uint32_t __addr = (uint32_t)(_addr);                        \
        __addr - (__addr > 0xa0000000 ? 0xa0000000 : 0x40000000);   \
})

static spi_xfer_t spi_priv = {
    .regs     = SPI_BASE_ADDR,
    .cs_regs  = (volatile uint32_t *)SPI_CS_ADDR,
    .fifo_len = -1,
};

static struct dw_dmac_priv spl_priv = { .temp = ~0, };
static uint32_t cfg_ctrl[10];     /*  MEM 00   SR 01   SPI 10 */

static uint32_t get_dma_ctrl(void *src, void *dest)
{
    uint32_t _SRC, _DST, index;

    _SRC = (uint32_t)src;
    _DST = (uint32_t)dest;

    index  = (_SRC < 0xa0000000 ? 0 : _SRC < 0xa0110000 ? 1 : 2) << 2;
    index |= (_DST < 0xa0000000 ? 0 : _DST < 0xa0110000 ? 1 : 2);

    return cfg_ctrl[index];
}

static inline void dw_chan_clean(int ch)
{
    spl_priv.dw_dmac->CLEAR.XFER[0] |=   0x01  << ch;
    spl_priv.dw_dmac->RAW.XFER[0]   &= ~(0x01  << ch);
    spl_priv.dw_dmac->MASK.XFER[0]  |=   0x101 << ch;
}

#define DW_LIST_SET(_lli, _head, _cyc_len, _cnt) do {                       \
    volatile dw_lli_t *plli    = NULL;                                      \
    int32_t   i       = 0;                                                  \
    int32_t   sar_add = ((_lli->ctl[0] >> 9) & 0x03) ? 0 : (_cyc_len);      \
    int32_t   dar_add = ((_lli->ctl[0] >> 7) & 0x03) ? 0 : (_cyc_len);      \
    for(i = 0; i < _cnt; ++i) {                                             \
        plli         = _head + i;                                           \
        plli->sar    = _lli->sar + sar_add * i;                             \
        plli->dar    = _lli->dar + dar_add * i;                             \
        plli->ctl[0] = _lli->ctl[0];                                        \
        plli->ctl[1] = (_cyc_len) ;                                         \
        plli->llp    = cpu_addr_to_dma((uint32_t)(_head + i + 1));          \
    }                                                                       \
    plli          = _head + _cnt -1;                                        \
    plli->ctl[0] &= ~(0x03 << 27);                                          \
    plli->ctl[1]  = remainder;                                              \
    plli->llp     = 0;                                                      \
} while(0)

static void dw_dma_cyclic(dw_lli_t *lli, int len, void *dma_buf, int dma_len)
{
    uint32_t remainder = len % BLOCK_TS;
    uint32_t lli_cnt   = len / BLOCK_TS + !!remainder;

    spl_priv.lli_tx    = dma_buf;
    spl_priv.lli_rx    = (void*)((uint8_t*)dma_buf + (dma_len >> 1));

    DW_LIST_SET(lli, spl_priv.lli_tx, BLOCK_TS, lli_cnt);
    ++lli;
    DW_LIST_SET(lli, spl_priv.lli_rx, BLOCK_TS, lli_cnt);
}

static  void nor_dma_config(void *dest,
                            void *src, unsigned len, void *dma_buf, int dma_len)
{
    dw_dma_regs_t *dma = spl_priv.dw_dmac;
    dw_lli_t lli[2];

    spl_priv.dw_dmac->CFG[0] = 0;
    dw_chan_clean(SPI_CHAN_TX);
    dw_chan_clean(SPI_CHAN_RX);

    /* channel of tx */
    dma->CHAN[SPI_CHAN_TX].SAR[0] = lli[0].sar = cpu_addr_to_dma(&spl_priv.temp);
    dma->CHAN[SPI_CHAN_TX].DAR[0] = lli[0].dar = cpu_addr_to_dma(src);
    dma->CHAN[SPI_CHAN_TX].CTL[0] = lli[0].ctl[0] = \
    get_dma_ctrl(&spl_priv.temp, src) | DWC_CTLL_DST_FIX | DWC_CTLL_SRC_FIX;

    /* channel of rx */
    dma->CHAN[SPI_CHAN_RX].SAR[0] = lli[1].sar = cpu_addr_to_dma(src);
    dma->CHAN[SPI_CHAN_RX].DAR[0] = lli[1].dar = cpu_addr_to_dma(dest);
    dma->CHAN[SPI_CHAN_RX].CTL[0] = lli[1].ctl[0] = \
    get_dma_ctrl(src, dest) | DWC_CTLL_DST_INC | DWC_CTLL_SRC_FIX;

    dw_dma_cyclic(lli, len, dma_buf, dma_len);

    dma->CHAN[SPI_CHAN_TX].CTL[1]  = spl_priv.lli_tx->ctl[1];
    dma->CHAN[SPI_CHAN_TX].LLP[0]  = cpu_addr_to_dma(spl_priv.lli_tx);
    dma->CHAN[SPI_CHAN_RX].CTL[1]  = spl_priv.lli_rx->ctl[1];
    dma->CHAN[SPI_CHAN_RX].LLP[0]  = cpu_addr_to_dma(spl_priv.lli_rx);
}

static void nand_dma_config(void *dest, void *src, unsigned len)
{
    dw_dma_regs_t *dma = spl_priv.dw_dmac;
    static volatile dw_lli_t tmp[2] = {
        [0] = { .sar = -1 },
        [1] = { .sar = -1 },
    };

    spl_priv.dw_dmac->CFG[0] = 0;
    dw_chan_clean(SPI_CHAN_TX);
    dw_chan_clean(SPI_CHAN_RX);

    spl_priv.lli_tx    = tmp;
    spl_priv.lli_rx    = tmp + 1;

    dma->CHAN[SPI_CHAN_TX].SAR[0] = spl_priv.lli_tx->sar = cpu_addr_to_dma(&spl_priv.temp);
    dma->CHAN[SPI_CHAN_TX].DAR[0] = spl_priv.lli_tx->dar = cpu_addr_to_dma(src);
    dma->CHAN[SPI_CHAN_TX].CTL[0] = spl_priv.lli_tx->ctl[0] = \
    get_dma_ctrl(&spl_priv.temp, src) | DWC_CTLL_DST_FIX | DWC_CTLL_SRC_FIX;

    dma->CHAN[SPI_CHAN_TX].CTL[1] = spl_priv.lli_tx->ctl[1] = len >> 2;
    dma->CHAN[SPI_CHAN_TX].LLP[0] = cpu_addr_to_dma(spl_priv.lli_tx);
    spl_priv.lli_tx->ctl[0]      &= ~(0x03 << 27);
    spl_priv.lli_tx->llp          = 0;

    dma->CHAN[SPI_CHAN_RX].SAR[0] = spl_priv.lli_rx->sar = cpu_addr_to_dma(src);
    dma->CHAN[SPI_CHAN_RX].DAR[0] = spl_priv.lli_rx->dar = cpu_addr_to_dma(dest);
    dma->CHAN[SPI_CHAN_RX].CTL[0] = spl_priv.lli_rx->ctl[0] = \
    get_dma_ctrl(src, dest) | DWC_CTLL_DST_INC | DWC_CTLL_SRC_FIX;

    dma->CHAN[SPI_CHAN_RX].CTL[1] = spl_priv.lli_rx->ctl[1] = len;
    dma->CHAN[SPI_CHAN_RX].LLP[0] = cpu_addr_to_dma(spl_priv.lli_rx);
    spl_priv.lli_rx->ctl[0]      &= ~(0x03 << 27);
    spl_priv.lli_rx->llp          = 0;
}

static inline void simple_dma_start(void)
{
    spl_priv.dw_dmac->CFG[0]   = 1;
    spl_priv.dw_dmac->CH_EN[0] = 0x303;

    while((spl_priv.dw_dmac->RAW.XFER[0] & (0X01 << SPI_CHAN_TX)) == 0);
    while((spl_priv.dw_dmac->RAW.XFER[0] & (0X01 << SPI_CHAN_RX)) == 0);

    spl_priv.dw_dmac->CFG[0]   = 0;
    spl_priv.dw_dmac->CH_EN[0] = 0;
}

#define DMA_XFER_MAX	(35*1024)
static int simple_dma_recv(unsigned char *dest,
                           unsigned char *src, unsigned len, void *dma_buf, int dma_len)
{
    int i = 0;
    dw_writel(spi_priv.regs, SPIM_DMACR, 0x03);

    if (dma_buf) {
        while (i < len){
            nor_dma_config(dest + i, src,
                           min(DMA_XFER_MAX, len-i), dma_buf, dma_len);
            simple_dma_start();
            i += DMA_XFER_MAX;
        }
    } else {
        nand_dma_config(dest, src, len);
        simple_dma_start();
    }

    return len;
}

#define tx_max(_pf) ({                                                          \
    uint32_t fifo_left = (_pf)->fifo_len - dw_readl((_pf)->regs, SPIM_TXFLR);   \
    uint32_t xfer_left = (_pf)->tx_end - (_pf)->tx;                             \
    (fifo_left < xfer_left) ? fifo_left : xfer_left;                            \
})

#define spi_write(_priv) do {                                                   \
    uint32_t max = tx_max(_priv);                                               \
    uint16_t txw = 0;                                                           \
    while(max--) {                                                              \
        if((_priv)->tx_end - (_priv)->len)                                      \
            txw = *((_priv)->tx);                                               \
        dw_writel((_priv)->regs, SPIM_TXDR, txw);                               \
        ++(_priv)->tx;                                                          \
    }                                                                           \
} while(0)

#define rx_max(_pf) ({                                                          \
    uint32_t rx_left   = (_pf)->rx_end - (_pf)->rx;                             \
    uint32_t fifo_left = dw_readl((_pf)->regs, SPIM_RXFLR);                     \
    (fifo_left < rx_left) ? fifo_left : rx_left;                                \
})

#define spi_read(_priv) do{                                                     \
    uint32_t max = 0;                                                           \
    uint16_t rxw;                                                               \
    while(rx_max(_priv) == 0);                                                  \
    max = rx_max(_priv);                                                        \
    while(max--) {                                                              \
        rxw = dw_readl((_priv)->regs, SPIM_RXDR);                               \
        if((_priv)->rx_end - (_priv)->len)                                      \
            *((_priv)->rx) = 0xff & rxw;                                        \
        ++(_priv)->rx;                                                          \
    }                                                                           \
}while(0)

static int is_dma_xfer(uint8_t *tx,
                       uint8_t *rx, uint32_t len, void *dma_buf, int dma_len)
{
    int lli_cnt, lli_size;

    if((len < 1024) || (spi_priv.mode >> 11 != 0x1) || (rx == NULL))
        return 0;

    if(len <= BLOCK_TS)
        return 1;

    if(dma_buf != NULL){
        lli_cnt  = len / BLOCK_TS + !!(len % BLOCK_TS);
        lli_size = lli_cnt * sizeof(dw_lli_t) * 2;
        return dma_len >= lli_size ? 1 : 0;
    }

    return 0;
}

int simple_spi_xfer(uint8_t *tx, uint8_t *rx,
                    uint32_t len, uint32_t flags, void *dma_buf, int dma_len)
{
    dw_writel(spi_priv.regs, SPIM_ENR,   0);
    dw_writel(spi_priv.regs, SPIM_DMACR, 0);
    dw_writel(spi_priv.regs, SPIM_ENR,   1);

    if(flags & SPI_XFER_BEGIN) CS_ENABLE(0);

    if(is_dma_xfer(tx, rx, len, dma_buf, dma_len)){
        spi_priv.len = simple_dma_recv(rx,
                                       (uint8_t*)(spi_priv.regs + SPIM_RXDR), len, dma_buf, dma_len);
        goto out;
    }

    spi_priv.len    = len;
    spi_priv.tx     = tx;
    spi_priv.tx_end = tx + len;
    spi_priv.rx     = rx;
    spi_priv.rx_end = rx +len;

    do{
        spi_write(&spi_priv);
        spi_read(&spi_priv);
    }while(spi_priv.rx < spi_priv.rx_end);

out:
    if (flags & SPI_XFER_END) CS_ENABLE(1);

    return spi_priv.len;
}

static void cfg_ctrl_fill(int type)
{
    cfg_ctrl[0x00] = DWC_ME2ME_CTRL0;               // MEM  -> MEM
    cfg_ctrl[0x01] = DWC_ME2SR_CTRL0;               // MEM  -> SRAM
    cfg_ctrl[0x04] = DWC_SR2ME_CTRL0;               // SRAM -> MEM

    switch(type){
        case SPI_FLASH_NOR:
            cfg_ctrl[0x02] = NOR_DWC_ME2SP_CTRL0;   // MEM  -> SPI
            cfg_ctrl[0x06] = NOR_DWC_SR2SP_CTRL0;   // SRAM -> SPI
            cfg_ctrl[0x08] = NOR_DWC_SP2ME_CTRL0;   // SPI  -> MEM
            cfg_ctrl[0x09] = NOR_DWC_SP2SR_CTRL0;   // SPI  -> SRAM
            break;
        case SPI_FLASH_NAND:
            cfg_ctrl[0x02] = NAND_DWC_ME2SP_CTRL0;  // MEM  -> SPI
            cfg_ctrl[0x06] = NAND_DWC_SR2SP_CTRL0;  // SRAM -> SPI
            cfg_ctrl[0x08] = NAND_DWC_SP2ME_CTRL0;  // SPI  -> MEM
            cfg_ctrl[0x09] = NAND_DWC_SP2SR_CTRL0;  // SPI  -> SRAM
            break;
        default:
            break;
    }
}

void simple_spi_init(int sample, int cs, int speed, int mode, int type)
{
    uint32_t newmask, div;

    spi_priv.freq = speed;
    spi_priv.mode = mode;

    dw_writel(spi_priv.regs, SPIM_ENR, 0);

    newmask = dw_readl(spi_priv.regs, SPIM_IMR) & ~0xFF;
    dw_writel(spi_priv.regs, SPIM_IMR,     newmask);
    div = CONFIG_DESIGNWARE_SPI_CLK / speed;
    dw_writel(spi_priv.regs, SPIM_BAUDR,   div < 2 ? 2 : div);
    dw_writel(spi_priv.regs, SPIM_CTRLR0, (SPI_DFS_8BIT << SPI_DFS_OFFSET)|\
              (SPI_TMOD_TR  << SPI_TMOD_OFFSET));
    dw_writel(spi_priv.regs, SPIM_CTRLR1,  0);

    if (spi_priv.fifo_len < 0) {
        uint32_t fifo;
        for (fifo = 1; fifo < 256; fifo++) {
            dw_writel(spi_priv.regs, SPIM_TXFTLR, fifo);
            if (fifo != dw_readl(spi_priv.regs, SPIM_TXFTLR))
                break;
        }
        spi_priv.fifo_len = (fifo == 1) ? 0 : fifo;
        dw_writel(spi_priv.regs, SPIM_TXFTLR, 0);
    }
    
    dw_writel(spi_priv.regs, SPIM_RX_SAMPLE_DLY, sample);
    dw_writel(spi_priv.regs, SPIM_SER,     1);
    dw_writel(spi_priv.regs, SPIM_DMATDLR, 0x08);
    dw_writel(spi_priv.regs, SPIM_DMARDLR, 0x07);
    
    spl_priv.dw_dmac = (dw_dma_regs_t*)GXSCPU_DMA_BASE;
    spl_priv.dw_dmac->CHAN[SPI_CHAN_TX].CFG[1] = 0x02;
    spl_priv.dw_dmac->CHAN[SPI_CHAN_TX].CFG[0] = 0;
    spl_priv.dw_dmac->CHAN[SPI_CHAN_RX].CFG[1] = 0x882;
    spl_priv.dw_dmac->CHAN[SPI_CHAN_RX].CFG[0] = 0;
    
    dw_writel(spi_priv.regs, SPIM_ENR, 1);
    
    cfg_ctrl_fill(type);
}
