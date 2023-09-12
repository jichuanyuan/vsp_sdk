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
#include <driver/audio_out.h>
#define LOG_TAG "[HOOK]"


#ifdef CONFIG_MCU_ENABLE_MULTI_BUTTON
#endif

#define BUTTON_SWITCH_MODE 0
//=================================================================================================
// Hook Event Process
void SrpLedOn(void)
{
    GpioSetLevel(5, GPIO_LEVEL_LOW);
    GpioSetLevel(6, GPIO_LEVEL_LOW);
    GpioSetLevel(7, GPIO_LEVEL_LOW);
}

void SrpLedOff(void)
{
    GpioSetLevel(5, GPIO_LEVEL_HIGH);
    GpioSetLevel(6, GPIO_LEVEL_HIGH);
    GpioSetLevel(7, GPIO_LEVEL_HIGH);
}

void SrpLedInit(void)
{
    GpioSetDirection(5, GPIO_DIRECTION_OUTPUT);
    GpioSetDirection(6, GPIO_DIRECTION_OUTPUT);
    GpioSetDirection(7, GPIO_DIRECTION_OUTPUT);
}

static struct Button switch_mode;

static uint8_t _ReadSwitchModeGpio(void)
{
    return GpioGetLevel(BUTTON_SWITCH_MODE);
}


static int flag = 0x55;
static int aout_vol = 1;
void _ButtonSwitchModeCallback(void* btn)
{
    VSP_MSG_MCU_DSP message;
    message.header.type  = VMT_MD_SET_PARAM;
    message.header.param = 0;
    message.header.magic = 0;
    message.header.size  = sizeof(VMB_MD_SET_PARAM) / sizeof(unsigned int);
    message.set_param.param_addr = (void *)MCU_TO_DEV(&flag);
    message.set_param.param_size = sizeof(flag);
    if(aout_vol) {
        printf("no algorithm\n");
        // AudioOutSetVolume(AUDIO_OUT_ROUTE_BUFFER, 0);
        SrpLedOff();
    } else {
        printf("srp algorithm\n");
        SrpLedOn();
        // AudioOutSetVolume(AUDIO_OUT_ROUTE_BUFFER, 0);
    }
    aout_vol ^= 1;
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
    SrpLedInit();
    SrpLedOn();
    return 0;
}

int HookEventResponse(PLC_EVENT plc_event) { return 0;}

int HookProcessTick(void)
{
    button_ticks();
    return 0;
}
