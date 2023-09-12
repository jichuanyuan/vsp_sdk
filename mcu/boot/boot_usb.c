/* Voice Signal Preprocess
 * Copyright (C) 2001-2019 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * boot_uart.c: UART Driver in BOOT
 *
 */

#include <autoconf.h>
#include <base_addr.h>
#include <board_config.h>
#include <common.h>
#include <misc_regs.h>
#include <driver/irq.h>
#include <driver/delay.h>
#include <driver/usb_gadget.h>
#include <driver/udc.h>
#include <driver/usbboot.h>

#include "boot.h"

#define CONFIG_TOTAL_SRAM_SIZE 0x180000
#define CONFIG_BOOT_TOOL_USBSLAVE_BUFF_SIZE  4096

static unsigned int uint32_divmodsi4(unsigned int num, unsigned int den, int modwanted)
{
        unsigned int bit = 1;
        unsigned int res = 0;

        while (den < num && bit && !(den & (1L<<31))) {
                den <<= 1;
                bit <<= 1;
        }

        while (bit) {
                if (num >= den) {
                        num -= den;
                        res |= bit;
                }
                bit >>= 1;
                den >>= 1;
        }

        if (modwanted)
                return num;

        return res;
}

unsigned int uint32_div(unsigned int dividend, unsigned int divisor)
{
        return uint32_divmodsi4(dividend, divisor, 0);
}

unsigned int uint32_mod(unsigned int dividend, unsigned int divisor)
{
        return uint32_divmodsi4(dividend, divisor, 1);
}

void spl_usbslave_init(void)
{
    unsigned int in_buf, out_buf;

    gx_irq_init();
    DelayInit();
    UdcInit(UDC_SPEED_HIGH);
    UsbslaveDownloaderInit();

    /* 注意： 这里配置的 buff 是 Sram 的最后的 CONFIG_BOOT_TOOL_USBSLAVE_BUFF_SIZE * 2 个字节的内存 */
    in_buf  = CONFIG_STAGE1_DRAM_BASE + CONFIG_TOTAL_SRAM_SIZE - (CONFIG_BOOT_TOOL_USBSLAVE_BUFF_SIZE * 2);
    out_buf = CONFIG_STAGE1_DRAM_BASE + CONFIG_TOTAL_SRAM_SIZE - CONFIG_BOOT_TOOL_USBSLAVE_BUFF_SIZE;
    usbslave_fsg_init(CONFIG_BOOT_TOOL_USBSLAVE_BUFF_SIZE, (void *)in_buf, CONFIG_BOOT_TOOL_USBSLAVE_BUFF_SIZE, (void *)out_buf);
}

void spl_usbslave_exit(void)
{
    usbslave_fsg_destroy();
    gx_disable_all_interrupt();
}

int spl_usbslave_load_image(void)
{
    usbslave_fsg_start(1, 0); // 这里是一个循环, 只有在准备好启动 stage2 时才会退出
    spl_usbslave_exit();

    return 0;
}

int BootLoadUsbImage(void)
{
    char boot_mode_select;

    spl_usbslave_init();

    while (usbslave_write((unsigned char *)"GET", 3) < 0);
    usbslave_read((unsigned char *)&boot_mode_select, 1);

    if (boot_mode_select == 'U')
        return spl_usbslave_load_image();
    else
        return -1;


    return 0;
}
