/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * spi_flash.c
 *
 */

#include "spi_flash.h"
#include "simple-spinor/simple_spi_nor.h"
#include <driver/spi_flash.h>
#include <board_config.h>

int spi_flash_sync_(spi_flash_dev_t *sf)
{
    return 0;
}

static inline int spi_flash_check(spi_flash_dev_t *sf)
{
    return 0;
}

typedef spi_flash_dev_t* (*spi_probe_func_t)(int,int,int, int);

static spi_probe_func_t g_spi_flash_init[] = {
    [SPI_FLASH_NOR] = snr_init,
};

spi_flash_dev_t *spi_flash_probe(spi_flash_type_t type,
                                 int bus,int cs, int speed, enum spi_xfer_flags flags)
{
    spi_flash_dev_t *sf = g_spi_flash_init[type](bus, cs, speed, flags);
    sf->type = type;
    return spi_flash_check(sf) ? NULL : sf;
}

//=================================================================================================

static void *s_dma_buffer = NULL;
static int s_dma_bufsize = 0;
static spi_flash_dev_t *s_flash_dev = NULL;

int SpiFlashInit(void *dma_buffer, int dma_bufsize)
{
    s_flash_dev = spi_flash_probe(SPI_FLASH_NOR, 0, 0, CONFIG_SF_DEFAULT_SPEED, SPI_XFER_DMA);
    if (s_flash_dev) {
        s_dma_buffer = dma_buffer;
        s_dma_bufsize = dma_bufsize;
        return 0;
    }
    return -1;
}

int SpiFlashRead(unsigned int addr, unsigned char *data, unsigned int len)
{
    if (!s_flash_dev)
        return -1;
    if (s_dma_buffer && s_dma_bufsize)
        return spi_flash_read_dma(s_flash_dev, addr, len, data, s_dma_buffer, s_dma_bufsize);
    else
        return spi_flash_read(s_flash_dev, addr, len, data);
}

int SpiFlashWrite(unsigned int addr, unsigned char *data, unsigned int len)
{
    return spi_flash_write(s_flash_dev, addr, len, data);
}

int SpiFlashLock(void)
{
    return -1;
}

int SpiFlashUnlock(void)
{
    return -1;
}

int SpiFlashErase(unsigned int addr, unsigned int len)
{
    return spi_flash_erase(s_flash_dev, addr, len);
}

int SpiFlashChiperase(void)
{
    return spi_flash_erase_chip(s_flash_dev);
}

int SpiFlashDone(void)
{
    return 0;
}
