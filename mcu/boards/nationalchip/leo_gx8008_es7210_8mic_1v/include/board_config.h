/* Voice Signal Preprocess
 * Copyright (C) 2001-2023 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * board_config.h: Board configuration for BOARD_GX8008_WUKONG_1V board
 *
 */

#ifndef __BOARD_CONFIG_H__
#define __BOARD_CONFIG_H__

#include <autoconf.h>
#include <soc_config.h>
#include <base_addr.h>

/*
 * Some macro used by link.ld
 */
#define CONFIG_BOARD_PATH                   boards/nationalchip/leo_gx8008_es7210_8mic_1v

#define CONFIG_SERIAL_PORT                  0
#define CONFIG_SERIAL_BAUD_RATE             115200
#define CONFIG_PROXY_SERIAL_BAUD_RATE       614400

#define CONFIG_DW_UART0_CLK                 ((_PLL_FREQ_ > 700000000) ? 192000000 : (_PLL_FREQ_ > 200000000 ? 58982400 : 44236800))
#define CONFIG_DW_UART1_CLK                 ((_PLL_FREQ_ > 700000000) ? 192000000 : (_PLL_FREQ_ > 200000000 ? 58982400 : 44236800))

#define CONFIG_SPL_DESIGNWARE_UART_CLKDIV   ((CONFIG_DW_UART0_CLK + (8 * CONFIG_SERIAL_BAUD_RATE)) / (16 * CONFIG_SERIAL_BAUD_RATE)) /* (CONFIG_DW_UART_CLK + (8 * baudrate)) / (16 * baudrate) */

/* SPI FLASH */
#define CONFIG_DESIGNWARE_SPI_CLK           _FLASH_FREQ_
#define CONFIG_SF_SAMPLE_DELAY              1 // 由SPD测试确定 http://git.nationalchip.com/redmine/issues/361432
#define CONFIG_SF_DEFAULT_CS                0
#define CONFIG_SF_DEFAULT_SPEED             (CONFIG_DESIGNWARE_SPI_CLK / CONFIG_SF_DEFAULT_CLKDIV)
#define CONFIG_SF_DEFAULT_MODE              0

/* GPIO Settings */
#ifdef CONFIG_BOARD_GX8008_ES7210_8MIC_1V
# define CONFIG_BOARD_GPIO_MUTE_BTN          0   /* 定义静音按键 */
# define CONFIG_BOARD_GPIO_MUTE_SPK          9   /* 用于关闭扬声器驱动电路 */
# define CONFIG_BOARD_GPIO_MUTE_SPK_LEVEL    0   /* 0: 低电平静音, 1: 高电平静音 */
#else
# define CONFIG_BOARD_GPIO_MUTE_BTN          0   /* 定义静音按键 */
# define CONFIG_BOARD_GPIO_MUTE_SPK          0   /* 用于关闭扬声器驱动电路 */
# define CONFIG_BOARD_GPIO_MUTE_SPK_LEVEL    0   /* 0: 低电平静音, 1: 高电平静音 */
#endif

/* Frequence Settings */
#define _GET_DTO(freq) (((freq) > ((_PLL_FREQ_)/2)) ? -1 : (unsigned int)(((unsigned long long)(freq) * (1<<30) + _PLL_FREQ_/2) / _PLL_FREQ_))

#ifdef CONFIG_MCU_FREQUENCE_150M
# define _MCU_FREQ_ (150000000)
#elif (defined CONFIG_MCU_FREQUENCE_100M)
# define _MCU_FREQ_ (100000000)
#elif (defined CONFIG_MCU_FREQUENCE_50M)
# define _MCU_FREQ_ (50000000)
#else
# define _MCU_FREQ_ (150000000)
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
# define _DSP_FREQ_ (400000000)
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
# define _SRAM_FREQ_ (150000000)
#endif

// 8008 flash频率 跟随 MCU频率
#ifdef CONFIG_FLASH_FREQUENCE_75M
# define _FLASH_FREQ_ (150000000)
# define CONFIG_SF_DEFAULT_CLKDIV        2            /* 分频数必须为偶数且非0 */
#elif (defined CONFIG_FLASH_FREQUENCE_50M)
# define _FLASH_FREQ_ (100000000)
# define CONFIG_SF_DEFAULT_CLKDIV        2            /* 分频数必须为偶数且非0 */
#elif (defined CONFIG_FLASH_FREQUENCE_37_5M)
# define _FLASH_FREQ_ (150000000)
# define CONFIG_SF_DEFAULT_CLKDIV        4            /* 分频数必须为偶数且非0 */
#else
# error "Flash Frequence Is Error !!!"
#endif

#endif    /* __BOARD_CONFIG_H__ */
