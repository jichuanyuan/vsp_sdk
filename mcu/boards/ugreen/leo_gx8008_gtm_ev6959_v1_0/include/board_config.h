/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * board_config.h: Board configuration for GMT_EV6959_v1.0 board
 *
 */

#ifndef __BOARD_CONFIG_H__
#define __BOARD_CONFIG_H__

#include <soc_config.h>
#include <base_addr.h>

/*
 * Some macro used by link.ld
 */
#define CONFIG_BOARD_PATH           boards/ugreen/leo_gx8008_gtm_ev6959_v1_0
#define CONFIG_DW_UART_CLK          27000000
#define CONFIG_SPL_DESIGNWARE_UART_CLKDIV 15  /* (CONFIG_DW_UART_CLK + (8 * baudrate)) / (16 * baudrate) */
#define CONFIG_SERIAL_PORT          0
#define CONFIG_SERIAL_BAUD_RATE     9600

/* SPI FLASH */
#define CONFIG_DESIGNWARE_SPI_CLK   150000000
#define CONFIG_SPL_DESIGNWARE_SPI_CLKDIV 2  /* 必须为偶数且非0 */

#define CONFIG_SF_SAMPLE_DELAY      1
#define CONFIG_SF_DEFAULT_CS        0
#define CONFIG_SF_DEFAULT_SPEED     (CONFIG_DESIGNWARE_SPI_CLK / CONFIG_SPL_DESIGNWARE_SPI_CLKDIV)
#define CONFIG_SF_DEFAULT_MODE      0

/* GPIO Settings */

#endif	/* __BOARD_CONFIG_H__ */
