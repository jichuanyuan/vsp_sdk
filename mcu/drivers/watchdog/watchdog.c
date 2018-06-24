/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * watchdog.c: watchdog driver
 *
 */
#include <base_addr.h>
#include <driver/watchdog.h>
#include <board_config.h>

#define rWDT_CTRL  (*(volatile unsigned int *)(MCU_REG_BASE_WDT))
#define rWDT_MATCH  (*(volatile unsigned int *)(MCU_REG_BASE_WDT + 0x04))
#define rWDT_COUNT  (*(volatile unsigned int *)(MCU_REG_BASE_WDT + 0x08))
#define rWDT_WSR  (*(volatile unsigned int *)(MCU_REG_BASE_WDT + 0x0C))

#define ENABLE_WDT   (1 << 0)
#define ENABLE_ASSERT_RESET (1 << 1)

#define DISABLE_WDT   (0)
#define DISABLE_ASSERT_RESET (0 << 1)

#define WDT_ENABLE_MASK  0x3

static void _WatchdogStart(void)
{
    rWDT_CTRL |= (ENABLE_ASSERT_RESET | ENABLE_WDT);
}

static void _WatchdogStop(void)
{
    rWDT_CTRL &= ~WDT_ENABLE_MASK;
}

static void _WatchdogSetTimeout(int ms)
{
    rWDT_MATCH &= 0xFFFF0000;
    rWDT_MATCH |= (0x10000 - ms);
}

void WatchdogPing(void)
{
    unsigned int val;

    val = (rWDT_WSR & 0xFFFF0000);
    rWDT_WSR = (0x5555 | val);
    rWDT_WSR = (0xAAAA | val);
}

void WatchdogInit(int timeout_ms)
{
    _WatchdogStop();
    rWDT_MATCH = 0;
    rWDT_MATCH |= ((CONFIG_WDT_SYS_CLK / 1000 - 1) << 16);
    _WatchdogSetTimeout(timeout_ms);
    _WatchdogStart();
}

void WatchdogDone(void)
{
    _WatchdogStop();
}
