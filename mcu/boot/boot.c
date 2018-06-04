/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED
 *
 * boot.c: VSP Boot Main Function
 *
 */

#include <autoconf.h>
#include <common.h>
#include <misc_regs.h>

#include "boot.h"

#ifndef CONFIG_MCU_ENABLE_JTAG_DEBUG
static int spl_load_image(unsigned int boot_device)
{
	switch (boot_device) {
#ifdef CONFIG_GX8010NRE
	case BOOT_DEVICE_SPINAND:
		return spl_spinand_load_image();
	case BOOT_DEVICE_NOR:
		return spl_nor_load_image();
#elif defined(CONFIG_MCU_SPL_NOR_SUPPORT)
	case BOOT_DEVICE_NOR:
		return spl_nor_load_image();
#elif defined(CONFIG_MCU_SPL_SPINAND_SUPPORT)
	case BOOT_DEVICE_SPINAND:
		return spl_spinand_load_image();
#endif
#ifdef CONFIG_MCU_SPL_RAM_SUPPORT
	case BOOT_DEVICE_RAM:
		return spl_ram_load_image();
#endif
	default:
		return -1;
	}
	return -1;
}
#endif

void spl_board_init_r(void)
{
#ifdef CONFIG_MCU_BOOT_ENABLE_BOARD_INIT
	spl_board_init();
#endif
#ifndef CONFIG_MCU_ENABLE_JTAG_DEBUG
	spl_load_image(spl_boot_device());
#endif
}
