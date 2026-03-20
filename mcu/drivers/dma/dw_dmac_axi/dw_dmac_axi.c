#include <common.h>
#include <string.h>
#include <driver/dma.h>
#include <driver/delay.h>
#include <driver/dma_axi.h>
#include <base_addr.h>
#include <driver/irq.h>
#include "dw_dmac_axi.h"

//static DW_DMAC_CH_CONFIG channel_config[DW_DMAC_MAX_CH];

#define CPU_ADDR_TO_DMA(_addr) ({                                 \
	uint32_t __addr = (uint32_t)(_addr);                          \
	__addr - (__addr >= 0xa0000000 ? 0xa0000000 : 0x40000000);    \
})

#define DMA_CHANNEL_LLP_SIZE     384    // (16*1024*1024/(4*1024*1024-1)+1)*sizeof(dw_lli_t)+DMA_LL_ALIGN_SIZE
#define DMA_LL_ALIGN_SIZE       64      // dma link list aligned size
#define DMA_BLOCK_TS 0x3FFFFF
#define DMA_DRAM_BASE 0x40000000


typedef struct {
	uint8_t             chan_used[DW_DMAC_MAX_CH];
	AXI_MASTER_SELECT   memory_master;           /*!< dma 访问内存的 master */
	uint32_t            block_ts[DW_DMAC_MAX_CH];
	uint8_t             llp_buf[DW_DMAC_MAX_CH][DMA_CHANNEL_LLP_SIZE];
	dw_lli_t*           lli[DW_DMAC_MAX_CH];
	void                (*dw_dma_callback[DW_DMAC_MAX_CH])(void *);  /*!< dma 传输完成回调函数 */
	void                *dw_dma_callback_param[DW_DMAC_MAX_CH];      /*!< dma 回调参数 */
	void                (*dw_dma_block_callback[DW_DMAC_MAX_CH])(void *);  /*!< dma block传输完成回调函数 */
	void                *dw_dma_block_callback_param[DW_DMAC_MAX_CH];      /*!< dma block传输回调参数 */
} DW_DMAC_PRIV_T;

static DW_DMAC_PRIV_T dw_dmac_axi_priv_var = {0};
static DW_DMAC_PRIV_T *priv = &dw_dmac_axi_priv_var;


static int is_debug = 0;

typedef union {
	unsigned long long ll;
	struct {
		uint32_t low;
		uint32_t high;
	};
} DWunion;

SECTION_SRAM_TEXT
static inline unsigned long long lshift(unsigned long long u, int b)
{
	const DWunion uu = {.ll = u};
	const int bm = 32 - b;
	DWunion w;

	if (b == 0)
		return u;

	if (bm <= 0) {
		w.low = 0;
		w.high = (uint32_t) uu.low << -bm;
	} else {
		uint32_t carries = (uint32_t) uu.low >> bm;

		w.low = (uint32_t) uu.low << b;
		w.high = ((uint32_t) uu.high << b) | carries;
	}

	return w.ll;
}

SECTION_SRAM_TEXT
void dw_list_set(dw_lli_t *lli, dw_lli_t *head, int32_t count, int len, uint8_t wide, int dma_channel, int list_loopback)
{
	dw_lli_t *plli = head;
	unsigned int index[2] = { priv->block_ts[dma_channel], 0};
	unsigned long long sar_add  = index[0x01 & ((lli)->ctl_lo >> 4)] * (wide);
	unsigned long long dar_add  = index[0x01 & ((lli)->ctl_lo >> 6)] * (wide);
	int32_t i = 0;
	while(i < count-1){
		plli->sar    = (lli)->sar + sar_add * i;
		plli->dar    = (lli)->dar + dar_add * i;
		plli->ctl_lo = (lli)->ctl_lo;
		plli->ctl_hi = (lli)->ctl_hi;
		plli->block_ts_lo = priv->block_ts[dma_channel] - 1;
		plli->llp    = CPU_ADDR_TO_DMA(plli + 1) | priv->memory_master;
		++plli; ++i;
	}
	plli->sar         = (lli)->sar + sar_add * i;
	plli->dar         = (lli)->dar + dar_add * i;
	plli->ctl_lo      = (lli)->ctl_lo;
	plli->block_ts_lo = len % priv->block_ts[dma_channel]? (len % priv->block_ts[dma_channel] - 1) : (priv->block_ts[dma_channel] - 1);
	if(list_loopback) {
		plli->llp = CPU_ADDR_TO_DMA(head) | priv->memory_master;
		plli->ctl_hi      = (lli)->ctl_hi;
	} else {
		plli->llp         = 0;
		plli->ctl_hi      = (lli)->ctl_hi | (1 << 30);
	}
}

SECTION_SRAM_TEXT
static inline unsigned long long dma_read_reg(unsigned int reg)
{
	unsigned long long value;
	value = *((volatile unsigned long long *)(reg));
	return value;
}

SECTION_SRAM_TEXT
static inline void dma_write_reg(unsigned int reg, unsigned long long value)
{
	*((volatile unsigned long long *)(reg)) = value;
	return ;
}

SECTION_SRAM_TEXT
static inline int dma_set_bit_value(unsigned long long *reg_value, int bit_start,
	unsigned long long mask,unsigned long set_value)
{
	unsigned long long temp=0;
	unsigned long long value = (unsigned long long)set_value;
	*reg_value &= ~mask;
	if(lshift(value, bit_start) > mask) {
		printf("error value\n");
		return -1;
	}
	temp = lshift(value, bit_start) & mask;
	*reg_value |= temp;
	return 0;
}

#if 0
static void dw_chan_clean(int ch)
{
	//CHAN_CLEAN(&priv->dw_dmac->CLEAR, |=,  0x01  << ch );
	//CHAN_CLEAN(&priv->dw_dmac->RAW,   &=, ~(0x01 << ch));
	//CHAN_CLEAN(&priv->dw_dmac->MASK,  |=,  0x101 << ch);
}


static void display_interrupt(int dma_channel)
{
	printf("channel %d isr int status en is %llx\n",dma_channel, dma_read_reg(DMA_CHXINTSTATUSEN(dma_channel)));
	printf("channel %d isr int status is %llx\n",dma_channel, dma_read_reg(DMA_CHXINTSTATUS(dma_channel)));
	printf("channel %d isr int signal en is %llx\n",dma_channel, dma_read_reg(DMA_CHXINTSIGNALEN(dma_channel)));
	printf("channel %d isr int clear is %llx\n",dma_channel, dma_read_reg(DMA_CHXINTCLEAR(dma_channel)));	
}
#endif

SECTION_SRAM_TEXT
static void dma_reset(void)
{
	unsigned long long temp;
	dma_write_reg(DMA_RESETREG, 0x01);
	while(1) {
		temp = dma_read_reg(DMA_RESETREG);
		if(0 == temp)
			break;
	}
}

SECTION_SRAM_TEXT
static void display_regs(int dma_channel)
{
	printf("DMA_CFGREG(%lx) is %llx\n",DMA_CFGREG, dma_read_reg(DMA_CFGREG));
	printf("DMA_CHENREG(%lx) is %llx\n",DMA_CHENREG, dma_read_reg(DMA_CHENREG));
	printf("INTSTATUSREG(%lx) is %llx\n",DMA_INTSTATUSREG, dma_read_reg(DMA_INTSTATUSREG));
	printf("INTSTATEREG(%lx) is %llx\n",DMA_INTSTATEREG, dma_read_reg(DMA_INTSTATEREG));
	printf("RESETREG(%lx) is %llx\n",DMA_RESETREG, dma_read_reg(DMA_RESETREG));
	printf("LOWPOWER_CFGREG(%lx) is %llx\n",DMA_LOWPOWER_CFGREG, dma_read_reg(DMA_LOWPOWER_CFGREG));
	printf("DMA_CHXSAR(%lx) is %llx\n",DMA_CHXSAR(dma_channel), dma_read_reg(DMA_CHXSAR(dma_channel)));
	printf("DMA_CHXDAR(%lx) is %llx\n",DMA_CHXDAR(dma_channel), dma_read_reg(DMA_CHXDAR(dma_channel)));
	printf("DMA_CHXBLKTS(%lx) is %llx\n",DMA_CHXBLKTS(dma_channel), dma_read_reg(DMA_CHXBLKTS(dma_channel)));
	printf("DMA_CHXCTL(%lx) is %llx\n", DMA_CHXCTL(dma_channel), dma_read_reg(DMA_CHXCTL(dma_channel)));
	printf("DMA_CHXCFG(%lx) is %llx\n", DMA_CHXCFG(dma_channel), dma_read_reg(DMA_CHXCFG(dma_channel)));
	printf("DMA_CHXLLP(%lx) is %llx\n", DMA_CHXLLP(dma_channel), dma_read_reg(DMA_CHXLLP(dma_channel)));
	printf("DMA_CHXSTATUS(%lx) is %llx\n", DMA_CHXSTATUS(dma_channel), dma_read_reg(DMA_CHXSTATUS(dma_channel)));
	printf("DMA_CHXSWHSSRC(%lx) is %llx\n", DMA_CHXSWHSSRC(dma_channel), dma_read_reg(DMA_CHXSWHSSRC(dma_channel)));
	printf("DMA_CHXSWHSDST(%lx) is %llx\n", DMA_CHXSWHSDST(dma_channel), dma_read_reg(DMA_CHXSWHSDST(dma_channel)));
	printf("DMA_CHXINTSTATUSEN(%lx) is %llx\n", DMA_CHXINTSTATUSEN(dma_channel), dma_read_reg(DMA_CHXINTSTATUSEN(dma_channel)));
	printf("DMA_CHXINTSTATUS(%lx) is %llx\n",  DMA_CHXINTSTATUS(dma_channel), dma_read_reg(DMA_CHXINTSTATUS(dma_channel)));
	printf("DMA_CHXINTSIGNALEN(%lx) is %llx\n",  DMA_CHXINTSIGNALEN(dma_channel), dma_read_reg(DMA_CHXINTSIGNALEN(dma_channel)));
}

SECTION_SRAM_TEXT
static void dw_dma_enable(void)
{
	unsigned long long val;

	val = dma_read_reg(DMA_CFGREG);
	val |= (INT_EN_MASK|DMAC_EN_MASK);
	dma_write_reg(DMA_CFGREG, val);
}

#if 0
static void dw_dma_disable(void)
{
	unsigned long long val;

	val = dma_read_reg(DMA_CFGREG);
	val &= ~INT_EN_MASK;
	dma_write_reg(DMA_CFGREG, val);
}
#endif

SECTION_SRAM_TEXT
static void dw_dma_channel_enable(int dma_channel)
{
	unsigned long long reg_value;

	reg_value = dma_read_reg(DMA_CHENREG);
	reg_value |= lshift(((1<<DMAC_CHAN_EN_SHIFT) |(1<<DMAC_CHAN_EN_WE_SHIFT)), dma_channel);
	dma_write_reg(DMA_CHENREG, reg_value);
}

SECTION_SRAM_TEXT
static void dw_dma_channel_suspend(int dma_channel)
{
	unsigned long long reg_value;

	reg_value = dma_read_reg(DMA_CHENREG);
	reg_value |= lshift(((1<<DMAC_CHAN_SUSP_SHIFT) |(1<<DMAC_CHAN_SUSP_WE_SHIFT)), dma_channel);
	dma_write_reg(DMA_CHENREG, reg_value);

}

SECTION_SRAM_TEXT
static void dw_dma_channel_disable(int dma_channel)
{
	unsigned long long reg_value;
	reg_value = dma_read_reg(DMA_CHENREG);
	reg_value &= ~lshift((1<<DMAC_CHAN_EN_SHIFT), dma_channel);
	reg_value |= lshift((1<<DMAC_CHAN_EN_WE_SHIFT), dma_channel);

	dma_write_reg(DMA_CHENREG, reg_value);

}

SECTION_SRAM_TEXT
static void dw_dma_enable_int(int dma_channel)
{
	unsigned long long reg_value;

	reg_value = dma_read_reg(DMA_CHXINTSIGNALEN(dma_channel));
	reg_value = DWAXIDMAC_IRQ_DMA_TRF;
	if(priv->dw_dma_block_callback[dma_channel])
		reg_value |= DWAXIDMAC_IRQ_BLOCK_TRF;
	dma_write_reg(DMA_CHXINTSIGNALEN(dma_channel),reg_value);
}

SECTION_SRAM_TEXT
static void dw_dma_disable_int(int dma_channel)
{
	unsigned long long reg_value;

	reg_value = dma_read_reg(DMA_CHXINTSIGNALEN(dma_channel));
	reg_value &= ~(DWAXIDMAC_IRQ_DMA_TRF);
	dma_write_reg(DMA_CHXINTSIGNALEN(dma_channel),reg_value);
}

SECTION_SRAM_TEXT
static void dw_dma_disable_all_int(int dma_channel)
{
	unsigned long long reg_value;

	reg_value = dma_read_reg(DMA_CHXINTSIGNALEN(dma_channel));
	reg_value &= ~(DWAXIDMAC_IRQ_ALL);
	dma_write_reg(DMA_CHXINTSIGNALEN(dma_channel),reg_value);
}

SECTION_SRAM_TEXT
static void dw_dma_enable_status(int dma_channel)
{
	unsigned long long reg_value;

	reg_value = dma_read_reg(DMA_CHXINTSTATUSEN(dma_channel));
	reg_value = DWAXIDMAC_IRQ_DMA_TRF | DWAXIDMAC_IRQ_SUSPENDED | DWAXIDMAC_IRQ_DISABLED;
	if(priv->dw_dma_block_callback[dma_channel])
		reg_value |= DWAXIDMAC_IRQ_BLOCK_TRF;
	dma_write_reg(DMA_CHXINTSTATUSEN(dma_channel),reg_value);
}

SECTION_SRAM_TEXT
static void dw_dma_clear_int(int dma_channel)
{
	unsigned long long reg_value;

	reg_value = dma_read_reg(DMA_CHXINTCLEAR(dma_channel));
	reg_value = DWAXIDMAC_IRQ_ALL;
	dma_write_reg(DMA_CHXINTCLEAR(dma_channel),reg_value);
}

SECTION_SRAM_TEXT
static void dw_dma_clear_block_int(int dma_channel)
{
	unsigned long long reg_value;

	reg_value = DWAXIDMAC_IRQ_BLOCK_TRF;
	dma_write_reg(DMA_CHXINTCLEAR(dma_channel),reg_value);
}

SECTION_SRAM_TEXT
static int dw_dma_complete(int irq, void *pdata)
{
	unsigned long long status;
	int channel;

	for (channel=0; channel<DW_DMAC_MAX_CH; channel++) {
		status = dma_read_reg(DMA_CHXINTSTATUS(channel));
		if(status & DWAXIDMAC_IRQ_BLOCK_TRF) {
			dw_dma_clear_block_int(channel);
			if (priv->dw_dma_block_callback[channel])
				priv->dw_dma_block_callback[channel](priv->dw_dma_block_callback_param[channel]);
		}
		if(status & DWAXIDMAC_IRQ_DMA_TRF) {
			dw_dma_clear_int(channel);
			dw_dma_disable_int(channel);
			if (priv->dw_dma_callback[channel])
				priv->dw_dma_callback[channel](priv->dw_dma_callback_param[channel]);
		}
		//printf("channel %d isr int status is %llx\n",i, dma_read_reg(DMA_CHXINTSTATUS(i)));
	}
	//printf("channel %d dma_complete int\n",channel);
	//gx_free_irq(IRQ_NUM_DMA);
	return 0;
}

SECTION_SRAM_TEXT
int dw_dma_select_channel()
{
	int i = 0;
	uint32_t irq_state;

	irq_state = gx_lock_irq_save();
	for(i=0;i<DW_DMAC_MAX_CH;i++) {
		if (priv->chan_used[i] == 0) {
			priv->chan_used[i] = 1;
			gx_unlock_irq_restore(irq_state);
			return i;
		}
	}
	gx_unlock_irq_restore(irq_state);
	printf("no enough channel\n");
	return -1;
}

SECTION_SRAM_TEXT
void dw_dma_release_channel(int channel)
{
	uint32_t irq_state;

	irq_state = gx_lock_irq_save();
	priv->chan_used[channel] = 0;
	priv->dw_dma_callback[channel] = NULL;
	priv->dw_dma_callback_param[channel] = NULL;
	priv->dw_dma_block_callback[channel] = NULL;
	priv->dw_dma_block_callback_param[channel] = NULL;
	gx_unlock_irq_restore(irq_state);
}

SECTION_SRAM_TEXT
void dw_dma_register_complete_callback(int channel, void *func, void *param)
{
	priv->dw_dma_callback[channel] = func;
	priv->dw_dma_callback_param[channel] = param;
	return;
}

SECTION_SRAM_TEXT
void dw_dma_register_block_complete_callback(int channel, void *func, void *param)
{
	priv->dw_dma_block_callback[channel] = func;
	priv->dw_dma_block_callback_param[channel] = param;
	return;
}

SECTION_SRAM_TEXT
int dw_dma_channel_config(int dma_channel, DW_DMAC_CH_CONFIG config)
{
	unsigned long long reg_value;
	int ret = 0;

	/////////////////////////////////////////////////////////////
	//now setting CHXCTL REG
	reg_value = dma_read_reg(DMA_CHXCTL(dma_channel));

	if(config.src_axi_burst_len > 0) {
		ret |= dma_set_bit_value(&reg_value,CH_CTL_L_ARLEN_POS,CH_CTL_L_ARLEN_MASK,config.src_axi_burst_len - 1);
		ret |= dma_set_bit_value(&reg_value,CH_CTL_L_ARLEN_EN_POS,DMA_BIT(CH_CTL_L_ARLEN_EN_POS),1);
	}
	if(config.dst_axi_burst_len > 0) {
		ret |= dma_set_bit_value(&reg_value,CH_CTL_L_AWLEN_POS,CH_CTL_L_AWLEN_MASK,config.dst_axi_burst_len - 1);
		ret |= dma_set_bit_value(&reg_value,CH_CTL_L_AWLEN_EN_POS,DMA_BIT(CH_CTL_L_AWLEN_EN_POS),1);
	}

	//set IOC block transfer
	ret = dma_set_bit_value(&reg_value,CH_CTL_H_IOC_BLKTFR_POS,CH_CTL_H_IOC_BLKTFR_MASK, 1);
	//set msize
	ret = dma_set_bit_value(&reg_value,CH_CTL_L_DST_MSIZE_POS,CH_CTL_L_DST_MSIZE_MASK,config.dst_msize);
	ret |= dma_set_bit_value(&reg_value,CH_CTL_L_SRC_MSIZE_POS,CH_CTL_L_SRC_MSIZE_MASK,config.src_msize);
	//set tr width
	ret |= dma_set_bit_value(&reg_value,CH_CTL_L_DST_WIDTH_POS,CH_CTL_L_DST_WIDTH_MASK,config.dst_trans_width);
	ret |= dma_set_bit_value(&reg_value,CH_CTL_L_SRC_WIDTH_POS,CH_CTL_L_SRC_WIDTH_MASK,config.src_trans_width);

	//set dst/src addr increase
	if(DWAXIDMAC_CH_CTL_L_INC == config.dst_addr_update) {
		ret |= dma_set_bit_value(&reg_value,CH_CTL_L_DST_INC_POS,CH_CTL_L_DST_INC_POS_MASK,0x0);
	} else if(DWAXIDMAC_CH_CTL_L_NOINC == config.dst_addr_update) {
		ret |= dma_set_bit_value(&reg_value,CH_CTL_L_DST_INC_POS,CH_CTL_L_DST_INC_POS_MASK,0x1);
	} else {
		printf("error addr dst inc param\n");
		ret |= -1;
	}
	if(DWAXIDMAC_CH_CTL_L_INC == config.src_addr_update) {
		ret |= dma_set_bit_value(&reg_value,CH_CTL_L_SRC_INC_POS,CH_CTL_L_SRC_INC_POS_MASK,0x0);
	} else if(DWAXIDMAC_CH_CTL_L_NOINC == config.src_addr_update) {
		ret |= dma_set_bit_value(&reg_value,CH_CTL_L_SRC_INC_POS,CH_CTL_L_SRC_INC_POS_MASK,0x1);
	} else {
		printf("error addr src inc param\n");
		ret |= -1;
	}

	//AXI master select //mem2mem is 0x1 0x01
	if(AXI_MASTER_1 == config.dst_master_select) {
		ret |= dma_set_bit_value(&reg_value,CH_CTL_L_DST,CH_CTL_L_DST_MASK,0x0);
	} else if(AXI_MASTER_2 == config.dst_master_select) {
		ret |= dma_set_bit_value(&reg_value,CH_CTL_L_DST,CH_CTL_L_DST_MASK,0x1);
	} else {
		printf("error addr dst inc param\n");
	}
	if(AXI_MASTER_1 == config.src_master_select) {
		ret |= dma_set_bit_value(&reg_value,CH_CTL_L_SRC,CH_CTL_L_SRC_MASK,0x0);
	} else if(AXI_MASTER_2 == config.src_master_select) {
		ret |= dma_set_bit_value(&reg_value,CH_CTL_L_SRC,CH_CTL_L_SRC_MASK,0x1);
	} else {
		printf("error addr dst inc param\n");
	}
	dma_write_reg(DMA_CHXCTL(dma_channel),reg_value);

	////////////////////////////////////////////////////////////////
	//now setting CHXCFG REG
	reg_value = dma_read_reg(DMA_CHXCFG(dma_channel));
	//set dir and dataflow
	ret |= dma_set_bit_value(&reg_value,CH_CFG_L_TT_FC_POS,CH_CFG_L_TT_FC_MASK,config.flow_ctrl);

	//set src/dst handshaking mode.
	//hardware or software
	if(DWAXIDMAC_HS_SEL_HW == config.dst_hs_select) {
		ret |= dma_set_bit_value(&reg_value,CH_CFG_L_HS_SEL_DST_POS,CH_CFG_L_HS_SEL_DST_POS_MASK,0x0);
	} else if(DWAXIDMAC_HS_SEL_SW == config.dst_hs_select) {
		ret |= dma_set_bit_value(&reg_value,CH_CFG_L_HS_SEL_DST_POS,CH_CFG_L_HS_SEL_DST_POS_MASK,0x1);
	} else {
		printf("error dst handshake mode\n");
		ret |= -1;
	}
	if(DWAXIDMAC_HS_SEL_HW == config.src_hs_select) {
		ret |= dma_set_bit_value(&reg_value,CH_CFG_L_HS_SEL_SRC_POS,CH_CFG_L_HS_SEL_SRC_POS_MASK,0x0);
	} else if(DWAXIDMAC_HS_SEL_SW == config.src_hs_select) {
		ret |= dma_set_bit_value(&reg_value,CH_CFG_L_HS_SEL_SRC_POS,CH_CFG_L_HS_SEL_SRC_POS_MASK,0x1);
	} else {
		printf("error src handshake mode\n");
		ret |= -1;
	}
	//set dst/src per
	ret |= dma_set_bit_value(&reg_value,CH_CFG_L_DST_PER_POS,CH_CFG_L_DST_PER_MASK,config.dst_per);
	ret |= dma_set_bit_value(&reg_value,CH_CFG_L_SRC_PER_POS,CH_CFG_L_SRC_PER_MASK,config.src_per);

	ret |= dma_set_bit_value(&reg_value,CH_CFG_L_SRC_MULTBLK_TYPE_POS,CH_CFG_L_SRC_MULTBLK_TYPE_MASK,config.src_mblk_type);
	ret |= dma_set_bit_value(&reg_value,CH_CFG_L_DST_MULTBLK_TYPE_POS,CH_CFG_L_DST_MULTBLK_TYPE_MASK,config.dst_mblk_type);

	dma_write_reg(DMA_CHXCFG(dma_channel),reg_value);
	if (0 == config.block_ts)
		priv->block_ts[dma_channel] = DMA_BLOCK_TS;
	else
		priv->block_ts[dma_channel] = config.block_ts;

	return ret;
}

SECTION_SRAM_TEXT
int dw_dma_xfer(void *dst, void *src, int len, int dma_channel)
{
	unsigned long long reg_value;

	dw_dma_enable();
	dw_dma_clear_int(dma_channel);
	dw_dma_enable_status(dma_channel);
	//dw_dma_enable_int(dma_channel);

	//set src/dst address
	reg_value = (unsigned long long)(CPU_ADDR_TO_DMA(src));
	dma_write_reg(DMA_CHXSAR(dma_channel),reg_value);

	reg_value = (unsigned long long)(CPU_ADDR_TO_DMA(dst));
	dma_write_reg(DMA_CHXDAR(dma_channel),reg_value);

	//set data len
	reg_value = (unsigned long long)(len-1);
	dma_write_reg(DMA_CHXBLKTS(dma_channel),reg_value);

	if(1 == is_debug)
		display_regs(dma_channel);
	dw_dma_channel_enable(dma_channel);

	return 0;
}

SECTION_SRAM_TEXT
int dw_dma_xfer_for_lli(void *dst, void *src, int len, int dma_channel, int list_loopback)
{
	uint32_t lli_cnt;
	dw_lli_t lli;
	unsigned long long ctl = dma_read_reg(DMA_CHXCTL(dma_channel));

	dw_dma_enable();
	dw_dma_clear_int(dma_channel);
	dw_dma_enable_status(dma_channel);

	lli.sar    = (unsigned long long)(CPU_ADDR_TO_DMA(src));
	lli.dar    = (unsigned long long)(CPU_ADDR_TO_DMA(dst));
	lli.ctl_lo = (unsigned int)(ctl & 0xFFFFFFFF);
	lli.ctl_hi = (unsigned int)(((ctl >> 32) & 0xBFFFFFFF) | 0x80000000);

	dma_write_reg(DMA_CHXSAR(dma_channel), lli.sar);
	dma_write_reg(DMA_CHXDAR(dma_channel), lli.dar);

	lli_cnt = len / priv->block_ts[dma_channel] + !!(len % priv->block_ts[dma_channel]);

	// TODO: for any length. max length 16MB
	if ((lli_cnt * sizeof(dw_lli_t)) > (DMA_CHANNEL_LLP_SIZE-DMA_LL_ALIGN_SIZE))
		return -1;

	dw_list_set(&lli, priv->lli[dma_channel], lli_cnt, len, 1 << ((ctl >> CH_CTL_L_SRC_WIDTH_POS) & 0x7), dma_channel, list_loopback);

	dma_write_reg(DMA_CHXLLP(dma_channel),(unsigned long long)(CPU_ADDR_TO_DMA(priv->lli[dma_channel]) | priv->memory_master));

	dw_dma_channel_enable(dma_channel);

	if(1 == is_debug)
		display_regs(dma_channel);

	return 0;
}
// the procedure(channel disable prior to transfer completion without suspend)
// follows the guide in the page 90 of the user manual
SECTION_SRAM_TEXT
int dw_dmac_channel_abort(int dma_channel)
{
	unsigned long long reg_value;

	dw_dma_channel_suspend(dma_channel);

	//wait disable finished
	while(1) {
		reg_value = dma_read_reg(DMA_CHXINTSTATUS(dma_channel));
		if ((DWAXIDMAC_IRQ_SUSPENDED & reg_value) > 0)
			break;
	}

	//disable dma channel
	dw_dma_channel_disable(dma_channel);

	//wait disable finished
	while(1) {
		reg_value = dma_read_reg(DMA_CHXINTSTATUS(dma_channel));
		if ((DWAXIDMAC_IRQ_DISABLED & reg_value) > 0 )
			break;
	}

	dw_dma_clear_int(dma_channel);
	dw_dma_release_channel(dma_channel);
	return 0;
}

SECTION_SRAM_TEXT
int dw_dma_wait_complete_timeout(int dma_channel, unsigned int timeout_ms)
{
	unsigned long long reg_value;
	unsigned int start;
	start = get_time_ms();
	while((get_time_ms() - start) < timeout_ms) {
		reg_value = dma_read_reg(DMA_CHXINTSTATUS(dma_channel));
		reg_value &= (DWAXIDMAC_IRQ_DMA_TRF);
		if (DWAXIDMAC_IRQ_DMA_TRF == reg_value) {
			//printf("dma finish\n");
			dw_dma_clear_int(dma_channel);
			dw_dma_release_channel(dma_channel);
			return 0;
		}
	}
	printf("dma timeout and abort\n");
	dw_dmac_channel_abort(dma_channel);
	return -1;
}

SECTION_SRAM_TEXT
int dw_dma_wait_complete(int dma_channel)
{
	unsigned long long reg_value;

	while(1) {
		reg_value = dma_read_reg(DMA_CHXINTSTATUS(dma_channel));
		reg_value &= (DWAXIDMAC_IRQ_DMA_TRF);
		if (DWAXIDMAC_IRQ_DMA_TRF == reg_value) {
			//printf("dma finish\n");
			break;
		}
	}

	dw_dma_clear_int(dma_channel);
	dw_dma_release_channel(dma_channel);
	return 0;
}

SECTION_SRAM_TEXT
int dw_dma_xfer_poll(void *dst, void *src, int len, int dma_channel)
{
	dw_dma_xfer(dst,src,len,dma_channel);
	dw_dma_wait_complete(dma_channel);

	return 0;
}

SECTION_SRAM_TEXT
int dw_dma_xfer_poll_for_lli(void *dst, void *src, int len, int dma_channel, int list_loopback)
{
	dw_dma_xfer_for_lli(dst,src,len,dma_channel, list_loopback);
	dw_dma_wait_complete(dma_channel);
	return 0;
}

SECTION_SRAM_TEXT
int dw_dma_xfer_int(void *dst, void *src, int len, int dma_channel)
{
	unsigned long long reg_value;

	//dw_dma_clear_int(dma_channel);
	dw_dma_enable_int(dma_channel);
	dw_dma_enable_status(dma_channel);

	//gx_request_irq(IRQ_NUM_DMA, (irq_handler_t)dw_dma_complete, NULL);

	//set src/dst address
	reg_value = (unsigned long long)(CPU_ADDR_TO_DMA(src));
	dma_write_reg(DMA_CHXSAR(dma_channel),reg_value);

	reg_value = (unsigned long long)(CPU_ADDR_TO_DMA(dst));
	dma_write_reg(DMA_CHXDAR(dma_channel),reg_value);

	//set data len
	reg_value = (unsigned long long)(len-1);
	dma_write_reg(DMA_CHXBLKTS(dma_channel),reg_value);

	if(1 == is_debug)
		display_regs(dma_channel);

	dw_dma_enable();
	dw_dma_channel_enable(dma_channel);

	return 0;
}

SECTION_SRAM_TEXT
int dw_dma_xfer_int_for_lli(void *dst, void *src, int len, int dma_channel, int list_loopback)
{
	uint32_t lli_cnt;
	dw_lli_t lli;
	unsigned long long ctl = dma_read_reg(DMA_CHXCTL(dma_channel));

	//dw_dma_clear_int(dma_channel);
	dw_dma_enable_int(dma_channel);
	dw_dma_enable_status(dma_channel);

	lli.sar    = (unsigned long long)(CPU_ADDR_TO_DMA(src));
	lli.dar    = (unsigned long long)(CPU_ADDR_TO_DMA(dst));
	lli.ctl_lo = (unsigned int)(ctl & 0xFFFFFFFF);
	lli.ctl_hi = (unsigned int)(((ctl >> 32) & 0xBFFFFFFF) | 0x80000000);

	dma_write_reg(DMA_CHXSAR(dma_channel), lli.sar);
	dma_write_reg(DMA_CHXDAR(dma_channel), lli.dar);

	lli_cnt = len / priv->block_ts[dma_channel] + !!(len % priv->block_ts[dma_channel]);

	// TODO: for any length. max length 16MB
	if ((lli_cnt * sizeof(dw_lli_t)) > (DMA_CHANNEL_LLP_SIZE-DMA_LL_ALIGN_SIZE))
		return -1;

	dw_list_set(&lli, priv->lli[dma_channel], lli_cnt, len, 1 << ((ctl >> CH_CTL_L_SRC_WIDTH_POS) & 0x7), dma_channel, list_loopback);

	dma_write_reg(DMA_CHXLLP(dma_channel),(unsigned long long)(CPU_ADDR_TO_DMA(priv->lli[dma_channel]) | priv->memory_master));

	dw_dma_enable();
	dw_dma_channel_enable(dma_channel);

	if(1 == is_debug)
		display_regs(dma_channel);

	return 0;
}

SECTION_SRAM_TEXT
unsigned int dw_dma_get_default_max_ts_block(void)
{
	return DMA_BLOCK_TS;
}

SECTION_SRAM_TEXT
int dw_dma_calc_list_count(unsigned int ts_block, unsigned int len)
{
	if (len > ts_block)
		return (len / ts_block + !!(len % ts_block));
	else
		return 0;

}

SECTION_SRAM_TEXT
unsigned int dw_dma_get_sar(int channel)
{
	return dma_read_reg(DMA_CHXSAR(channel)) | DMA_DRAM_BASE;
}

unsigned int dw_dma_get_dar(int channel)
{
	return dma_read_reg(DMA_CHXDAR(channel)) | DMA_DRAM_BASE;
}

SECTION_SRAM_TEXT
unsigned int dw_dma_get_llp(int channel)
{
	return dma_read_reg(DMA_CHXLLP(channel)) | DMA_DRAM_BASE;
}

SECTION_SRAM_TEXT
void dw_dmac_init(void)
{
	dma_reset();
	memset(priv, 0, sizeof(DW_DMAC_PRIV_T));
	priv->memory_master = AXI_MASTER_2;
	for (int i = 0; i < DW_DMAC_MAX_CH; i++) {
		priv->lli[i] = (dw_lli_t *)roundup((unsigned int)priv->llp_buf[i], DMA_LL_ALIGN_SIZE);
		priv->chan_used[i] = 0;
		dw_dma_disable_all_int(i);
	}
	gx_request_irq(MCU_IRQ_DMA, (irq_handler_t)dw_dma_complete, NULL);
	is_debug = 0;
}

void dw_dmac_debug(int debug)
{
	is_debug = debug;
}

