
/* Voice Signal Preprocess
 * Copyright (C) 1991-2018 Nationalchip Co., Ltd
 *
 * spi device.h: spi list init and spi master register
 *
 */


#ifndef __SPI_DEVICE_H__
#define __SPI_DEVICE_H__

#include "spi.h"

void spi_init(void);
int spi_register_master(struct spi_master *master);
int spi_flash_register_master(struct sflash_master *master);

#endif
