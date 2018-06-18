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
typedef enum {
    BOOT_DEVICE_SPINOR,
    BOOT_DEVICE_SPINAND,
    BOOT_DEVICE_UART,
    BOOT_DEVICE_RAM,
    BOOT_DEVICE_USB_HIGH,
    BOOT_DEVICE_USB_FULL,
    BOOT_DEVICE_NONE
} BOOT_DEVICE;

static BOOT_DEVICE _BootDevice(void)
{
    volatile BOOT_MODE *mode = (volatile BOOT_MODE *)MISC_REG_BOOT_MODE;

    if(mode->boot_spi == BOOT_MODE_SPI_NAND)
        return BOOT_DEVICE_SPINAND;
    else if(mode->boot_spi == BOOT_MODE_SPI_NOR_3B||\
            mode->boot_spi == BOOT_MODE_SPI_NOR_4B)
        return BOOT_DEVICE_SPINOR;
    else if(mode->boot_uart == BOOT_MODE_UART)
        return BOOT_DEVICE_UART;
    else if(mode->boot_usb == BOOT_MODE_USB_HIGH)
        return BOOT_DEVICE_USB_HIGH;
    else if(mode->boot_usb == BOOT_MODE_USB_FULL)
        return BOOT_DEVICE_USB_FULL;
    return -1;
}
#endif

void BootMain(void)
{
    // Init Board PLL and DTO
#ifdef CONFIG_MCU_BOOT_ENABLE_INIT_BOARD
    BootBoardInit();
#endif
    // Load Main Image
#ifndef CONFIG_MCU_ENABLE_JTAG_DEBUG
    switch (_BootDevice()) {
        case BOOT_DEVICE_SPINAND:
            BootLoadSpiNandImage();
            break;
        case BOOT_DEVICE_SPINOR:
            BootLoadSpiNorImage();
            break;
        default:
            break;
    }
#endif
    // BootUartInit();
    // BootUartPutString(LOG_TAG"Boot MAIN...!\n");
}
