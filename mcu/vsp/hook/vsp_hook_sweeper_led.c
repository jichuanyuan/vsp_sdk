/* Voice Signal Preprocess
 * Copyright (C) 2001-2019 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_hook_null.c
 *
 */

#include "vsp_hook.h"
#include <driver/gpio.h>
#include <driver/delay.h>
#define LOG_TAG "[HOOK]"


//=================================================================================================
// Hook Event Process

int SweeperLedInit(void)
{
    GpioSetDirection(15, GPIO_DIRECTION_OUTPUT);
    GpioSetLevel(15, GPIO_LEVEL_HIGH);
    return 0;
}


int SweeperLedProcess(void)
{
    GpioSetLevel(15, GPIO_LEVEL_LOW);
    mdelay(300);
    GpioSetLevel(15, GPIO_LEVEL_HIGH);
    return 0;
}

int HookProcessInit(void) { 
    SweeperLedInit();
    return 0;
}

int HookEventResponse(PLC_EVENT plc_event) { 
    int kws = plc_event.event_id;

    if(kws < 100)
        return 0;

    printf("activtion kv:%d \n",kws);
    SweeperLedProcess();
    return 0;
}

int HookProcessTick(void) { return 0;}

