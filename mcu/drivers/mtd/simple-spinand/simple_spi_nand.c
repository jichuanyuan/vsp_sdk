#include <common.h>
#include <driver/delay.h>
#include <string.h>
#include "driver/simple_spi_nand.h"
#include "driver/simple_spi.h"
#include "driver/flash.h"

#define PAGES_PER_BLOCK            64
// #define SPINAND_DBG
#ifdef  SPINAND_DBG
#define SND_DBG_PHY    1
#define snd_dbg(_fg, _fmt,args...) do{ if(_fg) printf(_fmt,##args); }while(0)
#else
#define snd_dbg(_fg, _fmt,args...)
#endif

#define snd_err(_fmt,args...) do{\
	printf("ERROR: %s - %d ", __func__, __LINE__);\
	printf(_fmt, ##args);\
}while(0)

static struct spi_nand_info nand_info[] = {
	/**
	 *  0x112c 0x122c 0x132c 0xc8f1 0xf1c8 0xc8d1
	 *  0xd1c8 0xaaef 0x21C8 0xc298 0x12c2 0xe1a1
	 */
	[0] = {
		.nand_size          = 1024 * 64 * 2112,
		.usable_size        = 1024 * 64 * 2048,
		.block_size         = 2112*64,
		.block_main_size    = 2048*64,
		.block_num_per_chip = 1024,
		.page_size          = 2112,
		.page_main_size     = 2048,
		.page_spare_size    = 64,
		.page_num_per_block = 64,
		.block_shift        = 17,
		.block_mask         = 0x1ffff,
		.page_shift         = 11,
		.page_mask          = 0x7ff,
		.ecclayout          = NULL,
	},
	[1] = { // 0xc8f2
		.nand_size          = (2048 * 64 * 2112),
		.usable_size        = (2048 * 64 * 2048),
		.block_size         = (2112*64),
		.block_main_size    = (2048*64),
		.block_num_per_chip = 2048,
		.page_size          = 2112,
		.page_main_size     = 2048,
		.page_spare_size    = 64,
		.page_num_per_block = 64,
		.block_shift        = 17,
		.block_mask         = 0x1ffff,
		.page_shift         = 11,
		.page_mask          = 0x7ff,
		.ecclayout          = NULL,
	},
};

static struct nand_id_index id_table[] = {
	/* GD spi nand flash */
	{.id = 0xF1C8, .info = nand_info,   .name = "GD5F1GQ4UAYIG"   },
	{.id = 0xD1C8, .info = nand_info,   .name = "GD5F1GQ4U"       },
	{.id = 0xC1C8, .info = nand_info,   .name = "GD5F1GQ4R"       },
	{.id = 0xD2C8, .info = nand_info+1, .name = "GD5F2GQ4U"       },
	{.id = 0xC2C8, .info = nand_info+1, .name = "GD5F2GQ4R"       },
	{.id = 0xF2C8, .info = nand_info+1, .name = "GD5F2GQ4RAYIG"   },
	/* TOSHIBA spi nand flash */
	{.id = 0xc298, .info = nand_info,   .name = "TC58CVG053HRA1G" },
	/* Micron spi nand flash */
	{.id = 0x122C, .info = nand_info,   .name = "MT29F1G01ZAC"    },
	{.id = 0x112C, .info = nand_info,   .name = "MT29F1G01ZAC"    },
	{.id = 0x132C, .info = nand_info,   .name = "MT29F1G01ZAC"    },
	/* 芯天下 spi nand flash */
	{.id = 0xe1a1, .info = nand_info,   .name = "PN26G01AWS1UG"   },
	{.id = 0xe10b, .info = nand_info,   .name = "XT26G01AWS1UG"   },
	{.id = 0xe20b, .info = nand_info+1, .name = "XT26G02AWSEGA"   },
	/* Zetta Confidentia spi nand flash */
	{.id = 0x71ba, .info = nand_info,   .name = "ZD35X1GA"        },
	{.id = 0x21ba, .info = nand_info,   .name = "ZD35X1GA"        },
	/* ESMT spi nand flash */
	{.id = 0x21C8, .info = nand_info,   .name = "F50L1G41A "      },
	{.id = 0x01C8, .info = nand_info,   .name = "F50L1G41LB"      },
	/* winbond spi nand flash */
	{.id = 0xAAEF, .info = nand_info,   .name = "W25N01GV"        },
	/* Mxic spi nand flash */
	{.id = 0x12c2, .info = nand_info,   .name = "MX35LF1GE4AB"    },
	/* foresee spi nand flash */
	{.id = 0xa1cd, .info = nand_info,   .name = "FS35ND01G-D1F1QWHI100"},
	{.id = 0xb1cd, .info = nand_info,   .name = "FS35ND01G-S1F1QWFI000"},
	/* EtronTech spi nand flash */
	{.id = 0x1cd5, .info = nand_info,   .name = "EM73C044VCD"     },
	{.id = 0x1fd5, .info = nand_info+1, .name = "EM73D044VCG"     },
	/* dosilicon spi nand flash */
	{.id = 0x71e5, .info = nand_info,   .name = "DS35Q1GA"        },
	{.id = 0x72e5, .info = nand_info+1, .name = "DS35Q2GA"        },
	/* HeYangTek spi nand flash */
	{.id = 0x21c9, .info = nand_info,   .name = "HYF1GQ4UDACAE"   },
	{.id = 0x5ac9, .info = nand_info,   .name = "HYF2GQ4UHCCAE"   },
	{.id = 0x52c9, .info = nand_info,   .name = "HYF2GQ4UAACAE"   },
	/* Fudan Microelectronics */
	{.id = 0xa1a1, .info = nand_info,   .name = "FM25S01"         },
	{.id = 0xf2a1, .info = nand_info+1, .name = "FM25S02"         },
	{.id = ~0,     .info = NULL,        .name = "NULL"            }
};

static struct spi_nand_priv *priv = NULL;
// bad block table buff
static unsigned char bbt_buff[512];

#define snand_reset() do{\
	nand_cmd_send(&(nand_cmd_t){\
		.cmd_len = 1,\
		.cmd     = { CMD_RESET },\
		.xfer_len = 0,\
	});\
}while(0)

#define snand_read_page_to_cache(_page_id) do{\
	nand_cmd_send(&(nand_cmd_t){\
		.cmd_len  = 4,\
		.cmd      = {\
			CMD_READ,\
			0xFF & (_page_id >> 16),\
			0xFF & (_page_id >> 8 ),\
			0xFF & (_page_id >> 0 ),\
		},\
		.xfer_len = 0,\
	});\
}while(0)

#define snand_read_from_cache(_id, _len, _rbuf) do{\
	nand_cmd_send(&(nand_cmd_t){\
		.cmd_len  = 4,\
		.cmd      = {\
			CMD_READ_RDM,\
			0xFF & (_id >> 8),\
			0xFF & (_id >> 0),\
			~0, 0,\
		},\
		.xfer_len = _len,\
		.rx       = _rbuf,\
	});\
}while(0)

#define snand_write_enable() do{\
	nand_cmd_send(&(nand_cmd_t){\
		.cmd_len  = 1,\
		.cmd      = { CMD_WR_ENABLE },\
		.xfer_len = 0,\
	});\
}while(0)

#define snand_write_disable() do{\
	nand_cmd_send(&(nand_cmd_t){\
		.cmd_len  = 1,\
		.cmd      = { CMD_WR_DISABLE },\
		.xfer_len = 0,\
	});\
}while(0)

#define snand_erase_block_erase(_blkid) do{\
	uint32_t _row = _blkid << 6;\
	nand_cmd_send(&(nand_cmd_t){\
		.cmd_len  = 4,\
		.cmd      = {\
			CMD_ERASE_BLK,\
			0xFF & (_row >> 16),\
			0xFF & (_row >> 8 ),\
			0xFF & (_row >> 0 ),\
		},\
		.xfer_len = 0,\
	});\
}while(0)

#define snand_program_data_to_cache(_id, _len, _wbuf) do{\
	nand_cmd_send(&(nand_cmd_t){\
		.cmd_len  = 3,\
		.cmd      = {\
			CMD_PROG_PAGE_CLRCACHE,\
			0XFF & (_id >> 8),\
			0XFF & (_id >> 0),\
		},\
		.xfer_len = len,\
		.tx       = wbuf,\
	});\
}while(0)

#define snand_program_execute(_id) do{\
	nand_cmd_send(&(nand_cmd_t){\
		.cmd_len  = 4,\
		.cmd      = {\
			CMD_PROG_PAGE_EXC,\
			0XFF & (_id >> 16),\
			0XFF & (_id >> 8 ),\
			0XFF & (_id >> 0 ),\
		},\
		.xfer_len = 0,\
	});\
}while(0)

#define snand_get_status(_REG_STAT, _STATUS) do{\
	nand_cmd_send(&(nand_cmd_t){\
		.cmd_len  = 2,\
		.cmd      = { CMD_READ_REG, _REG_STAT },\
		.xfer_len = 1,\
		.rx       = _STATUS,\
	});\
}while(0)

#define snand_set_status(_reg, _val) do{\
	nand_cmd_send(&(nand_cmd_t){\
		.cmd_len  = 3,\
		.cmd      = { CMD_WRITE_REG, _reg, _val },\
		.xfer_len = 0,\
	});\
}while(0)

static int nand_cmd_send(nand_cmd_t *nand)
{
	uint32_t flag = SPI_XFER_BEGIN | (nand->xfer_len ? 0 : SPI_XFER_END);

#ifdef   CONFIG_SPINAND_SPEED
	uint32_t temp = get_counter_us(0);
#endif

	simple_xfer(nand->cmd, NULL, nand->cmd_len, flag);
	if(nand->xfer_len)
		simple_xfer(nand->tx, nand->rx, nand->xfer_len, SPI_XFER_END);

#ifdef   CONFIG_SPINAND_SPEED
	dma_wait += get_counter_us(temp);
#endif

	return nand->cmd_len + nand->xfer_len;
}

static int snand_wait_ready(int timeout_us)
{
	u64 time_start = get_time_us(), tmp;
	u8 status = 0xff;

	while(1){

		snand_get_status(REG_STATUS, &status);

		if((status & STATUS_OIP_MASK) != STATUS_BUSY)
			break;

		if(timeout_us < 0)
			continue;

		tmp = get_time_us() - time_start;
		if(tmp >= timeout_us)
			break;
	}

	return -(status & STATUS_OIP_MASK);
}

static void snand_read_id(void *id)
{
	nand_cmd_t c;

	c.cmd_len = 2;
	c.cmd[0] = CMD_READ_ID;
	c.cmd[1] = 0;
	c.xfer_len = 2;
	c.rx = id;
	c.tx = NULL;

	snand_wait_ready(SFLASH_READY_TIMEOUT);

	nand_cmd_send(&c);
}

static int snand_unlock(void)
{
	return nand_cmd_send(&(nand_cmd_t){
		.cmd_len  = 3,
		.cmd      = { CMD_WRITE_REG, 0xa0, 0 },
		.xfer_len = 0,
	});
}

static struct spi_nand_info *snand_get_info(uint16_t id)
{
	struct nand_id_index *tb = id_table;
	while(tb->info != NULL){
		if(id == tb->id){
			tb->info->nand_id = id;
			tb->info->name    = tb->name;
			return tb->info;
		}
		++tb;
	}
	return NULL;
}

static inline int snand_read_status(u8 *status)
{
	snand_get_status(REG_STATUS, status);
	return 0;
}

static int32_t  snand_page_read(uint32_t page_id,                              \
	   uint16_t offset, uint16_t len, uint8_t* rbuf)
{
	uint8_t  status = 0;

	//针对Dosilicon的DS35Q2GA做特殊处理,DS35Q2GA只有一个die,每个die有两个plane.
	//当block number为奇数,选择另外一个plane.
	if((priv->id == 0x72e5) && ((page_id / PAGES_PER_BLOCK) % 2)){
		offset |= (0x1 << 12);
	}

	snand_wait_ready(SFLASH_READY_TIMEOUT);

	snand_read_page_to_cache(page_id);

	while (1){
		snand_read_status(&status);
		if((status & STATUS_OIP_MASK) == STATUS_READY){
			if((priv->id & 0xff) != 0xcd){
				if((status & STATUS_COMMON_ECC_MASK) == STATUS_COMMON_ECC_ERROR)
					return -1;
			}else{ //处理 foresee spi nand ecc 错误标志位特异性
				if((status & STATUS_FORESEE_ECC_MASK) == STATUS_FORESEE_ECC_ERROR)
					return -1;
			}
			break;
		}
	}
	snand_read_from_cache(offset, len, rbuf);

	return len;
}

static int32_t  snand_page_program(uint32_t page_id,                           \
	   uint16_t offset, uint16_t len, uint8_t* wbuf)
{
	uint8_t status;

	//针对Dosilicon的DS35Q2GA做特殊处理,DS35Q2GA只有一个die,每个die有两个plane.
	//当block number为奇数,选择另外一个plane.
	if((priv->id == 0x72e5) && ((page_id / PAGES_PER_BLOCK) % 2)){
		offset |= (0x1 << 12);
	}

	snand_wait_ready(SFLASH_READY_TIMEOUT);

	snand_write_enable();
	snand_program_data_to_cache(offset, len, wbuf);
	snand_program_execute(page_id);

	while (1){
		if(snand_read_status(&status) < 0)
			return -1;
		if(STATUS_READY == (status & STATUS_OIP_MASK)){
			if(STATUS_P_FAIL == (status & STATUS_P_FAIL_MASK))
				goto out;
			break;
		}
	}

	return 0;
out:
	return -1;
}

static void snand_hwecc(bool enable)
{
	uint8_t status;

	snand_get_status(REG_OTP, &status);
	status &= ~REG_ECC_MASK;
	status |= (!!enable) << 4;
	snand_set_status(REG_OTP, status);
}

static inline void bbt_mask_bad(struct spi_nand_info *info, u32 blk_id)
{
	u8 *bbt;

	if(blk_id > info->bbt_size * 8)
		return ;

	bbt = info->bbt + (blk_id >> 3);
	*bbt |= 0x01 << (blk_id & 0x07);
}

static inline bool bbt_block_isbad(struct spi_nand_info *info, u32 blk_id)
{
	u8 *bbt;

	if(blk_id > info->bbt_size * 8)
		return 1;

	bbt = info->bbt + (blk_id >> 3);

	return (*bbt >> (blk_id & 0x07)) & 0x01;
}

static int snand_block_isbad(uint32_t ofs)
{
	struct   spi_nand_info *info = priv->info;
	uint16_t block_id = ofs >> info->block_shift;
	uint8_t  is_bad   = bbt_block_isbad(info, block_id);

	return is_bad;
}

static int snand_scan_bad_blocks(struct spi_nand_info *info)
{
	int i, ret, block_count;
	u8 is_bad;

	if(!info)
		return -1;

	block_count = info->usable_size >> info->block_shift;

	if(info->bbt)
		return 0;

	info->bbt_size = block_count >> 3;
	if (sizeof(bbt_buff) < info->bbt_size) {
		printf ("%s, bbt buff size is not enough, buffsize : %u, need_size : %u\n", \
				__func__, sizeof(bbt_buff), info->bbt_size);
		return -1;
	}
	info->bbt = bbt_buff;
	memset(info->bbt, 0, block_count >> 3);

	snand_hwecc(0);

	for(i = 0; i < block_count; ++i){
		int page_id = i << (info->block_shift - info->page_shift);
		ret = snand_page_read(page_id, info->page_main_size, 1, &is_bad);
		if(ret < 0 || is_bad != 0xff)
			bbt_mask_bad(info, i);

	}

	snand_hwecc(1);

	return 0;
}

static int snand_read_ops(ssize_t from, struct mtd_oob_ops *ops)
{
	assert_param(ops, -1);
	struct spi_nand_info *info = priv->info;
	int32_t page_id   = from >> info->page_shift;
	int32_t page_num  = (ops->len + info->page_main_size - 1) >> info->page_shift;
	int32_t count     = 0, main_left = ops->len;
	uint8_t *pbuf     = ops->datbuf;
	int32_t page_size = info->page_main_size;

	while (count < page_num){
		int size = min(main_left, page_size);

		if(snand_page_read(page_id + count, 0, size, pbuf) < 0){
			printf("snand_read_ops: fail, page=%d!\n", page_id);
			return -1;
		}
		main_left -= size;
		pbuf      += size;
		count++;
	}

	ops->retlen = pbuf - ops->datbuf;

	return ops->retlen;
}

static int snand_read_skip_bad(ssize_t offset, void *buf, uint32_t len)
{
	struct   spi_nand_info *info = priv->info;
	uint32_t blk_sz    = info->block_main_size;
	uint32_t page_sz   = info->page_main_size;
	ssize_t  read_left = len;

	if(len == 0)
		return 0;

	assert_param(buf, -1);
	assert_param(offset + len <= info->usable_size, -1);
	assert_param(!(offset & (page_sz - 1)), -1);        // 必须按页对齐,否则返回-1

	uint8_t *pbuf = buf;
	struct   mtd_oob_ops ops;

	while(read_left > 0){
		ssize_t blk_ofs = offset & info->block_mask;
		/* skip bad block */
		if(snand_block_isbad(offset & ~info->block_mask)){
			offset += blk_sz - blk_ofs;
			continue;
		}

		ops.datbuf = pbuf;
		ops.len    = min(read_left, blk_sz-blk_ofs);

		if(snand_read_ops(offset, &ops) < 0)
			return -1;

		pbuf      += ops.retlen;
		offset    += ops.retlen;
		read_left -= ops.retlen;
	}

	return pbuf-(uint8_t*)buf;
}

static int snand_read(uint32_t offset, uint8_t *dest, uint32_t len)
{
	assert_param(priv, -1);

	struct spi_nand_info *info = priv->info;
	uint32_t block_sz = info->block_main_size;
	uint32_t page_sz  = info->page_main_size;
	uint32_t page_off = offset & (page_sz - 1);
	uint32_t rsize    = 0;;
	int32_t  rtn;

	if(page_off){  // 如果地址没有按页对齐
		while(snand_block_isbad(offset & ~info->block_mask))
			offset += block_sz;

		uint8_t  one_page[2048];
		uint32_t tmp_len = min(page_sz-page_off, len);

		rtn = snand_read_skip_bad(offset - page_off, one_page, page_sz);
		assert_param(rtn > 0, rtn);

		memcpy(dest, one_page + page_off, tmp_len);

		dest   += tmp_len;
		offset += tmp_len;
		len    -= tmp_len;
		rsize  += tmp_len;
	}

	if(len > 0){
		rtn = snand_read_skip_bad(offset, dest, len);
		if(rtn < 0) return rtn;
		rsize += rtn;
	}

	return rsize;
}

static int snand_write_ops(ssize_t offset, struct mtd_oob_ops *ops)
{
	assert_param(ops, -1);
	struct spi_nand_info *info = priv->info;
	int32_t page_id  = offset >> info->page_shift;
	int32_t page_num = (ops->len + info->page_main_size - 1) >> info->page_shift;
	int32_t count    = 0, main_left = ops->len;
	uint8_t *pbuf    = ops->datbuf;
	int32_t page_sz  = info->page_main_size;

	while (count < page_num){
		int size = min(main_left, page_sz);

		if(snand_page_program(page_id + count, 0, size, pbuf) < 0){
			printf("snand_write_ops: fail, page=%d!\n", page_id);
			return -1;
		}

		main_left -= size;
		pbuf      += size;
		count++;
	}

	ops->retlen = pbuf - ops->datbuf;

	return ops->retlen;
}

static int snand_write_skip_bad(ssize_t offset, void *buf, uint32_t len)
{
	struct   mtd_oob_ops ops;
	struct   spi_nand_info *info = priv->info;
	uint32_t block_sz   = info->block_main_size;
	uint32_t page_sz    = info->page_main_size;
	uint32_t write_left = len;
	uint8_t *pbuf       = buf;

	if(len == 0)
		return 0;

	assert_param(buf, -1);
	assert_param(offset + len <= info->usable_size, -1);
	assert_param(!(offset & (page_sz - 1)), -1);        // 必须按页对齐,否则返回-1

	while(write_left > 0){
		ssize_t blk_ofs = offset & info->block_mask;
		/* skip bad block */
		if(snand_block_isbad(offset & ~info->block_mask)){
			printf ("%s, find bad block, block id : %d\n", __func__, offset >> info->block_shift);
			offset += block_sz - blk_ofs;
			continue;
		}

		ops.datbuf = pbuf;
		ops.len    = min(write_left, block_sz - blk_ofs);

		if(snand_write_ops(offset, &ops) < 0)
			return -1;

		pbuf       += ops.retlen;
		offset     += ops.retlen;
		write_left -= ops.retlen;
	}

	return pbuf - (uint8_t*)buf;
}

static int snand_write(uint32_t offset, uint8_t *dest, uint32_t len)
{
	struct spi_nand_info *info = priv->info;
	uint32_t block_sz = info->block_main_size;
	uint32_t page_sz  = info->page_main_size;
	uint32_t page_off = offset & info->page_mask;
	int32_t  ret, rsize = 0;
	uint8_t page_buff[2048];

	snand_unlock();

	if(page_off){
		while(snand_block_isbad(offset & ~info->block_mask)) {
			printf ("%s, find bad block, block id : %d\n", __func__, offset >> info->block_shift);
			offset += block_sz;
		}

		uint32_t tmp_len    = min(page_sz-page_off, len);
		uint8_t *frist_page = page_buff;
		if (page_sz > sizeof(page_buff)) {
			printf ("%s, current page size is bit than our page buff size, pagesize : %u, page buff size : %u\n", \
					__func__, page_sz, sizeof(page_buff));
			return -1;
		}

		memset(frist_page, 0xFF, page_sz);
		memcpy(frist_page + page_off, dest, tmp_len);

		ret = snand_write_skip_bad(offset - page_off, frist_page, page_sz);
		assert_param(ret > 0, ret);

		offset += tmp_len;
		dest   += tmp_len;
		len    -= tmp_len;
		rsize  += tmp_len;

	}

	if (len){
		ret = snand_write_skip_bad(offset, dest, len);
		assert_param(ret > 0, ret);
		rsize += ret;
	}

	return rsize;
}

static int snand_erase_block(ssize_t block_id)
{
	uint8_t status= 0;

	snand_wait_ready(SFLASH_READY_TIMEOUT);

	snand_write_enable();
	snand_erase_block_erase(block_id);

	while (1){
		snand_read_status(&status);

		if ((status & STATUS_OIP_MASK) == STATUS_READY){
			if ((status & STATUS_E_FAIL_MASK) == STATUS_E_FAIL){
				printf("erase error, block=%d\n", block_id);
				return -1;
			}
			break;
		}
	}
	return 0;
}

static int snand_erase(uint32_t offset, uint32_t len)
{
	struct   spi_nand_info *info = priv->info;
	uint32_t block_sz = info->block_main_size;
	ssize_t  erase_cnt;
	int ret = 0;

	if(offset >= info->usable_size || offset & info->block_mask)
		return -EINVAL;

	if(len + offset >= info->usable_size)
		len = info->usable_size - offset;

	erase_cnt = (len + block_sz - 1) / block_sz;

	snand_unlock();

	while(erase_cnt > 0){

		if(offset >= info->usable_size)
			break;

		/* skip bad block */
		if(snand_block_isbad(offset & ~info->block_mask)){
			printf ("%s, find bad block, block id : %d\n",
				 __func__, offset >> info->block_shift);
			offset += block_sz;
			continue;
		}

		ret = snand_erase_block(offset >> info->block_shift);
		if(ret < 0)
			return ret;

		offset += block_sz;
		--erase_cnt;
	}

	return 0;
}

static int snand_chiperase(void)
{
	struct spi_nand_info *info = priv->info;
	return snand_erase(0, info->usable_size);
}

static int snand_badinfo(void)
{
	struct spi_nand_info *info = priv->info;
	u32 block_sz   = info->block_main_size;
	u32 blk_cnt = 0;

	while(blk_cnt*block_sz < info->usable_size){

		if(snand_block_isbad(blk_cnt*block_sz))
			printf("block %d id bad.\n", blk_cnt);
		blk_cnt++;
	}
	return 0;
}

static int snand_calc_phy_offset(u32 phy_start, u32 logic_offs, u32 *phy_offset)
{
	struct spi_nand_info *info;
	u32 block_id_start, block_id_end;
	int block_cnt, i, badblock = 0;

	info = priv->info;

	if(phy_start & info->block_mask){
		snd_err("phy_start not aligned by block\n");
		return -1;
	}

	if(!phy_offset){
		snd_err("phy_offset is null\n");
		return -1;
	}

	block_id_start = phy_start >> info->block_shift;
	block_id_end   = (phy_start + logic_offs) >> info->block_shift;

	block_cnt = block_id_end - block_id_start;

	for(i = 0; block_cnt; ++i){
		u32 offset = (i + block_id_start) << info->block_shift;
		if(snand_block_isbad(offset)){
			badblock++;
			continue;
		}

		block_cnt--;
	}

	snd_dbg(SND_DBG_PHY, "block start %d, end %d, bad block %d, "
		"phy_offs %d, log_offs %d\n",block_id_start, block_id_end,
				badblock, i, logic_offs>>info->block_shift);

	*phy_offset = logic_offs + ((i + block_id_start - block_id_end) << info->block_shift);

	if(*phy_offset & info->page_mask){
		snd_dbg(SND_DBG_PHY, "WARNING: phy_offs not aligned by page.\n");
		return 1;
	}

	return 0;
}

static int snand_getsize(enum spi_flash_info flash_info)
{
	struct spi_nand_info *info = priv->info;

	switch(flash_info){
		case SPI_FLASH_SIZE_CHIP:
			return info->usable_size;

		case SPI_FLASH_SIZE_BLOCK:
		case SPI_FLASH_SIZE_SECTOR:
			return info->block_main_size;

		case SPI_FLASH_NUM_BLOCK:
		case SPI_FLASH_NUM_SECTOR:
			return info->block_num_per_chip;

		case SPI_FLASH_SIZE_PAGE:
			return info->page_main_size;

		case SPI_FLASH_NUM_PAGE:
			return info->page_num_per_block * info->block_num_per_chip;

		default: break;
	}

	return -1;
}

struct flash_dev spi_nand_flash_dev;

static struct flash_dev *snand_init(int sample,int cs, int speed, int mode)
{
	static struct spi_nand_priv local_priv;
	priv  = &local_priv;

	simple_spi_init(sample, cs, speed, mode);

	snand_read_id(&(priv->id));

	priv->info = snand_get_info(priv->id);
	if(!priv->info){
		snd_err("unsupport spi nand flash ID: 0x%x\n", priv->id);
		return NULL;
	}

	if(snand_scan_bad_blocks(priv->info) < 0){
		snd_err("create bbt error!\n");
		return NULL;
	}

	printf("NAND:\t%s size %d MB, page size %d, block num %d\n", \
			priv->info->name, priv->info->usable_size>>20, \
			priv->info->page_main_size, priv->info->block_num_per_chip);

	return &spi_nand_flash_dev;
}

struct flash_dev spi_nand_flash_dev = {
	.init                 = snand_init,
	.readdata             = snand_read,
	.erasedata            = snand_erase,
	.pageprogram          = snand_write,
	.write_protect_unlock = snand_unlock,
	.block_isbad          = snand_block_isbad,
	.chiperase            = snand_chiperase,
	.badinfo              = snand_badinfo,
	.calc_phy_offset      = snand_calc_phy_offset,
	.getsize              = snand_getsize,
};
