/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED
 *
 * boot.h: Definition of base function
 *
 */

#ifndef __BOOT_H__
#define __BOOT_H__

/* SPL board init */
void spl_board_init(void);

typedef enum {
    BOOT_DEVICE_UART,
    BOOT_DEVICE_RAM,
    BOOT_DEVICE_NOR,
    BOOT_DEVICE_MMC,
    BOOT_DEVICE_SPINAND,
    BOOT_DEVICE_USB_HIGH,
    BOOT_DEVICE_USB_FULL,
    BOOT_DEVICE_NONE
} BOOT_DEVICE;

BOOT_DEVICE spl_boot_device(void);

/* UART SPL functions */
int spl_uart_load_image(void);

/* RAM SPL functions */
int spl_ram_load_image(void);

/* NOR SPL functions */
int spl_nor_load_image(void);

/* MMC SPL functions */
int spl_mmc_load_image(void);

/* NAND SPL functions */
int spl_spinand_load_image(void);

#endif  /* __BOOT_H__ */
