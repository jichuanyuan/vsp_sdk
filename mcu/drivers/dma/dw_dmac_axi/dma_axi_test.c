#include <common.h>
#include <string.h>
#include <stdint.h>
#include <driver/delay.h>
#include <driver/dma_axi.h>
#include <base_addr.h>
#include <driver/irq.h>
#include "dw_dmac_axi.h"

typedef struct {
	uint32_t channel;
	uint8_t* src;
	uint8_t* dar;
	uint32_t llp_cnt;
	uint32_t llp_cur;
	uint32_t len;
	uint32_t block_ts;
}dma_block_param_t;

static DW_DMAC_CH_CONFIG axi_dma_config = {0};
static volatile int dma_ready=0;
static dma_block_param_t param = {0};

static u64 holdrand = 1;
static u32 inline my_rand(void)
{
	return (((holdrand = holdrand * 214013L + 2531011L) >> 16 ) & 0x7fff);
}

static int compare_data(uint8_t *src, uint8_t *dst, uint32_t len) {
	uint32_t i;
	for (i = 0; i < len; ++i) {
		if (src[i] != dst[i]) {
			printf("MEMORY COMPARE ERROR: src = 0x%x, dst = 0x%x, index = 0x%x\n",
				src[i], dst[i], i);
			return -1;
		}
	}
	return 0;
}

static void dma_complete_cb(void* pdata)
{
	int channel = (int)(uintptr_t)pdata;
	dw_dma_release_channel(channel);
	dma_ready = 1;
	printf("dma int callback transfer finish\n");
}

static void dma_block_complete_cb(void* pdata)
{
	uint32_t len = 0;
	dma_block_param_t* ptr = (dma_block_param_t*) pdata;
	uint32_t dma_sar = dw_dma_get_dar(ptr->channel);
	uint32_t dma_dar = dw_dma_get_dar(ptr->channel);
	uint8_t* src = ptr->src + ptr->llp_cur * ptr->block_ts;
	uint8_t* dar = ptr->dar + ptr->llp_cur * ptr->block_ts;
	if(ptr->llp_cur + 1 >= ptr->llp_cnt) {
		len = ptr->len - ptr->llp_cur * ptr->block_ts;
		ptr->llp_cur = 0;
	}else {
		len = ptr->block_ts;
		ptr->llp_cur++;
	}

	if(compare_data(src, dar, len) == 0)
		printf("dma int block callback transfer correct src:0x%p, dar:0x%p, len:0x%x , dma_sar:0x%x, dma_dar:0x%x\n", src, dar, len, dma_sar, dma_dar);
	else
		printf("dma int block callback transfer error src:0x%p, dar:0x%p, len:0x%x ,  dma_sar:0x%x, dma_dar:0x%x\n", src, dar, len, dma_sar, dma_dar);
}

int dma_poll_and_int(uint8_t *src, uint8_t *dest, uint32_t len, uint8_t channel, uint8_t is_printf, uint8_t mode, uint8_t modify_src)
{
	uint8_t *temp;
	uint32_t temp_len=0;
	int i;

	if(!src || !dest)
		return -1;

	if (1 == is_printf) {
		printf("src addr : 0x%08x, dest addr : 0x%08x, len : %d B\n", (uint32_t)src, (uint32_t)dest, len);
	}
	if (modify_src == 1) {
		temp = src;
		for(i=0;i<len;i++){
			*temp++ = my_rand();
		}
	}
	memset(dest,0, len);
	if (1 == is_printf) {
		temp = src;
		for(i=0;i<len;i++) {
			if(i%16 == 0)
				printf("\n");
			printf("0x%02x ", *temp++);
		}

		temp = dest;
		for(i=0;i<len;i++) {
			if(i%16 == 0)
				printf("\n");
			printf("0x%02x ", *temp++);
		}
		printf("\n");
	}

	switch(axi_dma_config.src_trans_width) {
		case DWAXIDMAC_TRANS_WIDTH_8:
			temp_len = len;
			break;
		case DWAXIDMAC_TRANS_WIDTH_16:
			temp_len = len/2;
			break;
		case DWAXIDMAC_TRANS_WIDTH_32:
			temp_len = len/4;
			break;
		case DWAXIDMAC_TRANS_WIDTH_64:
			temp_len = len/8;
			break;
		default:
			printf("src_trans_width error\n");
			return -1;
	}
	//channel = dw_dma_select_channel();
	if (modify_src == 1) 
		axi_dma_config.block_ts = temp_len / 2;
	switch(mode) {
		case 0:
			axi_dma_config.flow_ctrl = DWAXIDMAC_TT_FC_MEM_TO_MEM_DMAC;
			axi_dma_config.src_mblk_type = 0;
			axi_dma_config.dst_mblk_type = 0;
			dw_dma_channel_config(channel, axi_dma_config);
			dw_dma_xfer_poll(dest,src,temp_len,channel);
			if (1 == is_printf)
				printf("memcpy block.\n");
			break;
		case 1:
			axi_dma_config.flow_ctrl = DWAXIDMAC_TT_FC_MEM_TO_MEM_DMAC;
			axi_dma_config.src_mblk_type = DWAXIDMAC_MBLK_TYPE_LL;
			axi_dma_config.dst_mblk_type = DWAXIDMAC_MBLK_TYPE_LL;
			dw_dma_channel_config(channel, axi_dma_config);
			dw_dma_xfer_poll_for_lli(dest,src,temp_len,channel, 0);
			if (1 == is_printf)
				printf("memcpy link list.\n");
			break;
		case 2:
			dma_ready = 0;
			axi_dma_config.flow_ctrl = DWAXIDMAC_TT_FC_MEM_TO_MEM_DMAC;
			axi_dma_config.src_mblk_type = 0;
			axi_dma_config.dst_mblk_type = 0;
			dw_dma_channel_config(channel, axi_dma_config);
			dw_dma_register_complete_callback(channel, dma_complete_cb,(void*)(uintptr_t)channel);
			dw_dma_xfer_int(dest,src,temp_len,channel);
			while(!dma_ready)
			{
				mdelay(50);
			}
			if (1 == is_printf)
				printf("memcpy block irq.\n");
			break;
		case 3:
			dma_ready = 0;
			axi_dma_config.flow_ctrl = DWAXIDMAC_TT_FC_MEM_TO_MEM_DMAC;
			axi_dma_config.src_mblk_type = DWAXIDMAC_MBLK_TYPE_LL;
			axi_dma_config.dst_mblk_type = DWAXIDMAC_MBLK_TYPE_LL;
			dw_dma_channel_config(channel, axi_dma_config);
			dw_dma_register_complete_callback(channel, dma_complete_cb,(void*)(uintptr_t)channel);
			dw_dma_xfer_int_for_lli(dest,src,temp_len,channel, 0);
			while(!dma_ready)
			{
				mdelay(50);
			}
			if (1 == is_printf)
				printf("memcpy link list irq.\n");
			break;
		case 4:
			param.channel = channel;
			param.src = src;
			param.dar = dest;
			param.len = temp_len;
			param.block_ts = axi_dma_config.block_ts;
			param.llp_cur = 0;
			param.llp_cnt = temp_len / axi_dma_config.block_ts + !!(temp_len % axi_dma_config.block_ts);
			dma_ready = 0;
			axi_dma_config.flow_ctrl = DWAXIDMAC_TT_FC_MEM_TO_MEM_DMAC;
			axi_dma_config.src_mblk_type = DWAXIDMAC_MBLK_TYPE_LL;
			axi_dma_config.dst_mblk_type = DWAXIDMAC_MBLK_TYPE_LL;
			dw_dma_channel_config(channel, axi_dma_config);
			dw_dma_register_block_complete_callback(channel, dma_block_complete_cb,(void*)&param);
			dw_dma_xfer_int_for_lli(dest,src, temp_len, channel, 1);
			if (1 == is_printf)
				printf("loopback memcpy link list irq.\n");
			break;
		default:
			printf("mode error\n");
			return -1;
	}

	if (1 == is_printf) {
		temp = dest;
		for(i=0;i<len;i++) {
			if(i%16 == 0)
				printf("\n");
			printf("0x%2x ", *temp++);
		}
		printf("\n");
	}

	if(compare_data(src, dest, len) != 0)
		return -1;

	return 0;
}


int axi_do_dma (void)
{
	uint8_t *src  = (uint8_t*) 0x40110000;
	uint8_t *dest = (uint8_t*) 0x40140000;
	uint32_t len      = 0x1000;
	uint32_t mode = 0, channel=0, is_printf = 0;

	axi_dma_config.src_master_select = AXI_MASTER_2;
	axi_dma_config.dst_master_select = AXI_MASTER_2;
	return dma_poll_and_int(src, dest, len, channel, is_printf, mode, 1);
}


int do_dma_m2m(void)
{
	uint8_t trans_width[] = {0, 1, 2};          ///< dma操作位宽 0:8bit  1:16bit  2:32bit  3:64bit
	uint8_t trans_width_index;

	uint8_t src_msize[] = {0, 1, 2, 3, 4, 5};   ///< dma 源通道burst 0:1 item  1:4 items   2:8 items   3: 16 items .... 7:256 items
	uint8_t src_msize_index;
	uint8_t dst_msize[] = {0, 1, 2, 3, 4, 5};   ///< dma 目的通道burst 0:1 item  1:4 items   2:8 items   3: 16 items .... 7:256 items
	uint8_t dst_msize_index;

	uint8_t src_addr_update = 0;                ///< dma 源通道地址更新方式 0:addr inc   1:addr no inc
	uint8_t dst_addr_update = 0;                ///< dma 目的通道地址更新方式 0:addr inc   1:addr no inc

	uint8_t src_master_select[] = {1};       ///< dma 源通道master选择 0:axi master 1   1: axi master 2
	uint8_t src_master_select_index = 0;
	uint8_t dst_master_select[] = {1};       ///< dma 目的通道master选择 0:axi master 1   1: axi master 2
	uint8_t dst_master_select_index = 0;

	uint32_t max_channel = DW_DMAC_MAX_CH - 1;   ///< dma 最大通道,例如：0~15, 设置成 15
	uint32_t channel_index;

	uint8_t dst_addr_index;
	uint8_t src_addr_index;

	uint32_t src_addr[] = {0x40040000, 0x40080000, 0x40100000}; // SRAM0,
	uint32_t dst_addr[] = {0x40108000, 0x40088000};

	uint32_t block_ts[] = {0x0, 0x200, 0x500};
	uint8_t block_ts_index;

	uint32_t test_len = 0x1000;
	int ret;

	uint8_t *tmp_data = NULL;
	int i;

	for(src_addr_index=0; src_addr_index < sizeof(src_addr)/sizeof(src_addr[0]); src_addr_index++) {
		for(dst_addr_index=0; dst_addr_index < sizeof(dst_addr)/sizeof(dst_addr[0]); dst_addr_index++) {
			for(src_master_select_index=0; src_master_select_index < sizeof(src_master_select)/sizeof(src_master_select[0]); src_master_select_index++) {
				for(dst_master_select_index=0; dst_master_select_index < sizeof(dst_master_select)/sizeof(dst_master_select[0]); dst_master_select_index++) {
					for(channel_index=0; channel_index <= max_channel; channel_index++) {
						for(src_msize_index=0; src_msize_index < sizeof(src_msize)/sizeof(src_msize[0]); src_msize_index++) {
							for(dst_msize_index=0; dst_msize_index < sizeof(dst_msize)/sizeof(dst_msize[0]); dst_msize_index++) {
								for(trans_width_index = 0; trans_width_index< sizeof(trans_width)/sizeof(trans_width[0]); trans_width_index++) {
										for(block_ts_index = 0; block_ts_index< sizeof(block_ts)/sizeof(block_ts[0]); block_ts_index++) {
										printf("[test env]\n");
										printf("src_addr = 0x%x\n", src_addr[src_addr_index]);
										printf("dst_addr = 0x%x\n", dst_addr[dst_addr_index]);
										printf("channel  = %d\n", channel_index);
										printf("len = %d B\n", test_len);
										printf("src_master = %d\n", src_master_select[src_master_select_index]);
										printf("dst_master = %d\n", dst_master_select[dst_master_select_index]);
										printf("trans_width = %d\n", trans_width[trans_width_index]);
										printf("src_msize = %d\n", src_msize[src_msize_index]);
										printf("dst_msize = %d\n", dst_msize[dst_msize_index]);
										printf("block_ts= %d\n", block_ts[block_ts_index]);
										axi_dma_config.src_trans_width  = trans_width[trans_width_index];
										axi_dma_config.dst_trans_width  = trans_width[trans_width_index];
										axi_dma_config.src_msize  = src_msize[src_msize_index];
										axi_dma_config.dst_msize  = dst_msize[dst_msize_index];
										axi_dma_config.src_addr_update  = src_addr_update;
										axi_dma_config.dst_addr_update  = dst_addr_update;
										axi_dma_config.src_master_select  = src_master_select[src_master_select_index];
										axi_dma_config.dst_master_select  = dst_master_select[dst_master_select_index];

										tmp_data = (uint8_t *)src_addr[src_addr_index];
										for (i = 0; i < test_len; i++) {
											*tmp_data = i;
										}

										memset((void *)dst_addr[dst_addr_index], 0, test_len);

										ret = dma_poll_and_int((uint8_t *)src_addr[src_addr_index],(uint8_t *)dst_addr[dst_addr_index],test_len,channel_index,0,0,0);
										if (ret == -1)
											return -1;
										ret = dma_poll_and_int((uint8_t *)src_addr[src_addr_index],(uint8_t *)dst_addr[dst_addr_index],test_len,channel_index,0,2,0);
										if (ret == -1)
											return -1;
										ret = dma_poll_and_int((uint8_t *)src_addr[src_addr_index],(uint8_t *)dst_addr[dst_addr_index],test_len,channel_index,0,3,0);
										if (ret == -1)
											return -1;

									}
								}
							}
						}
					}
				}
			}
		}
	}
	printf("dma memcopy test success !\n");
	return 0;
}

