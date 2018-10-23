/*****************************************
  Copyright (c) 2003-2007
  Nationalchip Science & Technology Co., Ltd. All Rights Reserved
  Proprietary and Confidential
 *****************************************/

#include <stdio.h>
#include <string.h>
#include <errno.h>

#include <util.h>
#include <stdarg.h>
#include <driver/delay.h>
#include "spinor.h"
#include "../flash.h"

#ifdef CONFIG_MTD_DEBUG
#define SFLASH_DBG(...)                printf( __VA_ARGS__)
#else
#define SFLASH_DBG(...)
#endif

#define CMD_SIZE        6
typedef struct sflash_otp_info{
	unsigned int	start_addr;
	unsigned int	skip_addr;
	unsigned int	region_size;
	unsigned int	region_num;
	unsigned int	flags;
}sflash_otp_info;

struct spi_flash
{
	int  index;
	unsigned int  size;
	sflash_info   *info;
	sflash_otp_info otp;
	unsigned char command[CMD_SIZE];
};
static struct spi_flash g_flash_info = { -1,0,NULL};

static struct sflash_master g_sflash_master={
	.bus_num           =0,
	.spi={
		.master        =NULL,
		.chip_select   =0,
	},
};

static sflash_info sflash_data[] = {
	//en25qxx spi flash, eon silicon solution
	{"en25f16",    0x001c3115,   64*1024,   32,   0 },            //en25f16-100HIP 16 MBit devices.
	{"en25q16",    0x001c3015,   64*1024,   32,   0 },            // en25q16 16 MBit devices.
	{"en25qh16",   0x001c7015,   64*1024,   32,   DUAL_READ },    // en25qh16-104HIP 16 MBit devices.
	{"en25f32",    0x001c3116,   64*1024,   64,   0 },            // en25f32 32 MBit devices.
	{"en25q32",    0x001c3016,   64*1024,   64,   DUAL_READ },    // en25q32b-104HIP 32 MBit devices.
	{"en25q64",    0x001c3017,   64*1024,   128,  DUAL_READ },    // en25q64-104HIP 64 MBit devices.
	{"en25q128",   0x001c3018,   64*1024,   256,  0 },            // en25q128_d 128 MBit devices.
	{"en25qh128",  0x001c7018,   64*1024,   256,  DUAL_READ  },   // en25qh128_d 128 MBit devices.

	//f25lxx spi flash, elite semiconductor
	{"f25l016",    0x008c2115,   64*1024,   32,   0 },            // f25l16pa  16 MBit devices.
	{"f25l032",    0x008c2116,   64*1024,   64,   DUAL_READ  },   // f25l032qa 32 MBit devices.

	//gd25xx spi flash, elite semiconductor
	{"gd25q16",    0x00c84015,   64*1024,   32,   DUAL_READ  },   // gd25q16 16 MBit devices.
	{"gd25q32",    0x00c84016,   64*1024,   64,   DUAL_READ  },   // gd25q32 32 MBit devices.
	{"gd25q64",    0x00c84017,   64*1024,   128,  DUAL_READ  },   // gd25q64 64 MBit devices.
	{"gd25q128",   0x00c84018,   64*1024,   256,  0 },            // gd25q128 128 MBit devices.

	//m25pxx spi flash, micron(numonyx)
	{"m25p016",    0x00202015,   64*1024,   32,   0 },            // flash m25p16 16MBit devices.
	{"n25q032",    0x0020ba16,   64*1024,   64,   DUAL_READ  },   // flash n25q032pa 32MBit devices.
	{"n25q064",    0x0020ba17,   64*1024,   128,  DUAL_READ  },   // flash n25q064 64MBit devices.
	{"m25p128",    0x00202018,   64*1024,   256,  0 },            // flash m25p128 128MBit devices.
	{"n25q128",    0x0020ba18,   64*1024,   256,  DUAL_READ },    // flash n25q128 128MBit devices.

	//mx25lxx spi flash,MXIC
	{"mx25l16",    0x00c22015,   64*1024,   32,   0 },            // mx25l1606E 16 MBit devices.
	{"mx25l32",    0x00c22016,   64*1024,   64,   DUAL_READ  },   // mx25l3206E 32 MBit devices.
	{"mx25l64",    0x00c22017,   64*1024,   128,  DUAL_READ  },   // mx25l6406E 64 MBit devices.
	{"mx25l128",   0x00c22018,   64*1024,   256,  DUAL_READ  },   // mx25l12835E 128 MBit devices.
	{"mx25l256",   0x00c22019,   64*1024,   512,  DUAL_READ  },   // mx25l25635F 256 MBit devices.

	//w25qxx spi flash, winbond
	{"w25q16",     0x00ef4015,   64*1024,   32,   DUAL_READ  },   // w25q16bv /W25Q16 16 MBit devices.
	{"w25q32",     0x00ef4016,   64*1024,   64,   DUAL_READ  },   // w25q32bv /W25Q32 32 MBit devices.
	{"w25q32dw",   0x00ef6016,   64*1024,   64,   DUAL_READ  },   // w25q32dw 32 MBit devices.
	{"w25q64",     0x00ef4017,   64*1024,   128,  DUAL_READ  },   // w25q64bv /W25Q64 64 MBit devices.
	{"w25q128",    0x00ef4018,   64*1024,   256,  DUAL_READ  },   // w25q128bv /W25Q128 128 MBit devices.
	{"w25q256",    0x00ef4019,   64*1024,   512,  DUAL_READ  },   // w25q256bv /W25Q256 256 MBit devices.

	//s25flxx spi flash, spansion
	{"s25fl032",   0x00010215,   64*1024,   64,   0 },            // s25fl032p 32 MBit devices.
	{"s25fl064",   0x00010216,   64*1024,   128,  0 },            // s25fl064p 64 MBit devices.
	{"s25fl128",   0x00012018,   64*1024,   256,  0 },            // s25fl128p 128 MBit devices.
	{"s25fl256",   0x00010219,   64*1024,   512,  0 },            // s25fl256p 128 MBit devices.

	//pm25lqxx spi flash, pmc
	{"pm25lq032",  0x007f9d46,   64*1024,   64,   DUAL_READ  },   //pm25lq032  32 MBit devices.

	/* paragon */
	{"pn25f32",    0x00e04016,   64*1024,   64,   DUAL_READ  },   //pm25f32  32 MBit devices.

	/* issi */
	{"ic25lp064",  0x009d6017,   64*1024,   128,  DUAL_READ  },   //ic25lp064  64 MBit devices.

	/* 芯天下 */
	{"xt25f04b",   0x000b4013,   4*1024,    128,  0 },            //xt25f04b  4 MBit devices.
	{"xt25f08b",   0x000b4014,   4*1024,    256,  0 },            //xt25f08b  8 MBit devices.
	{"xt25f16b",   0x000b4015,   4*1024,    512,  0 },            //xt25f16b  16 MBit devices.
	{"xt25f32b",   0x000b4016,   4*1024,    1024, 0 },            //xt25f32b  32 MBit devices.

	/* Boya Microelectronics */
	{"by25q32bs",  0x00684016,   64*1024,   64,   0 },            // by25q32bs 32 Mbit devices.
	{"by25q64as",  0x00684017,   64*1024,   128,  0 },            // by25q64as 64 Mbit devices.

	{NULL,         0x00,         0x00,      0,    0 },            // end
};



/*
 * Read the status register, returning its value in the location
 * Return the status register value.
 * Returns negative if error occurred.
 */
static char read_sr1(struct spi_device *spi)
{
	ssize_t retval;
	unsigned char code = GX_CMD_RDSR1;
	unsigned char val;

	retval = spi_write_then_read(spi, &code, 1, &val, 1);

	if (retval < 0) {
		printf("error %d reading SR\n",(int) retval);
		return retval;
	}

	return val;
}

/*
 * Read the status register, returning its value in the location
 * Return the status register value.
 * Returns negative if error occurred.
 */
static char read_sr2(struct spi_device *spi )
{
	ssize_t retval;
	unsigned char code = GX_CMD_RDSR2;
	unsigned char val;

	retval = spi_write_then_read(spi, &code, 1, &val, 1);

	if (retval < 0) {
		printf("error %d reading SR\n",(int) retval);
		return retval;
	}

	return val;
}


/*
 * Set write enable latch with Write Enable command.
 * Returns negative if error occurred.
 */
static inline int write_enable(struct spi_device *spi)
{
	unsigned char code = GX_CMD_WREN;
	return spi_write(spi, &code, 1);
}

/*
 * Service routine to read status register until ready, or timeout occurs.
 * Returns non-zero if error.
 */
static int wait_till_ready(struct spi_device *spi)
{
	int sr;
	do{
		sr = read_sr1(spi);
	}while (sr & GX_STAT_WIP);
	return 1;
}

// Write 8bit or 16bit status register
static int write_sr(struct spi_device *spi, u8 *buf, int len, u8 reg_order)
{
	u8 tx_buf[3] = {0 ,0 ,0};

	if(len > 2)
		return -1;

	switch(reg_order)
	{
		case 1:
			tx_buf[0] = GX_CMD_WRSR1;
			break;
		case 2:
			tx_buf[0] = GX_CMD_WRSR2;
			break;
		case 3:
			tx_buf[0] = GX_CMD_WRSR3;
			break;
		default:
			break;
	}

	tx_buf[1] = (u8)(*buf++);
	if(len == 2)
		tx_buf[2] = (u8)(*buf++);

	wait_till_ready(spi);
	write_enable(spi);
	spi_write(spi, tx_buf, len + 1);

	return 0;
}

static int sflash_readid(struct spi_device *spi, int * jedec)
{
	int              tmp, sr;
	unsigned char    code = GX_CMD_READID ;
	unsigned char    id[3];
	unsigned long long time_start;

	time_start = get_time_us();

	while(1){
		sr = read_sr1(spi);
		if(!(sr & GX_STAT_WIP))
			break;

		if((get_time_us() - time_start) >= SFLASH_READY_TIMEOUT){
			printf("waitting timeout in sflash_readid()\n");
			return -1;
		}
	}

	tmp = spi_write_then_read(spi, &code, 1, id, 3);
	if (tmp < 0) {
		printf( "spi bus_num=%d: error %d reading JEDEC ID\n",
				spi->master->bus_num, tmp);
		return -2;
	}
	*jedec = id[0];
	*jedec = *jedec << 8;
	*jedec |= id[1];
	*jedec = *jedec << 8;
	*jedec |= id[2];

	return 0;

}

/*
 * Enable/disable 4-byte addressing mode.
 */
static inline int set_4byte(struct spi_device *spi, struct spi_flash *flash, int enable)
{
	unsigned int jedec_id=flash->info->jedec_id;
	switch (jedec_id>>16) {
		case 0xC2 /* MXIC */:
		case 0xEF /* winbond */:
			flash->command[0] = enable ? GX_CMD_EN4B : GX_CMD_EX4B;
			if(enable)
			{
				return spi_write(spi, flash->command, 1);
			}
			else
			{
				spi_write(spi, flash->command, 1);
				flash->command[0] = GX_CMD_WREN;
				spi_write(spi, flash->command, 1);
				flash->command[0] = GX_CMD_WREAR;
				flash->command[1] = 0x00;
				spi_write(spi, flash->command, 2);
				return 0;
			}
		default:
			/* Spansion style */
			flash->command[0] = GX_CMD_BRWR;
			flash->command[1] = enable << 7;
			return spi_write(spi, flash->command, 2);
	}
}
//switch from 4-Byte to 3-Byte Address Mode
void sflash_exit_4byte(void)
{
	struct spi_device *spi;
	struct spi_flash *flash;

	spi = &g_sflash_master.spi;
	flash = &g_flash_info;

	if(flash->size > 0x1000000)
	{
		spi_setup(spi);
		set_4byte(spi,flash,0);
	}
}

static void sflash_addr2cmd(struct spi_flash *flash, unsigned int addr, unsigned char *cmd)
{
	/* opcode is in cmd[0] */
	cmd[1] = addr >> (flash->info->addr_width * 8 -  8);
	cmd[2] = addr >> (flash->info->addr_width * 8 - 16);
	cmd[3] = addr >> (flash->info->addr_width * 8 - 24);
	cmd[4] = addr >> (flash->info->addr_width * 8 - 32);
}

static inline int sflash_cmdsz(struct spi_flash *flash)
{
	return 1 + flash->info->addr_width;
}

static int sflash_detect(struct spi_device *spi,struct spi_flash *flash)
{
	int  i        = 0;
	int  jedec    = 0;
	flash->index  = -1;

	if(sflash_readid(spi, &jedec) != 0)
		return -1;

	for(i = 0; sflash_data[i].jedec_id; i++){
		if(jedec == sflash_data[i].jedec_id){
			flash->index = i;
			flash->size  = sflash_data[i].sector_size * sflash_data[i].n_sectors;
			flash->info  = &sflash_data[i];
			sflash_data[i].addr_width = (flash->size > 0x1000000) ?\
						    (set_4byte(spi,flash,1), 4) : 3;
			break;
		}
	}

	if (flash->index < 0){
		for(i = 0; sflash_data[i].jedec_id; i++){
			//if the spi flash not supported/exit, we assume it is SFLASH_MX_25L3205 to test
			if(0x00c22016 == sflash_data[i].jedec_id){
				flash->index = i;
				flash->size = sflash_data[i].sector_size * sflash_data[i].n_sectors;
				flash->info= &sflash_data[i];
				sflash_data[i].addr_width=3;
				break;
			}
		}
#ifndef CONFIG_BOOT_TOOL
		printf("\r\n Warning Spi Flash unsupported, please info nationalchip\r\n");
		printf("\r\n jedec_id = %x\r\n", jedec);
#endif
		return -2;
	}

	return 0;
}


static int sflash_chiperase(void)
{
	struct spi_device *spi;
	unsigned char command[1];
	spi = &g_sflash_master.spi;

	spi_setup(spi);
	wait_till_ready(spi);
	write_enable(spi);

	command[0] = GX_CMD_CE;
	spi_write(spi, command, 1);

	wait_till_ready(spi);
	command[0] = GX_CMD_WRDI;
	spi_write(spi, command, 1);

	return 0;
}

static void sflash_sectorerase(struct spi_device *spi, struct spi_flash *flash, unsigned int addr)
{
	spi_setup(spi);
	wait_till_ready(spi);
	write_enable(spi);

	flash->command[0]=GX_CMD_BE;
	sflash_addr2cmd(flash,addr,flash->command);
	spi_write(spi, flash->command, sflash_cmdsz(flash));
}

/*
 * Write an address range to the flash chip.  Data must be written in
 * GX_PAGESIZE chunks.  The address range may be any size provided
 * it is within the physical boundaries.
 */
static int sflash_pageprogram(unsigned int to,unsigned char *buf,unsigned int len)
{
	unsigned int page_offset, page_size;
	struct spi_transfer t[2];
	struct spi_message m;

	struct spi_device *spi;
	struct spi_flash *flash;

	spi = &g_sflash_master.spi;
	flash = &g_flash_info;

	spi_setup(spi);

	/* sanity checks */
	if (!len)
		return(0);

	if (to + len > flash->size)
		return -EINVAL;

	spi_message_init(&m);
	memset(t, 0, (sizeof t));

	t[0].tx_buf = flash->command;
	t[0].len = sflash_cmdsz(flash);
	spi_message_add_tail(&t[0], &m);

	t[1].tx_buf = buf;
	spi_message_add_tail(&t[1], &m);

	/* Wait until finished previous write command. */
	wait_till_ready(spi);

	write_enable(spi);

	/* Set up the opcode in the write buffer. */
	flash->command[0]=GX_CMD_PP;
	sflash_addr2cmd(flash, to, flash->command);

	/* what page do we start with? */
	page_offset = to % GX_PAGESIZE;

	/* do all the bytes fit onto one page? */
	if (page_offset + len <= GX_PAGESIZE) {
		t[1].len = len;

		spi_async(spi, &m);
	} else {
		unsigned int i;

		/* the size of data remaining on the first page */
		page_size = GX_PAGESIZE - page_offset;

		t[1].len = page_size;
		spi_async(spi, &m);

		/* write everything in PAGESIZE chunks */
		for (i = page_size; i < len; i += page_size) {
			page_size = len - i;
			if (page_size > GX_PAGESIZE)
				page_size = GX_PAGESIZE;

			/* write the next page to flash */
			sflash_addr2cmd(flash, to + i, flash->command);

			t[1].tx_buf = buf + i;
			t[1].len = page_size;

			wait_till_ready(spi);
			write_enable(spi);
			spi_async(spi, &m);
		}
	}
	return 0;
}

/*
 * Read an address range from the flash chip.  The address range
 * may be any size provided it is within the physical boundaries.
 */
static int sflash_fread(unsigned int from, unsigned char *buf,unsigned int len)
{
	struct spi_transfer t[2];
	struct spi_message m;

	struct spi_device *spi;
	struct spi_flash *flash;

	spi = &g_sflash_master.spi;
	flash = &g_flash_info;

	/* sanity checks */
	if (!len)
		return 0;

	if (from + len > flash->size)
		return -EINVAL;

	spi_setup(spi);

	spi_message_init(&m);
	memset(t, 0, (sizeof t));

	t[0].tx_buf = flash->command;
	t[0].len = sflash_cmdsz(flash) + FAST_READ_DUMMY_CLOCK / 8;
	spi_message_add_tail(&t[0], &m);

	t[1].rx_buf = buf;
	t[1].len = len;
	spi_message_add_tail(&t[1], &m);

	/* Wait till previous write/erase is done. */
	wait_till_ready(spi);

	/* NOTE:  OPCODE_FAST_READ (if available) is faster... */

	/* Set up the write data buffer. */
	flash->command[0] = GX_CMD_FAST_READ;
	sflash_addr2cmd(flash, from, flash->command);

	spi_async(spi, &m);

	return 0;
}

static int sflash_readdata( unsigned int addr,unsigned char *to, unsigned int len)
{
	struct spi_flash *flash;
	flash = &g_flash_info;
	sflash_fread(addr, to, len);
	return 0;
}


static char * sflash_gettype(void)
{
	return g_flash_info.info->name;
}

static int sflash_getsize(enum spi_flash_info flash_info)
{
	switch(flash_info){
		case SPI_FLASH_SIZE_CHIP:
			return g_flash_info.size;

		case SPI_FLASH_SIZE_BLOCK:
		case SPI_FLASH_SIZE_SECTOR:
			return g_flash_info.info->sector_size;

		case SPI_FLASH_SIZE_PAGE:
			return 256;

		case SPI_FLASH_NUM_BLOCK:
		case SPI_FLASH_NUM_SECTOR:
			return g_flash_info.info->n_sectors;

		default: break;
	}

	return -1;
}

int sflash_calcblock(unsigned int addr, unsigned int *pstart, unsigned int *pend)
{
	int i;
	unsigned int start = 0, end = 0;
	struct spi_flash *flash;

	flash = &g_flash_info;
	*pend = 0;
	*pstart = 0;

	if (flash->index >= 0) {
		for (i = 0; i < flash->info->n_sectors; ++i) {
			end += flash->info->sector_size;
			if (addr >= start && addr < end) {
				*pstart = start;
				*pend = end;
				return 0;
			}
			start += flash->info->sector_size;
		}
	}

	return -1;
}

static int sflash_erasedata(unsigned int addr, unsigned int len)
{
	unsigned int block_start, erase_count, block_end;
	struct spi_device *spi;
	struct spi_flash *flash;

	spi = &g_sflash_master.spi;
	flash = &g_flash_info;

	if(addr >= flash->size)
		return -EINVAL;

	block_end = addr + len;
	if(block_end > flash->size)
		block_end = flash->size;

	block_start = (addr / flash->info->sector_size) * flash->info->sector_size;
	erase_count = block_end - block_start;

	while(erase_count > 0) {
		if (erase_count < flash->info->sector_size)
			erase_count = flash->info->sector_size;

		sflash_sectorerase(spi,flash,block_start);
		block_start += flash->info->sector_size;
		erase_count -= flash->info->sector_size;
	}

	return 0;
}


// lock the flash start from address of 0 to protect_addr.
static int sflash_write_protect_lock(unsigned int protect_addr)
{
	unsigned char dev_status, tb = 0, bp3 = 0, bp2_bp0 = 0x0;
	struct spi_device *spi;

	spi = &g_sflash_master.spi;

	if(0x0 == protect_addr){
		bp3          = 0x0;
		bp2_bp0      = 0x0;
		tb           = 0x0;
	}
	else
	{
		printf("Not support write protect\n");
		return -1;
	}

	SFLASH_DBG("bp2_bp0=0x%x\n",bp2_bp0);

	dev_status  = read_sr1(spi);
	SFLASH_DBG("dev_status=0x%x\n", dev_status);

	dev_status &=~0x7c;
	dev_status |=((bp2_bp0<<2) | (tb << 5 ) | ( bp3 <<6) | (1<<7));
	SFLASH_DBG("the lock value that will be write is 0x%x\n",dev_status);

	write_sr(spi, &dev_status, 1, 1);
	return 0;
}

// unlock the flash start from address of 0 to flashsize-1.
static int sflash_write_protect_unlock(void)
{
	return sflash_write_protect_lock(0);
}

static void sflash_calcblockrange(unsigned int addr, unsigned int len, unsigned int *pstart, unsigned int *pend)
{
	unsigned int dummy;

	if (sflash_calcblock(addr, pstart, &dummy) == 0)
		if (sflash_calcblock(addr + len - 1, &dummy, pend) == 0)
			return ;
}

static void sflash_sync(void)
{
	struct spi_device *spi;

	spi = &g_sflash_master.spi;
	wait_till_ready(spi);
}

static int sflash_otp_probe(struct spi_flash *flash,unsigned int jedec_id);
struct flash_dev spi_nor_flash_dev;
static struct flash_dev * sflash_init(int bus_num,int cs, int speed, int mode)
{
	g_sflash_master.spi.chip_select  = cs;          //0 default spi nor flash; 2 extend spi nor flash
	g_sflash_master.spi.max_speed_hz = speed;
	g_sflash_master.spi.mode         = 0;

	spi_flash_register_master(&g_sflash_master);

	if(g_sflash_master.spi.master == NULL)
		return NULL;

	spi_setup(&g_sflash_master.spi);
	if (sflash_detect(&g_sflash_master.spi,&g_flash_info) != 0)
		return NULL;
	sflash_otp_probe(&g_flash_info, g_flash_info.info->jedec_id);

	g_sflash_master.spi.mode = mode;

	return &spi_nor_flash_dev;
}

/***************************************** FLASH OTP *********************************************/
static sflash_otp sflash_otp_data[] = {
	/* winbond */
	{"w25q32",     0xef4016, 0x001000, 0x001000, 256,  3, },
	{"w25q64",     0xef4017, 0x001000, 0x001000, 256,  3, },
	{"w25q128",    0xef4018, 0x001000, 0x001000, 256,  3, },
	{"w25q256",    0xef4019, 0x001000, 0x001000, 256,  3, },
	/* gd */
	{"gd25q32c",   0xc84016, 0x001000, 0x001000, 1024, 3, },//support gd25q32c,not support gd25q32b
	{"gd25q64c",   0xc84017, 0x001000, 0x001000, 1024, 3, },//support gd25q64c,not support gd25q64b
	{"gd25q128c",  0xc84018, 0x001000, 0x001000, 256,  3, },//support gd25q128c,not support gd25q128b
	/* mxic */
	//mxic flash OTP hardware does not support the erase operation
	{"MX25L3206",    0xc22016, 0x000000, 0x000000, 64,   1, },
	{"MX25L12835F",  0xc22018, 0x000000, 0x000000, 512,  1, },
	/* eon */
	{"en25q32",    0x1c3016, 0x3FF000, 0x000000, 512,  1, },
	/* pmc */
	//pmc flash OTP hardware does not support the erase operation
	{"pm25lq032c", 0x7f9d46, 0x000000, 0x000000, 64,   1, },

	/* paragon */
	{"pn25f32",    0xe04016, 0x000100, 0x000100, 256,  3, },

	/* issi */
	{"ic25lp064",  0x9d6017, 0x000000, 0x001000, 256,  4, },

};

#define SET_REGION_FLAGS(flags,num) ((flags)=((flags)&(~0x07))|(num))
#define GET_REGION_FLAGS(flags)     ((flags)&0x07)
#define JEDEC_MFR(_jedec_id)    ((_jedec_id) >> 16)
#define ARRAY_SIZE(x) (sizeof(x) / sizeof((x)[0]))

static int sflash_otp_probe(struct spi_flash *flash,unsigned int jedec_id)
{
	struct sflash_otp *otp_ptr;
	int count = 0;

	for(count = 0, otp_ptr = sflash_otp_data; count < ARRAY_SIZE(sflash_otp_data); count++, otp_ptr++){
		if(jedec_id == otp_ptr->jedec_id)
			break;
	}

	if(count == ARRAY_SIZE(sflash_otp_data))
		return 0;

	flash->otp.start_addr  = otp_ptr->start_addr;
	flash->otp.skip_addr   = otp_ptr->skip_addr;
	flash->otp.region_size = otp_ptr->region_size;
	flash->otp.region_num  = otp_ptr->region_num;
	flash->otp.flags       = otp_ptr->flags;

	return 0;
}

static int sflash_otp_entry(unsigned int on)
{
	struct spi_flash  *flash;
	struct spi_device *spi;
	unsigned char cmd;

	flash = &g_flash_info;
	spi = &g_sflash_master.spi;

	spi_setup(spi);
	switch(JEDEC_MFR(flash->info->jedec_id))
	{
		case 0xc2 /* mxic */:
		case 0xef /* winbond */:
			cmd = on ? 0xB1 : 0xC1;
			return spi_write(spi, &cmd, 1);
			break;
		case 0x1c /* eon */:
			cmd = on ? 0x3A : 0x04;
			return spi_write(spi, &cmd, 1);
			break;
		default /* gd pm paragon issi */:
			return 0;
	}

	return 0;
}

static int sflash_otp_write(unsigned int addr, unsigned char *buf, unsigned int len);
static int sflash_otp_lock(void)
{
	struct spi_flash *flash;
	struct spi_device *spi;
	unsigned char status[3];
	int region;

	flash = &g_flash_info;
	spi = &g_sflash_master.spi;
	region = GET_REGION_FLAGS(flash->otp.flags);

	spi_setup(spi);
	wait_till_ready(spi);

	switch(JEDEC_MFR(flash->info->jedec_id))
	{
		case 0xef /* winbond */:
		case 0xe0 /* paragon */:
			status[0] = read_sr1(spi);
			status[1] = read_sr2(spi);
			status[1] |= 1<<(3 + region);
			write_sr(spi, status, 2, 1);
			break;
		case 0xc8 /* gd */:
			status[1] = read_sr2(spi);
			status[1] |= 1<<(3 + region);
			write_sr(spi, &status[1], 1, 2);
			break;
		case 0xc2 /* mxic */:
			status[0] = 0x2F; //lock otp
			write_enable(spi);
			spi_write(spi, status, 1);
			break;
		case 0x1c /* eon */:
			sflash_otp_entry(1);
			status[0] = read_sr1(spi);
			status[0] |= 1<<7;
			write_sr(spi, &status[0], 1, 1);
			wait_till_ready(spi);
			sflash_otp_entry(0);
			break;
		case 0x7f /* pmc */:
			status[0] = 0;
			if(flash->info->jedec_id == 0x7f9d46){  /* pm25lq032c */
				flash->otp.region_size = 65;
				sflash_otp_write(64, &status[0], 1);
				flash->otp.region_size = 64;
			}
			break;
		case 0x9d /* issi */:
			status[0] = GX_CMD_WRFR;
			status[2] = GX_CMD_RDFR;
			write_enable(spi);
			spi_write_then_read(spi, &status[2], 1, &status[1], 1);
			status[1] |= 1 << (4 + region);
			spi_write(spi, status, 2);
			break;
		default:
			return -1;
	}

	return 0;
}

static int sflash_otp_read(unsigned int addr, unsigned char *buf, unsigned int len);
static int sflash_otp_status(unsigned char *buf)
{
	struct spi_flash *flash;
	struct spi_device *spi;
	unsigned char status[3];
	unsigned int region;
	unsigned char otp_lock = 0;

	flash = &g_flash_info;
	spi = &g_sflash_master.spi;
	region = GET_REGION_FLAGS(flash->otp.flags);

	spi_setup(spi);
	wait_till_ready(spi);

	switch(JEDEC_MFR(flash->info->jedec_id))
	{
		case 0xef /* winbond */:
		case 0xe0 /* paragon */:
			status[0] = read_sr2(spi);
			otp_lock = (status[0] >> (3 + region)) & 0x01;
			break;
		case 0xc8 /* gd */:
			status[0] = read_sr2(spi);
			otp_lock = (status[0] >> (3 + region)) & 0x01;
			break;
		case 0xc2 /* mxic */:
			status[0] = 0x2B; /* read otp status operation */
			spi_write_then_read(spi, &status[0], 1, &status[1], 1);
			otp_lock = (status[1] >> 1) & 0x01;
			break;
		case 0x1c /* eon */:
			sflash_otp_entry(1);
			status[0] = read_sr1(spi);
			otp_lock = (status[0] >> 7) & 0x01;
			wait_till_ready(spi);
			sflash_otp_entry(0);
			break;
		case 0x7f /* pmc */:
			if(flash->info->jedec_id == 0x7f9d46){  /* pm25lq032c */
				flash->otp.region_size = 65;
				sflash_otp_read(64, &status[0], 1);
				flash->otp.region_size = 64;
				otp_lock = (~(status[0] & 0x01)) & 0x1 ;
			}
			break;
		case 0x9d /* issi */:
			status[0] = GX_CMD_RDFR;
			spi_write_then_read(spi, &status[0], 1, &status[1], 1);
			otp_lock = (status[1] >> (4 + region)) & 0x01;
			break;
		default:
			return -1;
	}
	*buf = otp_lock;

	return 0;
}

static int sflash_otp_erase(void)
{
	struct spi_flash *flash;
	struct spi_device *spi;
	unsigned int addr;
	unsigned int region;

	flash = &g_flash_info;
	spi = &g_sflash_master.spi;
	region = GET_REGION_FLAGS(flash->otp.flags);
	addr = flash->otp.start_addr + (region * flash->otp.skip_addr);

	switch(JEDEC_MFR(flash->info->jedec_id))
	{
		case 0xef /* winbond */:
		case 0xe0 /* paragon */:
		case 0xc8 /* gd */:
			flash->command[0] = 0x44;
			break;
		case 0x1c /* eon */:
			flash->command[0] = 0x20;
			break;
		case 0x9d /* issi */:
			flash->command[0] = 0x64;
			break;
		case 0xc2 /* mxic */: /* not support erase operation */
		case 0x7f /* pmc  */:
			return 0;
		default:
			return 0;
	}

	spi_setup(spi);
	wait_till_ready(spi);

	/* set write enable ,the send erase cmd and addr*/
	write_enable(spi);
	sflash_otp_entry(1);
	sflash_addr2cmd(flash, addr, flash->command);
	spi_write(spi, flash->command, sflash_cmdsz(flash));
	wait_till_ready(spi);
	sflash_otp_entry(0);
	return 0;
}

static int sflash_otp_write(unsigned int addr, unsigned char *buf, unsigned int len)
{
	struct spi_flash *flash;
	struct spi_device *spi;
	struct spi_transfer t[2];
	struct spi_message m;
	unsigned int retlen;
	unsigned int page_offset, page_size;
	unsigned int region;
	unsigned char cmd;

	flash = &g_flash_info;
	spi = &g_sflash_master.spi;
	region = GET_REGION_FLAGS(flash->otp.flags);

	if(!len)
		return -1;

	if((addr + len) > flash->otp.region_size)
		return -1;

	addr += flash->otp.start_addr + (region * flash->otp.skip_addr);

	switch(JEDEC_MFR(flash->info->jedec_id))
	{
		case 0xef /* winbond */:
		case 0xe0 /* paragon */:
		case 0xc8 /* gd */:
			cmd = 0x42;
			break;
		case 0xc2 /* mxic */:
		case 0x1c /* eon */:
			cmd = 0x02;
			break;
		case 0x7f /* pmc */:
			cmd = 0xb1;
			break;
		case 0x9d /* issi */:
			cmd = 0x62;
			break;
		default:
			return -1;
	}

	spi_setup(spi);
	spi_message_init(&m);
	memset(t, 0, sizeof(t));

	t[0].tx_buf = flash->command;
	t[0].len = sflash_cmdsz(flash);
	spi_message_add_tail(&t[0], &m);
	t[1].tx_buf = buf;
	spi_message_add_tail(&t[1], &m);

	/* Wait till previous write/erase is done. */
	wait_till_ready(spi);
	sflash_otp_entry(1);
	write_enable(spi);

	flash->command[0] = cmd;
	sflash_addr2cmd(flash, addr, flash->command);

	/*what page do we start write*/
	page_offset = addr % GX_PAGESIZE;

	/* all the write data in one page*/
	if(page_offset + len <= GX_PAGESIZE){
		t[1].len = len;
		spi_async(spi, &m);
		retlen = m.actual_length - sflash_cmdsz(flash);
	}
	else{
		unsigned int i;
		/*write the remainder data on the first page*/
		page_size = GX_PAGESIZE - page_offset;
		t[1].len = page_size;
		spi_async(spi, &m);
		retlen = m.actual_length - sflash_cmdsz(flash);

		/* write everything in pagesize chunks*/
		for(i = page_size; i < len; i += page_size){
			page_size = len - i;
			if(page_size > GX_PAGESIZE)
				page_size = GX_PAGESIZE;

			/* write next page to flash*/
			sflash_addr2cmd(flash, addr + i, flash->command);

			t[1].tx_buf = buf + i;
			t[1].len = page_size;

			wait_till_ready(spi);
			write_enable(spi);
			spi_async(spi, &m);
			if(retlen)
				retlen += m.actual_length - sflash_cmdsz(flash);
		}
	}
	wait_till_ready(spi);
	sflash_otp_entry(0);

	return retlen;
}

static int sflash_otp_read(unsigned int addr, unsigned char *buf, unsigned int len)
{
	struct spi_flash *flash;
	struct spi_device *spi;
	struct spi_transfer t[2];
	struct spi_message m;
	unsigned int retlen;
	unsigned int region;
	unsigned char cmd;
	unsigned char dummy;

	flash = &g_flash_info;
	spi = &g_sflash_master.spi;
	region = GET_REGION_FLAGS(flash->otp.flags);

	if(!len)
		return -1;

	if((addr + len) > flash->otp.region_size)
		return -1;

	addr += flash->otp.start_addr + (region * flash->otp.skip_addr);


	switch(JEDEC_MFR(flash->info->jedec_id))
	{
		case 0xef /* winbond */:
		case 0xe0 /* paragon */:
		case 0xc8 /* gd */:
			cmd = 0x48;
			dummy = 1;
			break;
		case 0xc2 /* mxic */:
		case 0x1c /* eon */:
			cmd = 0x03;
			dummy = 0;
			break;
		case 0x7f /* pmc */:
			cmd = 0x4b;
			dummy = 0;
			break;
		case 0x9d /* issi */:
			cmd = 0x68;
			dummy = 1;
			break;
		default :
			return -1;
	}

	spi_setup(spi);
	spi_message_init(&m);
	memset(t, 0, sizeof(t));

	t[0].tx_buf = flash->command;
	t[0].len = sflash_cmdsz(flash) + dummy;
	spi_message_add_tail(&t[0], &m);
	t[1].rx_buf = buf;
	t[1].len = len;
	spi_message_add_tail(&t[1], &m);

	/* Wait till previous write/erase is done. */
	wait_till_ready(spi);
	sflash_otp_entry(1);
	flash->command[0] = cmd;
	sflash_addr2cmd(flash, addr, flash->command);
	spi_async(spi, &m);
	wait_till_ready(spi);
	sflash_otp_entry(0);
	retlen = m.actual_length - sflash_cmdsz(flash) - dummy;

	return retlen;
}

static int sflash_otp_get_region(unsigned int *region)
{
	struct spi_flash *flash = &g_flash_info;
	*region = flash->otp.region_num;

	return 0;
}

static int sflash_otp_set_region(unsigned int region)
{
	struct spi_flash *flash = &g_flash_info;
	if(region >= 0 && region < flash->otp.region_num)
		SET_REGION_FLAGS(flash->otp.flags, region);
	else
		return -1;

	return 0;
}

struct flash_dev spi_nor_flash_dev = {
	.init                = sflash_init,
	.readdata            = sflash_readdata,
	.gettype             = sflash_gettype,
	.getsize             = sflash_getsize,
	.write_protect_mode  = NULL,
	.write_protect_status= NULL,
	.write_protect_lock  = sflash_write_protect_lock,
	.write_protect_unlock= sflash_write_protect_unlock,
	.chiperase           = sflash_chiperase,
	.erasedata           = sflash_erasedata,
	.pageprogram         = sflash_pageprogram,
	.sync                = sflash_sync,
	.test                = NULL,
	.calcblockrange      = sflash_calcblockrange,
	.badinfo             = NULL,
	.pageprogram_yaffs2  = NULL,
	.readoob             = NULL,
	.writeoob            = NULL,
	.otp_lock            = sflash_otp_lock,
	.otp_status          = sflash_otp_status,
	.otp_erase           = sflash_otp_erase,
	.otp_read            = sflash_otp_read,
	.otp_write           = sflash_otp_write,
	.otp_get_region      = sflash_otp_get_region,
	.otp_set_region      = sflash_otp_set_region
};

