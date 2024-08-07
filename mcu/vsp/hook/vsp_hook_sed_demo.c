/* Voice Signal Preprocess
 * Copyright (C) 2001-2019 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_hook_null.c
 *
 */

#include <stdio.h>
#include <driver/misc.h>

#include "vsp_hook.h"

#define LOG_TAG "[HOOK]"

# define UAC_LED_PORT_R             5
# define UAC_LED_PORT_G             6
# define UAC_LED_PORT_B             7
# define CONFIG_LED_BRIGHT_LEVEL    0   /* 0:低电平亮, 1:高电平亮 */

//=================================================================================================
// Hook Event Process
int HookProcessInit(void)
{
    LedInit();
    return 0;
}

int HookEventResponse(PLC_EVENT plc_event)
{
    LED_PIXEL p;
    int probOut = plc_event.event_id;
    if (probOut < 100 || probOut > 200) return 0;
    printf ("probOut: %d\n", probOut-100);
    p.bits.r = (probOut > 150) ? (probOut-150)*5 : 0;
    p.bits.g = (probOut > 150) ? (probOut-150)*5 : 0;
    p.bits.b = (probOut > 150) ? (probOut-150)*5 : 0;
    LedSetPixel(0, p);
    return 0;
}

int HookProcessTick(void)
{
    return 0;
}

