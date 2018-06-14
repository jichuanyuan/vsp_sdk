/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_scpu_loader.c: vsp scpu loader
 *
 */

#include <stdio.h>
#include <common.h>

#include <driver/spi_flash.h>
#include <cpu_regs.h>
#include <base_addr.h>

#if !defined(CONFIG_MCU_SCPU_OFFSET)
#error you must define CONFIG_MCU_SCPU_OFFSET
#endif
#define FW_STAGE1_ADDR (CONFIG_MCU_SCPU_OFFSET+4)
#define FW_STAGE1_SIZE (0x8000-4)

#define SRAM_ADDR 0x40000000

typedef void (*func_t)(void);

void VspWaitArmPoweroff(void)
{
    volatile A7_ENABLE *a7_enable = (volatile A7_ENABLE *)(MCU_REG_BASE_CONFIG + REG_OFFSET_A7_ENABLE);

    printf("wait a7 power off!\n");
    while(a7_enable->bits.a7_enable != 0)
        continue;
    printf("a7 power off!\n");
}

void VspLoadScpu(void)
{
    int ret;
    unsigned int start_addr = 0;
    func_t enter_stage1;

    if (SpiFlashInit(NULL, 0) != 0) {
        printf("spi flash init error.\n");
        goto out;
    }

    ret = SpiFlashRead(FW_STAGE1_ADDR, (unsigned char *)SRAM_ADDR, FW_STAGE1_SIZE);
    if (ret < 0) {
        printf("read stage1 error!\n");
        goto out;
    }

    writel(CONFIG_MCU_SCPU_OFFSET, MCU_REG_BASE_CONFIG + REG_OFFSET_COMMON_REG_DATA30);

    start_addr = le32_to_cpu(readl(SRAM_ADDR));
    enter_stage1 = (func_t)start_addr;
    (*enter_stage1)();

out:
    while(1);
}
