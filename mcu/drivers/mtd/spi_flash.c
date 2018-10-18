/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * spi_flash.c: public spi nor/nand flash driver
 *
 */

#include <driver/spi_flash.h>

#include "flash.h"
#include "spi/spi.h"
#include "spi/spi_device.h"

#define FLASH_BUS_NUM 0
#define FLASH_CS 0
#define FLASH_MAX_HZ 85000000
#define FLASH_SPI_MODE 0x800

static struct flash_dev *fdev = NULL;

int SpiFlashInit(void *dma_buffer, int dma_bufsize)
{
    spi_init();
    spi_probe();
    fdev = spi_flash_probe(FLASH_BUS_NUM, FLASH_CS, FLASH_MAX_HZ, FLASH_SPI_MODE);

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

int SpiFlashLock(void)
{
    return 0;
}

int SpiFlashUnlock(void)
{
    return 0;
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
