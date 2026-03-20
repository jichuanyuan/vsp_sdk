/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * soc_config.h: Default configuration settings for GX8010NRE
 */

#ifndef __SOC_CONFIG_H__
#define __SOC_CONFIG_H__
#include <autoconf.h>

/*
 * Memory configurations */

// Stage1 16K
#define CONFIG_STAGE1_IRAM_BASE     0x20000000
#define CONFIG_STAGE1_DRAM_BASE     0x40000000

#ifdef CONFIG_MCU_ENABLE_BOOT_TOOL
#define CONFIG_STAGE1_IRAM_SIZE     0x8000
#define CONFIG_STAGE1_DRAM_SIZE     0x8000
#else
#define CONFIG_STAGE1_IRAM_SIZE     0x4000
#define CONFIG_STAGE1_DRAM_SIZE     0x4000
#endif

// Stage2 256K (SNPU)
#define CONFIG_STAGE2_STACK_SIZE    0x100

#define CONFIG_MCU_SRAM_SIZE        ((CONFIG_SOC_SRAM_SIZE_KB - CONFIG_DSP_SRAM_SIZE_KB) * 1024)
#define CONFIG_STAGE2_IRAM_BASE     (CONFIG_STAGE1_IRAM_BASE + CONFIG_STAGE1_IRAM_SIZE)
#define CONFIG_STAGE2_IRAM_SIZE     (CONFIG_MCU_SRAM_SIZE - CONFIG_STAGE1_IRAM_SIZE)
#define CONFIG_STAGE2_DRAM_BASE     (CONFIG_STAGE1_DRAM_BASE + CONFIG_STAGE1_DRAM_SIZE)
#define CONFIG_STAGE2_DRAM_SIZE     (CONFIG_MCU_SRAM_SIZE - CONFIG_STAGE1_DRAM_SIZE)
#define CONFIG_STAGE2_XIP_BASE      (MCU_FLASH_XIP_BASE + CONFIG_STAGE1_IRAM_SIZE)
#define CONFIG_STAGE2_XIP_SIZE      0x100000 // 1M flash for .stage2_text segment

// MCU: DSP SRAM Base
#define CONFIG_DSP_SRAM_BASE        (CONFIG_STAGE1_DRAM_BASE + CONFIG_MCU_SRAM_SIZE)

#define CONFIG_STAGE1_STACK         (CONFIG_STAGE1_DRAM_BASE + CONFIG_STAGE1_DRAM_SIZE - 4)
#define CONFIG_STAGE2_STACK         (CONFIG_STAGE2_DRAM_BASE + CONFIG_STAGE2_DRAM_SIZE - 4)

// ARM:
#define CONFIG_UBOOT_STAGE1_RAM_BASE    (0xa0100000)
#define CONFIG_UBOOT_STAGE1_SIZE        (64*1024)

/*
 * Clock Configuration
 */
#ifdef CONFIG_XTAL_FREQUENCE_24_576M
# define _XTAL_FREQ_ (24576000)
#elif (defined CONFIG_XTAL_FREQUENCE_12M)
# define _XTAL_FREQ_ (12000000)
#elif (defined CONFIG_XTAL_FREQUENCE_12_288M)
# define _XTAL_FREQ_ (12288000)
#elif (defined CONFIG_XTAL_FREQUENCE_6_144M)
# define _XTAL_FREQ_ (6144000)
#endif


#ifdef CONFIG_PLL_FREQUENCE_2457_6M
# define _PLL_FREQ_ (0)
#elif (defined CONFIG_PLL_FREQUENCE_1200M)
# define _PLL_FREQ_ (1200000000)
#elif (defined CONFIG_PLL_FREQUENCE_1228_8M)
# define _PLL_FREQ_ (1228800000)
#elif (defined CONFIG_PLL_FREQUENCE_786_432M)
# define _PLL_FREQ_ (786432000)
#elif (defined CONFIG_PLL_FREQUENCE_761_856M)
# define _PLL_FREQ_ (761856000)
#elif (defined CONFIG_PLL_FREQUENCE_600M)
	#if (defined CONFIG_XTAL_FREQUENCE_12M)
		# define _PLL_FREQ_ (600000000)
	#else
		# define _PLL_FREQ_ (602112000)
	#endif
#elif (defined CONFIG_PLL_FREQUENCE_408M)
	#if (defined CONFIG_XTAL_FREQUENCE_12M)
		# define _PLL_FREQ_ (408000000)
	#elif (defined CONFIG_XTAL_FREQUENCE_24_576M)
		# define _PLL_FREQ_ (409600000)
	#else
		# define _PLL_FREQ_ (405504000)
	#endif
#elif (defined CONFIG_PLL_FREQUENCE_300M)
	#if (defined CONFIG_XTAL_FREQUENCE_12M)
		# define _PLL_FREQ_ (300000000)
	#else
		# define _PLL_FREQ_ (301056000)
	#endif
#elif (defined CONFIG_PLL_FREQUENCE_201M)
	#if (defined CONFIG_XTAL_FREQUENCE_12M)
		# define _PLL_FREQ_ (201000000)
	#else
		# define _PLL_FREQ_ (202752000)
	#endif
#elif (defined CONFIG_PLL_FREQUENCE_102M)
	#if (defined CONFIG_XTAL_FREQUENCE_12M)
		# define _PLL_FREQ_ (102000000)
	#else
		# define _PLL_FREQ_ (102912000)
	#endif
#elif (defined CONFIG_PLL_FREQUENCE_90M)
	#if (defined CONFIG_XTAL_FREQUENCE_12M)
		# define _PLL_FREQ_ (90000000)
	#else
		# define _PLL_FREQ_ (90624000)
	#endif
#elif
# define _PLL_FREQ_ (1200000000)
#endif

#define CONFIG_DTO_INPUT                _PLL_FREQ_
#define CONFIG_APB2_CLK                _XTAL_FREQ_

#define CONFIG_GPIO_CLK                 150000000
#define CONFIG_WDT_SYS_CLK              _XTAL_FREQ_

#endif /* __SOC_CONFIG_H__ */
