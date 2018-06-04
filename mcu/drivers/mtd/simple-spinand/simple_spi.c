#include "simple_spi.h"
#include "simple_spi_nand.h"

/* todo, 部分系统宏的定义不应该定义在当前文件，但是 vsp 中尚未有这些宏，所以以后要去除这些宏 */
// ------------------------ 开始 ----------------------------
//mpw
//#define SCPU_SYSTEM_CLOCK   99000000
// nre
#define SCPU_SYSTEM_CLOCK   170000000
// fpga
//#define SCPU_SYSTEM_CLOCK   12000000

// ------------------------ 结束 ----------------------------


#define SPI_SPEED_LEVEL  40000000

static spi_xfer_t spi_priv = {
	.regs     = SPI_BASE_ADDR,
	.cs_regs  = (volatile uint32_t *)SPI_CS_ADDR,
	.fifo_len = -1,
};

#ifdef  CONFIG_DW_DMA

#define cpu_addr_to_dma(_addr) ({\
	uint32_t __addr = (uint32_t)(_addr);\
	__addr - (__addr >= 0xa0000000 ? 0xa0000000 : 0x40000000);\
})

static struct dw_dmac_priv spl_priv = { .temp = ~0, };

static inline void dw_chan_clean(int ch)
{
	spl_priv.dw_dmac->CLEAR.XFER[0] |=   0x01  << ch;
	spl_priv.dw_dmac->RAW.XFER[0]   &= ~(0x01  << ch);
	spl_priv.dw_dmac->MASK.XFER[0]  |=   0x101 << ch;
}

static uint32_t cfg_ctrl[] ={ /*  MEM 00   SR 01   SPI 10 */
	[0x00] = DWC_ME2ME_CTRL0,     // MEM  -> MEM
	[0x01] = DWC_ME2SR_CTRL0,     // MEM  -> SRAM
	[0x02] = DWC_ME2SP_CTRL0,     // MEM  -> SPI
	[0x04] = DWC_SR2ME_CTRL0,     // SRAM -> MEM
	[0x06] = DWC_SR2SP_CTRL0,     // SRAM -> SPI
	[0x08] = DWC_SP2ME_CTRL0,     // SPI  -> MEM
	[0x09] = DWC_SP2SR_CTRL0,     // SPI  -> SRAM
};

static uint32_t get_dma_ctrl(void *src, void *dest)
{
	uint32_t _SRC = (uint32_t)src;
	uint32_t _DST = (uint32_t)dest;
	int32_t  index;

	index  = (_SRC < 0xa0000000 ? 0 : _SRC < 0xa0110000 ? 1 : 2) << 2;
	index |= (_DST < 0xa0000000 ? 0 : _DST < 0xa0110000 ? 1 : 2);

	return cfg_ctrl[index];
}

static void dw_dmac_cfg(void *dst, void *src, uint32_t len, bool is_rx)
{
	dw_dma_regs_t  *dma = spl_priv.dw_dmac;
	static dw_lli_t tmp[2];
	void *tx_src, *tx_dst, *rx_src, *rx_dst;
	u32 tx_ctl, rx_ctl;

	spl_priv.dw_dmac->CFG[0] = 0;
	dw_chan_clean(SPI_CHAN_TX);
	dw_chan_clean(SPI_CHAN_RX);

	spl_priv.lli_tx = tmp;
	spl_priv.lli_rx = tmp + 1;

	if(is_rx){
		tx_src = &spl_priv.temp;
		tx_dst = src;
		rx_src = src;
		rx_dst = dst;
		tx_ctl = DWC_CTLL_DST_FIX | DWC_CTLL_SRC_FIX;
		rx_ctl = DWC_CTLL_DST_INC | DWC_CTLL_SRC_FIX;
	} else {
		tx_src = src;
		tx_dst = dst;
		rx_src = dst;
		rx_dst = &spl_priv.temp;
		tx_ctl = DWC_CTLL_DST_FIX | DWC_CTLL_SRC_INC;
		rx_ctl = DWC_CTLL_DST_FIX | DWC_CTLL_SRC_FIX;
	}

	/* config for tx */
	spl_priv.lli_tx->sar = cpu_addr_to_dma(tx_src);
	spl_priv.lli_tx->dar = cpu_addr_to_dma(tx_dst);
	spl_priv.lli_tx->ctl[0] = get_dma_ctrl(tx_src, tx_dst) | tx_ctl;
	spl_priv.lli_tx->ctl[1] = len >> 2;

	dma->CHAN[SPI_CHAN_TX].SAR[0] = spl_priv.lli_tx->sar;
	dma->CHAN[SPI_CHAN_TX].DAR[0] = spl_priv.lli_tx->dar;
	dma->CHAN[SPI_CHAN_TX].CTL[0] = spl_priv.lli_tx->ctl[0];
	dma->CHAN[SPI_CHAN_TX].CTL[1] = spl_priv.lli_tx->ctl[1];
	dma->CHAN[SPI_CHAN_TX].LLP[0] = cpu_addr_to_dma(spl_priv.lli_tx);
	spl_priv.lli_tx->ctl[0] &= ~(0x03 << 27);
	spl_priv.lli_tx->llp = 0;

	/* config for rx */
	spl_priv.lli_rx->sar    = cpu_addr_to_dma(rx_src);
	spl_priv.lli_rx->dar    = cpu_addr_to_dma(rx_dst);
	spl_priv.lli_rx->ctl[0] = get_dma_ctrl(rx_src, rx_dst) | rx_ctl;
	spl_priv.lli_rx->ctl[1] = len ;

	dma->CHAN[SPI_CHAN_RX].SAR[0] = spl_priv.lli_rx->sar;
	dma->CHAN[SPI_CHAN_RX].DAR[0] = spl_priv.lli_rx->dar;
	dma->CHAN[SPI_CHAN_RX].CTL[0] = spl_priv.lli_rx->ctl[0];
	dma->CHAN[SPI_CHAN_RX].CTL[1] = spl_priv.lli_rx->ctl[1];
	dma->CHAN[SPI_CHAN_RX].LLP[0] = cpu_addr_to_dma(spl_priv.lli_rx);
	spl_priv.lli_rx->ctl[0] &= ~(0x03 << 27);
	spl_priv.lli_rx->llp = 0;
}

static int simple_dma_send(uint8_t *dest, uint8_t *src, uint32_t len)
{
#ifdef   CONFIG_SPINAND_SPEED
	uint32_t temp = get_counter_us(0);
#endif

	dw_writel(spi_priv.regs, SPIM_DMACR, 0x03);
	dw_dmac_cfg(dest, src, len, 0);

#ifdef   CONFIG_SPINAND_SPEED
	dma_config_time += get_counter_us(temp);
#endif

	spl_priv.dw_dmac->CFG[0]   = 1;
	spl_priv.dw_dmac->CH_EN[0] = 0x303;

#ifdef   CONFIG_SPINAND_SPEED
	temp = get_counter_us(0);
#endif

	while((spl_priv.dw_dmac->RAW.XFER[0] & (0X01 << SPI_CHAN_TX)) == 0);
	while((spl_priv.dw_dmac->RAW.XFER[0] & (0X01 << SPI_CHAN_RX)) == 0);

#ifdef   CONFIG_SPINAND_SPEED
	spi_xfer_time += get_counter_us(temp);
#endif

	spl_priv.dw_dmac->CFG[0]   = 0;
	spl_priv.dw_dmac->CH_EN[0] = 0;

	return len;
}

static int simple_dma_recv(unsigned char *dest, unsigned char *src, unsigned len)
{
#ifdef   CONFIG_SPINAND_SPEED
	uint32_t temp = get_counter_us(0);
#endif

	dw_writel(spi_priv.regs, SPIM_DMACR,   0x03);
	dw_dmac_cfg(dest, src, len, 1);

#ifdef   CONFIG_SPINAND_SPEED
	dma_config_time += get_counter_us(temp);
#endif

	spl_priv.dw_dmac->CFG[0]   = 1;
	spl_priv.dw_dmac->CH_EN[0] = 0x303;

#ifdef   CONFIG_SPINAND_SPEED
	temp = get_counter_us(0);
#endif

	while((spl_priv.dw_dmac->RAW.XFER[0] & (0X01 << SPI_CHAN_TX)) == 0);
	while((spl_priv.dw_dmac->RAW.XFER[0] & (0X01 << SPI_CHAN_RX)) == 0);

#ifdef   CONFIG_SPINAND_SPEED
	spi_xfer_time += get_counter_us(temp);
#endif

	spl_priv.dw_dmac->CFG[0]   = 0;
	spl_priv.dw_dmac->CH_EN[0] = 0;

	return len;
}
#endif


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

int simple_xfer(uint8_t *tx, uint8_t *rx, uint32_t len, uint32_t flags)
{
	int ret = 0;

	dw_writel(spi_priv.regs, SPIM_ENR,   0);
	dw_writel(spi_priv.regs, SPIM_BAUDR, spi_priv.BAUDR_DIV);
	dw_writel(spi_priv.regs, SPIM_DMACR, 0);
	dw_writel(spi_priv.regs, SPIM_ENR,   1);

	if(flags & SPI_XFER_BEGIN)
		CS_ENABLE(0);

#ifdef CONFIG_DW_DMA
	u32 tmp_len = len & ~0x03;

	if((spi_priv.mode >> 11 == 0x1) && len >= 1024){
		if(rx)
			ret = simple_dma_recv(rx, (u8*)(spi_priv.regs + SPIM_RXDR), tmp_len);

		else if (tx)
			ret = simple_dma_send((u8*)(spi_priv.regs + SPIM_RXDR), tx, tmp_len);

		if(len != tmp_len && ret >= 0){
			len -= tmp_len;
			tx += tx ? tmp_len : 0;
			rx += rx ? tmp_len : 0;
			dw_writel(spi_priv.regs, SPIM_DMACR, 0);
		}else{
			goto out;
		}
	}
#endif

#ifdef   CONFIG_SPINAND_SPEED
	uint32_t temp1 = get_counter_us(0);
#endif

	spi_priv.len    = len;
	spi_priv.tx     = tx;
	spi_priv.tx_end = tx + len;
	spi_priv.rx     = rx;
	spi_priv.rx_end = rx +len;

	do{
		spi_write(&spi_priv);
		spi_read(&spi_priv);
	}while(spi_priv.rx < spi_priv.rx_end);

	ret += len;

#ifdef   CONFIG_SPINAND_SPEED
	poll_spi_wait += get_counter_us(temp1);
#endif

#ifdef CONFIG_DW_DMA
out:
#endif

	if (flags & SPI_XFER_END)
		CS_ENABLE(1);

	return ret;
}


void simple_spi_init(int bus, int cs, int speed, int mode)
{
	spi_priv.freq = speed;
	spi_priv.mode = mode;

	uint32_t div = SCPU_SYSTEM_CLOCK / speed;

	spi_priv.BAUDR_DIV = div < 2 ? 2 : div;

	dw_writel(spi_priv.regs, SPIM_ENR, 0);

	uint32_t newmask = dw_readl(spi_priv.regs, SPIM_IMR) & ~0xFF;
	dw_writel(spi_priv.regs, SPIM_IMR, newmask);
	dw_writel(spi_priv.regs, SPIM_BAUDR, spi_priv.BAUDR_DIV);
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

	dw_writel(spi_priv.regs, SPIM_RX_SAMPLE_DLY, speed > SPI_SPEED_LEVEL ? 2 : 0);
	dw_writel(spi_priv.regs, SPIM_RXFTLR,  RX_FIFO_LEN);
	dw_writel(spi_priv.regs, SPIM_SER,     1);

	#ifdef  CONFIG_DW_DMA
		dw_writel(spi_priv.regs, SPIM_DMATDLR, 0x08);
		dw_writel(spi_priv.regs, SPIM_DMARDLR, 0x07);
		dw_writel(spi_priv.regs, SPIM_DMACR,   0x03);

		spl_priv.dw_dmac = (dw_dma_regs_t*)GXSCPU_DMA_BASE;
		spl_priv.dw_dmac->CHAN[SPI_CHAN_TX].CFG[1] = 0x02;
		spl_priv.dw_dmac->CHAN[SPI_CHAN_TX].CFG[0] = 0;
		spl_priv.dw_dmac->CHAN[SPI_CHAN_RX].CFG[1] = 0x882;
		spl_priv.dw_dmac->CHAN[SPI_CHAN_RX].CFG[0] = 0;
	#endif

	dw_writel(spi_priv.regs, SPIM_ENR, 1);
}
