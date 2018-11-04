/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * spi_flash.h
 *
 */

#ifndef __SPI_FLASH_H__
#define __SPI_FLASH_H__
#include <common.h>

typedef enum {
    SPI_FLASH_NONE = 0,
    SPI_FLASH_NOR,
    SPI_FLASH_NAND,
} spi_flash_type_t;

typedef enum {
    SPI_FLASH_WP_TOP,
    SPI_FLASH_WP_BOTTOM,
} spi_flash_wp_t;

enum spi_xfer_flags {
    SPI_XFER_NONE,
    SPI_XFER_DMA = 0x800,
};

typedef struct spi_flash_dev {
    spi_flash_type_t type;
    const char *name;
    uint32_t flags;
    uint32_t size;
    uint32_t block_size;
    uint32_t page_size;
    uint32_t oob_size;
    uint32_t wp_mode;
    uint32_t ecc_flags;                                     /* 是否支持内部ecc */

    int  (*read) (ssize_t from, ssize_t len, void *buf);
    int  (*read_dma) (ssize_t from, ssize_t len, void *buf, void *dma_buf, int dma_len);
    int  (*write)(ssize_t to,   ssize_t len, void *buf);
    int  (*erase)(ssize_t from, ssize_t len);
    int  (*read_oob) (ssize_t from, uint32_t offs, ssize_t len, void *buf);
    int  (*write_oob)(ssize_t to,   uint32_t offs, ssize_t len, void *buf);
    int  (*lock)  (ssize_t from, ssize_t len);
    int  (*unlock)(ssize_t from, ssize_t len);
    int  (*islock)(ssize_t from, ssize_t len);
    int  (*block_isbad)  (ssize_t offs);
    int  (*block_markbad)(ssize_t offs);
    void (*sync)(void);

} spi_flash_dev_t;

static inline int spi_flash_read( spi_flash_dev_t *sf, ssize_t from, ssize_t len, void *buf)
{
    return (sf && sf->read) ? sf->read(from, len, buf) : -1;
}

static inline int spi_flash_read_dma( spi_flash_dev_t *sf,
                                     ssize_t from, ssize_t len, void *buf, void *dma_buf, int dma_len)
{
    return (sf && sf->read_dma) ?
    sf->read_dma(from, len, buf, dma_buf, dma_len) : -1;
}

static inline int spi_flash_write(spi_flash_dev_t *sf,
                                  ssize_t to, ssize_t len, void *buf)
{
    return (sf && sf->write) ? sf->write(to, len, buf) : -1;
}

static inline int spi_flash_erase(spi_flash_dev_t *sf,
                                  ssize_t from, ssize_t len)
{
    return (sf && sf->erase) ? sf->erase(from, len) : -1;
}

static inline int spi_flash_erase_chip(spi_flash_dev_t *sf)
{
    return sf ? spi_flash_erase(sf, 0, sf->size) : -1;
}

static inline int spi_flash_read_oob(spi_flash_dev_t *sf, \
                                     ssize_t from, uint32_t offs, ssize_t len, void *buf)
{
    return (sf && sf->read_oob) ? sf->read_oob(from, offs, len, buf) : -1;
}

static inline int spi_flash_write_oob(spi_flash_dev_t *sf, \
                                      ssize_t to, uint32_t offs, ssize_t len, void *buf)
{
    return (sf && sf->write_oob) ? sf->write_oob(to, offs, len, buf) : -1;
}

static inline int spi_flash_lock(spi_flash_dev_t *sf, ssize_t from, ssize_t len)
{
    return (sf && sf->lock) ? sf->lock(from, len) : -1;
}

static inline int spi_flash_lock_chip(spi_flash_dev_t *sf)
{
    return sf ? spi_flash_lock(sf, 0, sf->size) : -1;
}

static inline int spi_flash_unlock(spi_flash_dev_t *sf, ssize_t from, ssize_t len)
{
    return (sf && sf->unlock) ? sf->unlock(from, len) : -1;
}

static inline int spi_flash_unlock_chip(spi_flash_dev_t *sf)
{
    return sf ? spi_flash_unlock(sf, 0, sf->size) : -1;
}

static inline int spi_flash_islock(spi_flash_dev_t *sf, ssize_t from, ssize_t len)
{
    return (sf && sf->islock) ? sf->islock(from, len) : -1;
}

static inline int spi_flash_isbad(spi_flash_dev_t *sf, ssize_t offs)
{
    return (sf && sf->block_isbad) ? sf->block_isbad(offs) : -1;
}

static inline int spi_flash_markbad(spi_flash_dev_t *sf, ssize_t offs)
{
    return (sf && sf->block_markbad) ? sf->block_markbad(offs) : -1;
}

static inline int spi_flash_get_wp_mode(spi_flash_dev_t *sf, uint32_t *wp)
{
    return sf ? sf->wp_mode : -1;
}

static inline int spi_flash_get_type(spi_flash_dev_t *sf, spi_flash_type_t *type)
{
    return sf ? sf->type : SPI_FLASH_NONE;
}

static inline int spi_flash_get_size(spi_flash_dev_t *sf, uint32_t *size)
{
    return sf ? sf->size : -1;
}

extern int spi_flash_sync_(spi_flash_dev_t *sf);
extern spi_flash_dev_t *spi_flash_probe(spi_flash_type_t type,
                                        int bus, int cs, int speed, enum spi_xfer_flags flags);

#endif
