/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * simple_spi_nor.h
 *
 */

#ifndef __SIMPLE_SPI_NOR_H__
#define __SIMPLE_SPI_NOR_H__

#include <common.h>
#include "../spi_flash.h"

// GX series serial flash
#define GX_CMD_WREN           0x06      // write enable
#define GX_CMD_WRDI           0x04      // write disable
#define GX_CMD_RDSR1          0x05      // read status1 register
#define GX_CMD_RDSR2          0x35      // read status2/configure register
#define GX_CMD_WRSR1          0x01      // write status/configure register
#define GX_CMD_WRSR2          0X31      // write status/configure register
#define GX_CMD_WRSR3          0X11      // write status/configure register
#define GX_CMD_READ           0x03      // read data bytes
#define GX_CMD_FAST_READ      0x0b      // read data bytes at higher speed
#define GX_CMD_DREAD          0x3B      // read data dual output
#define GX_CMD_QREAD          0x6B      // read data quad output
#define GX_CMD_PP             0x02      // page program
#define GX_CMD_SE             0x20      // sector erase
#define GX_CMD_BE             0xd8      // block erase
#define GX_CMD_CE             0xc7      // chip erase
#define GX_CMD_DP             0xb9      // deep power down
#define GX_CMD_RES            0xab      // release from deep power down
#define GX_CMD_READID         0x9F      // read ID
#define GX_CMD_READID_BAK     0x90      // read ID for WinBond
#define GX_CMD_WREAR          0xC5      //Write Extended Address Register

/*
 * spi read/write/erase  mode Macro
 */
#define FAST_READ             0X10
#define DUAL_READ             0X20

/* Used for Macronix and Winbond flashes. */
#define GX_CMD_EN4B           0xb7    /* Enter 4-byte mode */
#define GX_CMD_EX4B           0xe9    /* Exit 4-byte mode */
/* Used for Spansion flashes only. */
#define GX_CMD_BRWR           0x17    /* Bank register write */
/* Usec for ISSI flashes only. */
#define GX_CMD_RDFR           0x48    /* Read Function Register */
#define GX_CMD_WRFR           0x42    /* Write Function Register */


typedef struct{
    uint8_t  cmd_len;
    uint8_t  cmd[5];
    uint32_t xfer_len;
    uint8_t  *tx;
    uint8_t  *rx;
} xfer_cmd_t;


struct snr_info {
    const char *name;
    uint32_t    jedec_id;
    uint32_t    sector_size; // size of  sector.
    uint32_t    n_sectors;   // Number of sectors on device.  int size;
    uint32_t    flag;
    uint32_t    addr_width;
};

#define SPIFLASH_MAGIC_NUM  0XAA55AA55
#define Tranverse32(x)  ((0x00ff & (x   >> 24)) | ((0xff0000 & (x)) >> 8 )    |\
((0xff00 & (x)) << 8 )  | ((0x0000ff & (x)) << 24))
#define Tranverse24(x)  ((0xff & (x >> 16)) | (0xff00 & (x)) | ((0xff & (x)) << 16))

extern spi_flash_dev_t *snr_init(int bus, int cs, int speed, int mode);

#endif
