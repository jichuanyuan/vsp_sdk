/* Voice Signal Preprocess
 * Copyright (C) 2001-2023 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_hook_ir_communication.c
 *
 */
#define LOG_TAG "[HOOK]"

#include <common.h>
#include <driver/device.h>
#include <driver/delay.h>
#include <driver/clock.h>
#include <driver/padmux.h>
#include <driver/timer.h>
#include <driver/irq.h>
#include <driver/gpio.h>

#include "vsp_hook.h"
#include "../common/irc/vsp_ir_gpio.h"

#define TEST_IR_GPIO_PIN_NUM    CONFIG_VSP_IR_GPIO_PIN_NUM

struct ir_raw_event_ctrl g_test_rc_raw = {0};
static IR_GPIO_T g_test_ir_gpio_dev = {0};
static uint8_t g_test_ir_gpio_init_flag = 0;


void test_ir_gpio_keydown(struct rc_dev *dev, enum rc_proto protocol, u64 scancode, u8 toggle)
{
    printf("data_bit:0x%x,protocol:0x%x,scancode:%d,toggle:%d\n", dev->raw->nec.bits, protocol, scancode, toggle);
}

void test_ir_gpio_repeat(struct rc_dev *dev)
{
    printf("repeat.\n");
}

static int test_ir_gpio_init(IR_GPIO_T *ir_gpio_dev)
{
    int ret = 0;
    IR_GPIO_INIT_CFG_T cfg = {0};

    ret = PadMuxSetFunction(TEST_IR_GPIO_PIN_NUM, 4);

    ir_gpio_dev->irc_dev.raw = &g_test_rc_raw;
    cfg.gpio_num = TEST_IR_GPIO_PIN_NUM;
    cfg.keydown = test_ir_gpio_keydown;
    cfg.repeat = test_ir_gpio_repeat;
    ir_gpio_init(ir_gpio_dev, &cfg);

    return ret;
}

//=================================================================================================
// Hook Event Process
int HookProcessInit(void)
{
    if (g_test_ir_gpio_init_flag == 0) {
        if (test_ir_gpio_init(&g_test_ir_gpio_dev) == 1) {
            g_test_ir_gpio_init_flag = 1;
        }
    }

    return 0;
}

int HookEventResponse(PLC_EVENT plc_event) { return 0;}

int HookProcessTick(void)
{
    if (g_test_ir_gpio_init_flag == 0)
        return 0;

    ir_gpio_recv_nec_tick(&g_test_ir_gpio_dev, 100000);

    return 0;
}
