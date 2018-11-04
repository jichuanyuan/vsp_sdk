/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * spi_flash.c: public spi nor/nand flash driver
 *
 */

#include <stdio.h>
#include <string.h>
#include <board_config.h>
#include <driver/spi_flash.h>
#include "driver/simple_spi.h"
#include "driver/simple_spi_nand.h"
#include <string.h>

#include "driver/flash.h"

#define FLASH_SAMPLE 2
#define FLASH_MAX_HZ 85000000
#define FLASH_SPI_MODE 0x800

static struct flash_dev *fdev = NULL;

int SpiFlashInit(void *dma_buffer, int dma_bufsize)
{
    fdev = spi_flash_probe(CONFIG_SF_SAMPLE_DELAY, 0, CONFIG_SF_DEFAULT_SPEED, 0x800);

    if (fdev == NULL)
        return -1;
    else
        return 0;
}

int SpiFlashRead(unsigned int addr, unsigned char *data, unsigned int len)
{
    return spi_flash_readdata(fdev, addr, data, len);
}

int SpiFlashWrite(unsigned int addr, unsigned char *data, unsigned int len)
{
    return spi_flash_pageprogram(fdev, addr, data, len);
}

int SpiFlashProgram(unsigned int addr, unsigned char *data, unsigned int len)
{
    return spi_flash_pageprogram(fdev, addr, data, len);
}

int SpiFlashLock(void)
{
    return spi_flash_write_protect_lock(fdev, 0);
}

int SpiFlashUnlock(void)
{
    return spi_flash_write_protect_unlock(fdev);
}

int SpiFlashErase(unsigned int addr, unsigned int len)
{
    return spi_flash_erasedata(fdev, addr, len);
}

int SpiFlashChiperase(void)
{
    return spi_flash_chiperase(fdev);
}

int SpiFlashDone(void)
{
    return 0;
}
