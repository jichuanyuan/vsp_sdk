/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED
 *
 * boot_spi.c: SPI Driver in BOOT
 *
 */

#include "boot_spi.h"

//=================================================================================================

#define DMA_XFER_MAX    (35*1024)
#define DMA_LLP_SIZE    (512)
static spi_xfer_t spi_priv = {
    .regs     = SPI_BASE_ADDR,
    .cs_regs  = (volatile uint32_t *)SPI_CS_ADDR,
    .fifo_len = -1,
};

#define cpu_addr_to_dma(_addr) ({\
    uint32_t __addr = (uint32_t)(_addr);\
    __addr - (__addr > 0xa0000000 ? 0xa0000000 : 0x40000000);\
})

static struct dw_dmac_priv spl_priv = { .temp = ~0, };
static uint32_t cfg_ctrl[] ={ /*  MEM 00   SR 01   SPI 10 */
    [0x00] = DWC_ME2ME_CTRL0,     // MEM  -> MEM
    [0x01] = DWC_ME2SR_CTRL0,     // MEM  -> SRAM
    [0x02] = DWC_ME2SP_CTRL0,     // MEM  -> SPI
    [0x04] = DWC_SR2ME_CTRL0,     // SRAM -> MEM
    [0x05] = 0,
    [0x06] = DWC_SR2SP_CTRL0,     // SRAM -> SPI
    [0x05] = 0,
    [0x08] = DWC_SP2ME_CTRL0,     // SPI  -> MEM
    [0x09] = DWC_SP2SR_CTRL0,     // SPI  -> SRAM
};

static inline void dw_chan_clean(int ch)
{
    spl_priv.dw_dmac->CLEAR.XFER[0] |=   0x01  << ch;
    spl_priv.dw_dmac->RAW.XFER[0]   &= ~(0x01  << ch);
    spl_priv.dw_dmac->MASK.XFER[0]  |=   0x101 << ch;
}

static uint32_t get_dma_ctrl(void *src, void *dest)
{
    uint32_t _SRC = (uint32_t)src;
    uint32_t _DST = (uint32_t)dest;
    int32_t  index;

    index  = (_SRC < 0xa0000000 ? 0 : _SRC < 0xa0110000 ? 1 : 2) << 2;
    index |= (_DST < 0xa0000000 ? 0 : _DST < 0xa0110000 ? 1 : 2);

    return cfg_ctrl[index];
}

#define DW_LIST_SET(_lli, _head, _cyc_len, _cnt) do{\
    volatile dw_lli_t *plli    = NULL;\
    int32_t i = 0;\
    int32_t sar_add = ((_lli->ctl[0] >> 9) & 0x03) ? 0 : (_cyc_len);\
    int32_t dar_add = ((_lli->ctl[0] >> 7) & 0x03) ? 0 : (_cyc_len);\
    for(i = 0; i < _cnt; ++i){\
        plli = _head + i;\
        plli->sar = _lli->sar + sar_add * i;\
        plli->dar = _lli->dar + dar_add * i;\
        plli->ctl[0] = _lli->ctl[0];\
        plli->ctl[1] = (_cyc_len) ;\
        plli->llp = cpu_addr_to_dma((uint32_t)(_head + i + 1));\
    }\
    plli = _head + _cnt -1;\
    plli->ctl[0] &= ~(0x03 << 27);\
    plli->ctl[1] = remainder;\
    plli->llp = 0;\
}while(0)

static uint32_t uint32_div(uint32_t dividend, uint32_t divisor, uint32_t *remainder)
{
    uint32_t k, c, res=0;
    if(divisor == 0) return -1;

    if(dividend <= divisor)
        return  (dividend < divisor) ? \
                (*remainder = dividend, 0) : (*remainder = 0, 1);

    while(dividend > divisor){
        k = 0, c = divisor;
        while(dividend >= c){
            if (dividend - c < divisor)  {
                res += 1<<k;
                break;
            }
            c <<= 1, k++;
        }
        if (dividend - c < divisor) break;

        res += 1<<(k - 1);
        dividend -= c>>1;
    }

    *remainder = dividend - c;
    return res;
}

static void dw_dma_cyclic(dw_lli_t *lli, int len)
{
    /* 不能将这个-1初始化去除，否则llp_buf会放在bss段，而stage1没有bss段，会导致传输出错 */
    static u8 llp_buf[DMA_LLP_SIZE] = {-1};
    uint32_t remainder = 0;

    uint32_t lli_cnt   = uint32_div(len, BLOCK_TS, &remainder) + !!remainder;

    spl_priv.lli_tx    = (void*)llp_buf;
    spl_priv.lli_rx    = (void*)(llp_buf + (sizeof(llp_buf) >> 1));

    DW_LIST_SET(lli, spl_priv.lli_tx, BLOCK_TS, lli_cnt);
    ++lli;
    DW_LIST_SET(lli, spl_priv.lli_rx, BLOCK_TS, lli_cnt);
}

static void dw_dma_config(void *dest, void *src, unsigned len)
{
    dw_dma_regs_t *dma = spl_priv.dw_dmac;
    dw_lli_t lli[2];

    spl_priv.dw_dmac->CFG[0] = 0;
    dw_chan_clean(SPI_CHAN_TX);
    dw_chan_clean(SPI_CHAN_RX);

    /* channel of tx */
    lli[0].sar  = cpu_addr_to_dma(&spl_priv.temp);
    lli[0].dar  = cpu_addr_to_dma(src);
    lli[0].ctl[0]   = get_dma_ctrl(&spl_priv.temp, src) | DWC_CTLL_DST_FIX | DWC_CTLL_SRC_FIX;

    /* channel of rx */
    lli[1].sar  = cpu_addr_to_dma(src);
    lli[1].dar  = cpu_addr_to_dma(dest);
    lli[1].ctl[0]   = get_dma_ctrl(src, dest) | DWC_CTLL_DST_INC | DWC_CTLL_SRC_FIX;

    dma->CHAN[SPI_CHAN_TX].SAR[0] = lli[0].sar;
    dma->CHAN[SPI_CHAN_TX].DAR[0] = lli[0].dar;
    dma->CHAN[SPI_CHAN_TX].CTL[0] = lli[0].ctl[0];
    dma->CHAN[SPI_CHAN_RX].SAR[0] = lli[1].sar;
    dma->CHAN[SPI_CHAN_RX].DAR[0] = lli[1].dar;
    dma->CHAN[SPI_CHAN_RX].CTL[0] = lli[1].ctl[0];

    dw_dma_cyclic(lli, len);

    dma->CHAN[SPI_CHAN_TX].CTL[1]  =  spl_priv.lli_tx->ctl[1];
    dma->CHAN[SPI_CHAN_TX].LLP[0]  = cpu_addr_to_dma(spl_priv.lli_tx);
    dma->CHAN[SPI_CHAN_RX].CTL[1]  =  spl_priv.lli_rx->ctl[1];
    dma->CHAN[SPI_CHAN_RX].LLP[0]  = cpu_addr_to_dma(spl_priv.lli_rx);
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

static int simple_dma_recv(unsigned char *dest, unsigned char *src, unsigned len)
{
    dw_writel(spi_priv.regs, SPIM_DMACR, 0);
    dw_writel(spi_priv.regs, SPIM_ENR, 0);
    dw_writel(spi_priv.regs, SPIM_DMACR, 0x03);
    dw_writel(spi_priv.regs, SPIM_ENR, 1);

    int i = 0;
    while(i < len){
        dw_dma_config(dest + i, src, min(DMA_XFER_MAX,len - i));
        simple_dma_start();
        i += DMA_XFER_MAX;
    }

    return len;
}

void spl_spi_init(int sample, int cs, int speed, int mode)
{
    spi_priv.freq = speed;
    spi_priv.mode = mode;

    dw_writel(spi_priv.regs, SPIM_ENR, 0);

    uint32_t newmask = dw_readl(spi_priv.regs, SPIM_IMR) & ~0xFF;
    dw_writel(spi_priv.regs, SPIM_IMR,     newmask);
    dw_writel(spi_priv.regs, SPIM_BAUDR,   2);
    dw_writel(spi_priv.regs, SPIM_CTRLR0,
        (SPI_DFS_8BIT << SPI_DFS_OFFSET) | (SPI_TMOD_TR  << SPI_TMOD_OFFSET));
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

    /* config for dma */
    dw_writel(spi_priv.regs, SPIM_DMATDLR, 0x08);
    dw_writel(spi_priv.regs, SPIM_DMARDLR, 0x07);
    spl_priv.dw_dmac = (dw_dma_regs_t*)GXSCPU_DMA_BASE;
    spl_priv.dw_dmac->CHAN[SPI_CHAN_TX].CFG[1] = 0x02;
    spl_priv.dw_dmac->CHAN[SPI_CHAN_TX].CFG[0] = 0;
    spl_priv.dw_dmac->CHAN[SPI_CHAN_RX].CFG[1] = 0x882;
    spl_priv.dw_dmac->CHAN[SPI_CHAN_RX].CFG[0] = 0;

    dw_writel(spi_priv.regs, SPIM_ENR, 1);

}

#define tx_max(_pf) ({\
    uint32_t fifo_left = (_pf)->fifo_len - dw_readl((_pf)->regs, SPIM_TXFLR);\
    uint32_t xfer_left = (_pf)->tx_end - (_pf)->tx;\
    (fifo_left < xfer_left) ? fifo_left : xfer_left;\
})

#define spi_write(_priv) do{\
    uint32_t max = tx_max(_priv);\
    uint16_t txw = 0;\
    while(max--){\
        if((_priv)->tx_end - (_priv)->len)\
            txw = *((_priv)->tx);\
        dw_writel((_priv)->regs, SPIM_TXDR, txw);\
        ++(_priv)->tx;\
    }\
}while(0)

#define rx_max(_pf) ({\
    uint32_t rx_left   = (_pf)->rx_end - (_pf)->rx;\
    uint32_t fifo_left = dw_readl((_pf)->regs, SPIM_RXFLR);\
    (fifo_left < rx_left) ? fifo_left : rx_left;\
})

#define spi_read(_priv) do{\
    uint32_t max = 0;\
    uint16_t rxw;\
    while(rx_max(_priv) == 0);\
    max = rx_max(_priv);\
    while(max--){\
        rxw = dw_readl((_priv)->regs, SPIM_RXDR);\
        if((_priv)->rx_end - (_priv)->len)\
            *((_priv)->rx) = 0xff & rxw;\
        ++(_priv)->rx;\
    }\
}while(0)

int spl_xfer(uint8_t *tx, uint8_t *rx, uint32_t len, uint32_t flags)
{
    dw_writel(spi_priv.regs, SPIM_ENR,   0);
    dw_writel(spi_priv.regs, SPIM_DMACR, 0);
    dw_writel(spi_priv.regs, SPIM_ENR,   1);

    if(flags & SPI_XFER_BEGIN) CS_ENABLE(0);

    if((spi_priv.mode >> 11 == 0x1) && rx && len > 1024){
        spi_priv.len = simple_dma_recv(rx,
            (uint8_t*)(spi_priv.regs + SPIM_RXDR), len);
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
