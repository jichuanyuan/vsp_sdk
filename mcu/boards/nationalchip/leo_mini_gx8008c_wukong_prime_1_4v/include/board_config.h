/* Voice Signal Preprocess
 * Copyright (C) 2001-2022 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * board_config.h: Board configuration for GX8008C_WUKONG_PRIME_V1.4_20220428 board
 *
 */

#ifndef __BOARD_CONFIG_H__
#define __BOARD_CONFIG_H__

#include <soc_config.h>
#include <base_addr.h>
#include <autoconf.h>

/*
 * Some macro used by link.ld
 */
#define CONFIG_BOARD_PATH           boards/nationalchip/leo_mini_gx8008c_wukong_prime_1_4v

#define CONFIG_DW_UART0_CLK         ((_PLL_FREQ_ > 700000000) ? 192000000 : (_PLL_FREQ_ > 200000000 ? 58982400 : 44236800))
#define CONFIG_DW_UART1_CLK         ((_PLL_FREQ_ > 700000000) ? 192000000 : (_PLL_FREQ_ > 200000000 ? 58982400 : 44236800))

#define CONFIG_SPL_DESIGNWARE_UART_CLKDIV ((CONFIG_DW_UART1_CLK + (8 * 115200)) / (16 * 115200)) // stage1 打印控制
#define CONFIG_SPL_DESIGNWARE_UART_CLKDLF ((unsigned int)(((CONFIG_DW_UART1_CLK % (16 * 115200) * 1.0) / (16 * 115200) * (1 << 4))))

#define CONFIG_SERIAL_PORT          1
#define CONFIG_SERIAL_BAUD_RATE     115200
#define CONFIG_PROXY_SERIAL_BAUD_RATE 614400

/* SPI FLASH */
#define CONFIG_FLASH_SPI_CLK_SRC        _FLASH_FREQ_ /* 50MHz */
#define CONFIG_SF_DEFAULT_CLKDIV        2            /* 分频数必须为偶数且非0 */
#define CONFIG_SF_DEFAULT_SPEED         (CONFIG_FLASH_SPI_CLK_SRC / CONFIG_SF_DEFAULT_CLKDIV)

#ifdef CONFIG_XTAL_FREQUENCE_12M
#define CONFIG_SF_SAMPLE_DELAY          1
#else
#define CONFIG_SF_SAMPLE_DELAY          (CONFIG_FLASH_SPI_CLK_SRC <= 150000000 ? 1 : 2)
#endif

#define CONFIG_SF_DEFAULT_CS            0
#define CONFIG_SF_DEFAULT_MODE          0

/*GENERAL_SPI*/
#define CONFIG_GENERAL_SPI_CLK_SRC      ((_PLL_FREQ_ > 400000000) ? 200000000 : (_PLL_FREQ_ > 200000000 ? 100000000 : (_PLL_FREQ_ / 2)))
#define CONFIG_GENERAL_SPI_BUS_SN       0

/* GPIO Settings */
#define CONFIG_BOARD_GPIO_MUTE_BTN  0
#define CONFIG_BOARD_GPIO_MUTE_SPK  32     // 用于关闭扬声器驱动电路
#define CONFIG_BOARD_GPIO_MUTE_SPK_LEVEL 0 // 0: 低电平静音, 1: 高电平静音


/*Frequence Settings*/


#define _GET_DTO(freq) (((freq) > ((_PLL_FREQ_)/2)) ? -1 : (unsigned int)(((unsigned long long)(freq) * (1<<30) + _PLL_FREQ_/2) / _PLL_FREQ_))

#ifdef CONFIG_MCU_FREQUENCE_150M
# define _MCU_FREQ_ (150000000)
#elif (defined CONFIG_MCU_FREQUENCE_100M)
# define _MCU_FREQ_ (100000000)
#elif (defined CONFIG_MCU_FREQUENCE_50M)
# define _MCU_FREQ_ (50000000)
#else
# error "MCU Frequence Is Error !!!"
#endif

#ifdef CONFIG_DSP_FREQUENCE_400M
# define _DSP_FREQ_ (400000000)
#elif (defined CONFIG_DSP_FREQUENCE_516M)
# define _DSP_FREQ_ (516000000)
#elif (defined CONFIG_DSP_FREQUENCE_390M)
# define _DSP_FREQ_ (390000000)
#elif (defined CONFIG_DSP_FREQUENCE_300M)
# define _DSP_FREQ_ (300000000)
#elif (defined CONFIG_DSP_FREQUENCE_200M)
# define _DSP_FREQ_ (200000000)
#elif (defined CONFIG_DSP_FREQUENCE_150M)
# define _DSP_FREQ_ (150000000)
#elif (defined CONFIG_DSP_FREQUENCE_100M)
# define _DSP_FREQ_ (100000000)
#elif (defined CONFIG_DSP_FREQUENCE_50M)
# define _DSP_FREQ_ (50000000)
#else
# error "DSP Frequence Is Error !!!"
#endif

#ifdef CONFIG_SRAM_FREQUENCE_150M
# define _SRAM_FREQ_ (150000000)
#elif (defined CONFIG_SRAM_FREQUENCE_300M)
# define _SRAM_FREQ_ (300000000)
#elif (defined CONFIG_SRAM_FREQUENCE_100M)
# define _SRAM_FREQ_ (100000000)
#elif (defined CONFIG_SRAM_FREQUENCE_50M)
# define _SRAM_FREQ_ (50000000)
#else
# error "Sram Frequence Is Error !!!"
#endif

#ifdef CONFIG_FLASH_FREQUENCE_200M
# define _FLASH_FREQ_ (200000000)
#elif (defined CONFIG_FLASH_FREQUENCE_150M)
# define _FLASH_FREQ_ (150000000)
#elif (defined CONFIG_FLASH_FREQUENCE_100M)
# define _FLASH_FREQ_ (100000000)
#elif (defined CONFIG_FLASH_FREQUENCE_50M)
# define _FLASH_FREQ_ (50000000)
#else
# error "Flash Frequence Is Error !!!"
#endif

#if 0
#if     ((((_MCU_FREQ_) * (1<<30)) % _PLL_FREQ_) != 0)
#  error "set not supported value to MCU Frequence!"
#endif

#if     ((((_DSP_FREQ_) * (1<<30)) % _PLL_FREQ_) != 0)
//#  error "set not supported value to DSP Frequence!"
#endif

#if     ((((_SRAM_FREQ_) * (1<<30)) % _PLL_FREQ_) != 0)
#  error "set not supported value to SRAM Frequence!"
#endif
#endif

#endif    /* __BOARD_CONFIG_H__ */
