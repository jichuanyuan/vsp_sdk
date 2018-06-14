/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * board_config.h: Board configuration for ssd board
 *
 */

#ifndef __BOARD_CONFIG_H__
#define __BOARD_CONFIG_H__

#include <soc_config.h>
#include <base_addr.h>

/*
 * Some macro used by link.ld
 */
#define CONFIG_BOARD_PATH           boards/rokid/leo_gx8010_rkd_3v

#define CONFIG_DW_UART_CLK          27000000
#define CONFIG_SPL_DESIGNWARE_UART_CLKDIV 15  /* (CONFIG_DW_UART_CLK + (8 * baudrate)) / (16 * baudrate) */
#define CONFIG_SERIAL_PORT          0
#define CONFIG_SERIAL_BAUD_RATE     115200

/* SPI FLASH */
#define CONFIG_DESIGNWARE_SPI_CLK   150000000
#define CONFIG_SPL_DESIGNWARE_SPI_CLKDIV 2  /* CONFIG_DESIGNWARE_SPI_CLK/speed_hz */

#define CONFIG_SF_DEFAULT_BUS       0
#define CONFIG_SF_DEFAULT_CS        0
#define CONFIG_SF_DEFAULT_SPEED     30000000
#define CONFIG_SF_DEFAULT_MODE      0

/* GPIO Settings */
#define CONFIG_BOARD_GPIO_MUTE_BTN  7

/* BUTTON GPIO PORT */
// GPIO can't be shared between Button, WiFi, Power Charger
#define CONFIG_BOARD_WAKEUP_BUTTON_GPIO 8
//#define CONFIG_BOARD_WAKEUP_WIFI_GPIO
//#define CONFIG_BOARD_WAKEUP_CHARGE_GPIO

#endif  /* __BOARD_CONFIG_H__ */
