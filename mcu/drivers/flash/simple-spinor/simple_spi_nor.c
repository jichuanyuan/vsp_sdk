/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * simple_spi_nor.c
 *
 */

#include "simple_spi_nor.h"
#include "../simple_spi.h"

static struct snr_info *g_info;

#define SNR_INFO_FILL(_name, _id, _sz, _num, _fg, _w) {                        \
.name        = (_name),                                                \
.jedec_id    = (_id),                                                  \
.sector_size = (_sz),                                                  \
.n_sectors   = (_num),                                                 \
.flag        = (_fg),                                                  \
.addr_width  = (_w),                                                   \
}

static struct snr_info g_snr_info[] = {
    SNR_INFO_FILL("en25f16",   0x001c3115, 64*1024, 32,  0,         0),     //en25f16-100HIP 16 MBit devices.
    SNR_INFO_FILL("en25q16",   0x001c3015, 64*1024, 32,  0,         0),     // en25q16 16 MBit devices.
    SNR_INFO_FILL("en25qh16",  0x001c7015, 64*1024, 32,  DUAL_READ, 0),     // en25qh16-104HIP 16 MBit devices.
    SNR_INFO_FILL("en25f32",   0x001c3116, 64*1024, 64,  0,         0),     // en25f32 32 MBit devices.
    SNR_INFO_FILL("en25q32",   0x001c3016, 64*1024, 64,  DUAL_READ, 0),     // en25q32b-104HIP 32 MBit devices.
    SNR_INFO_FILL("en25q64",   0x001c3017, 64*1024, 128, DUAL_READ, 0),     // en25q64-104HIP 64 MBit devices.
    SNR_INFO_FILL("en25q128",  0x001c3018, 64*1024, 256, 0,         0),     // en25q128_d 128 MBit devices.
    SNR_INFO_FILL("en25qh128", 0x001c7018, 64*1024, 256, DUAL_READ, 0),     // en25qh128_d 128 MBit devices.

    SNR_INFO_FILL("f25l016",   0x008c2115, 64*1024, 32,  0,         0),     // f25l16pa  16 MBit devices.
    SNR_INFO_FILL("en25qh128", 0x001c7018, 64*1024, 256, DUAL_READ, 0),     // f25l032qa 32 MBit devices.

    SNR_INFO_FILL("gd25q16",   0x00c84015, 64*1024, 32,  DUAL_READ, 0),     // gd25q16 16 MBit devices.
    SNR_INFO_FILL("gd25q32",   0x00c84016, 64*1024, 64,  DUAL_READ, 0),     // gd25q32 32 MBit devices.
    SNR_INFO_FILL("gd25q64",   0x00c84017, 64*1024, 128, DUAL_READ, 0),     // gd25q64 64 MBit devices.
    SNR_INFO_FILL("gd25q128",  0x00c84018, 64*1024, 256, 0,         0),     // gd25q128 128 MBit devices.

    SNR_INFO_FILL("m25p016",   0x00202015, 64*1024, 32,  0,         0),     // flash m25p16 16MBit devices.
    SNR_INFO_FILL("n25q032",   0x0020ba16, 64*1024, 64,  DUAL_READ, 0),     // flash n25q032pa 32MBit devices.
    SNR_INFO_FILL("n25q064",   0x0020ba17, 64*1024, 128, DUAL_READ, 0),     // flash n25q064 64MBit devices.
    SNR_INFO_FILL("m25p128",   0x00202018, 64*1024, 256, 0,         0),     // flash m25p128 128MBit devices.
    SNR_INFO_FILL("n25q128",   0x0020ba18, 64*1024, 256, DUAL_READ, 0),     // flash n25q128 128MBit devices.

    SNR_INFO_FILL("mx25l16",   0x00c22015, 64*1024, 32,  0,         0),     // mx25l1606E 16 MBit devices.
    SNR_INFO_FILL("mx25l32",   0x00c22016, 64*1024, 64,  DUAL_READ, 0),     // mx25l3206E 32 MBit devices.
    SNR_INFO_FILL("mx25l64",   0x00c22017, 64*1024, 128, DUAL_READ, 0),     // mx25l6406E 64 MBit devices.
    SNR_INFO_FILL("mx25l128",  0x00c22018, 64*1024, 256, DUAL_READ, 0),     // mx25l12835E 128 MBit devices.
    SNR_INFO_FILL("mx25l256",  0x00c22019, 64*1024, 512, DUAL_READ, 0),     // mx25l25635F 256 MBit devices.

    SNR_INFO_FILL("w25q16",    0x00ef4015, 64*1024, 32,  DUAL_READ, 0),     // w25q16bv /W25Q16 16 MBit device
    SNR_INFO_FILL("w25q32",    0x00ef4016, 64*1024, 64,  DUAL_READ, 0),     // w25q32bv /W25Q32 32 MBit device
    SNR_INFO_FILL("w25q32dw",  0x00ef6016, 64*1024, 64,  DUAL_READ, 0),     // w25q32dw 32 MBit devices.
    SNR_INFO_FILL("w25q64",    0x00ef4017, 64*1024, 128, DUAL_READ, 0),     // w25q64bv /W25Q64 64 MBit device
    SNR_INFO_FILL("w25q128",   0x00ef4018, 64*1024, 256, DUAL_READ, 0),     // w25q128bv /W25Q128 128 MBit dev
    SNR_INFO_FILL("w25q256",   0x00ef4019, 64*1024, 512, DUAL_READ, 0),     // w25q256bv /W25Q256 256 MBit dev

    SNR_INFO_FILL("s25fl032",  0x00010215, 64*1024, 64,  0,         0),     // s25fl032p 32 MBit devices.
    SNR_INFO_FILL("s25fl064",  0x00010216, 64*1024, 128, 0,         0),     // s25fl064p 64 MBit devices.
    SNR_INFO_FILL("s25fl128",  0x00012018, 64*1024, 256, 0,         0),     // s25fl128p 128 MBit devices.
    SNR_INFO_FILL("s25fl256",  0x00010219, 64*1024, 512, 0,         0),     // s25fl256p 128 MBit devices.

    SNR_INFO_FILL("pm25lq032", 0x007f9d46, 64*1024, 64,  DUAL_READ, 0),     // pm25lq032  32 MBit devices.
    SNR_INFO_FILL("pn25f32",   0x00e04016, 64*1024, 64,  DUAL_READ, 0),     // pm25f32  32 MBit devices.
    SNR_INFO_FILL("ic25lp064", 0x009d6017, 64*1024, 128, DUAL_READ, 0),     // ic25lp064  64 MBit devices.

    SNR_INFO_FILL("by25q32bs", 0x00684016, 64*1024, 64,  0,         0),     // by25q32bs 32 Mbit devices.
    SNR_INFO_FILL("by25q64as", 0x00684017, 64*1024, 128, 0,         0),     // by25q64as 64 Mbit devices.

    SNR_INFO_FILL("xt25f04b",  0x000b4013, 64*1024, 8,   0,         0),     // xt25f04b  4 MBit devices.
    SNR_INFO_FILL("xt25f08b",  0x000b4014, 64*1024, 16,  0,         0),     // xt25f08b  8 MBit devices.
    SNR_INFO_FILL("xt25f16b",  0x000b4015, 64*1024, 32,  0,         0),     // xt25f16b  16 MBit devices.
    SNR_INFO_FILL("xt25f32b",  0x000b4016, 64*1024, 64,  0,         0),     // xt25f32b  32 MBit devices.
    SNR_INFO_FILL("xt25f64b",  0x000b4017, 64*1024, 128, 0,         0),     // xt25f64b  64 MBit devices.

    SNR_INFO_FILL("yc25q16w",  0x005e4015, 64*1024, 32,  0,         0),     // yc25q16w  16 Mbit devices.
    SNR_INFO_FILL("yc25q16p",  0x00856015, 64*1024, 32,  0,         0),     // yc25q16p  16 Mbit devices.

    SNR_INFO_FILL(NULL,        0x00,       0x00,    0,   0,         0),     // end
};

static int xfer_cmd(xfer_cmd_t *xfer, void *dma_buf, int dma_len)
{
    uint32_t flags = xfer->xfer_len ?\
    SPI_XFER_BEGIN : SPI_XFER_BEGIN | SPI_XFER_END;

    simple_spi_xfer(xfer->cmd, NULL, xfer->cmd_len, flags, dma_buf, dma_len);

    if(xfer->xfer_len)
        xfer->cmd_len += simple_spi_xfer(xfer->tx, xfer->rx,\
                                         xfer->xfer_len, SPI_XFER_END, dma_buf, dma_len);

    return xfer->cmd_len;
}

static int snr_read_dma(ssize_t addr, ssize_t len, void *buf, void *dma_buf, int dma_len)
{
    xfer_cmd_t cmd;
    if(g_info->addr_width == 3){
        cmd.cmd_len = 5,
        cmd.cmd[0]  = GX_CMD_FAST_READ;
        cmd.cmd[1]  = 0xff & (addr >> 16);
        cmd.cmd[2]  = 0xff & (addr >> 8 );
        cmd.cmd[3]  = 0xff & (addr >> 0 );
        cmd.cmd[4]  = 0xff; //dummy byte for fast read
    }else{
        cmd.cmd_len = 5,
        cmd.cmd[0]  = GX_CMD_READ;
        cmd.cmd[1]  = 0xff & (addr >> 24);
        cmd.cmd[2]  = 0xff & (addr >> 16);
        cmd.cmd[3]  = 0xff & (addr >> 8 );
        cmd.cmd[4]  = 0xff & (addr >> 0 );
    }

    cmd.xfer_len    = len;
    cmd.tx          = NULL;
    cmd.rx          = (uint8_t*)buf;
    xfer_cmd(&cmd, dma_buf, dma_len);
    return 0;
}

static int snr_read(ssize_t addr, ssize_t len, void *buf)
{
    return snr_read_dma(addr, len, buf, NULL, 0);
}

static int snr_readid(void)
{
    int temp = 0;
    xfer_cmd_t cmd = {
        .cmd_len   = 1,
        .cmd       = { GX_CMD_READID, 0 },
        .xfer_len  = 3,
        .tx        = NULL,
        .rx        = (uint8_t*)&temp,
    };
    xfer_cmd(&cmd, NULL, 0);

    return Tranverse24(temp);
}

static struct snr_info *snr_get_info(uint32_t id)
{
    struct snr_info *info = g_snr_info;

    while(info->jedec_id != 0){
        if(info->jedec_id == id)
            return info;
        ++info;
    }

    return NULL;
}

/* Enable/disable 4-byte addressing mode. */
static int set_4byte(struct snr_info *info, int enable)
{
    uint32_t jedec_id = info->jedec_id;
    xfer_cmd_t cmd = {
        .cmd_len   = 1,
        .xfer_len  = 0,
    };

    switch (jedec_id>>16) {
        case 0xC2 : /* MXIC */
        case 0xEF : /* winbond */
            if(enable){
                cmd.cmd[0]  = GX_CMD_EN4B;
                xfer_cmd(&cmd, NULL, 0);

            }else{
                cmd.cmd[0]  = GX_CMD_EX4B;
                xfer_cmd(&cmd, NULL, 0);

                cmd.cmd[0]  = GX_CMD_WREN;
                xfer_cmd(&cmd, NULL, 0);

                cmd.cmd_len = 2;
                cmd.cmd[0]  = GX_CMD_WREAR;
                cmd.cmd[1]  = 0;
                xfer_cmd(&cmd, NULL, 0);
            }
        default:
            cmd.cmd_len = 2;
            cmd.cmd[0]  = GX_CMD_BRWR;
            cmd.cmd[1]  = enable << 7;
            xfer_cmd(&cmd, NULL, 0);
    }
    return enable ? 4 : 3;

}

static spi_flash_dev_t  spi_flash_dev = {
    .read     = snr_read,
    .read_dma = snr_read_dma,
};

spi_flash_dev_t *snr_init(int bus, int cs, int speed, int mode)
{
    spi_flash_dev_t *sf = &spi_flash_dev;

    simple_spi_init(speed > 40000000 ? 1 : 0, cs, speed, mode, SPI_FLASH_NOR);

    g_info = snr_get_info(snr_readid());

    if(!g_info)
        return NULL;

    sf->name       = g_info->name;
    sf->flags      = g_info->flag;
    sf->block_size = g_info->sector_size;
    sf->page_size  = 0;
    sf->size       = g_info->sector_size * g_info->n_sectors;
    g_info->addr_width = set_4byte(g_info, (sf->size > 0x1000000) ? 1 : 0);

    return sf;
}
