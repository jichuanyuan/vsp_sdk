/* Voice Signal Preprocess
 * Copyright (C) 2001-2019 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_hook_null.c
 *
 */

#include "vsp_hook.h"
#include <driver/gpio.h>
#include <vsp_message.h>
#include <stdio.h>
#include <string.h>
#include <board_config.h>
#include <multi_button.h>

#define LOG_TAG "[HOOK]"


#ifdef CONFIG_MCU_ENABLE_MULTI_BUTTON
#endif

#define BUTTON_SWITCH_MODE 0
//=================================================================================================
// Hook Event Process
static struct Button switch_mode;

static uint8_t _ReadSwitchModeGpio(void)
{
    return GpioGetLevel(BUTTON_SWITCH_MODE);
}


int flag = 0x55;
void _ButtonSwitchModeCallback(void* btn)
{
    VSP_MSG_MCU_DSP message;
    message.header.type  = VMT_MD_SET_PARAM;
    message.header.param = 0;
    message.header.magic = 0;
    message.header.size  = sizeof(VMB_MD_SET_PARAM) / sizeof(unsigned int);
    message.set_param.param_addr = (void *)MCU_TO_DEV(&flag);
    message.set_param.param_size = sizeof(flag);

    DspPostVspMessage((unsigned int *)&message, message.header.size + 1);
}

static void multi_button_init(void)
{
    GpioSetDirection(BUTTON_SWITCH_MODE, GPIO_DIRECTION_INPUT);
    button_init(&switch_mode, _ReadSwitchModeGpio, 0);
    button_attach(&switch_mode, PRESS_UP, _ButtonSwitchModeCallback);
    button_start(&switch_mode);
}


int HookProcessInit(void) {
    multi_button_init();
    return 0;
}

int HookEventResponse(PLC_EVENT plc_event) { return 0;}

int HookProcessTick(void)
{
    button_ticks();
    return 0;
}
