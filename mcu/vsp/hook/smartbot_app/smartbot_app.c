/* Voice Signal Preprocess
 * Copyright (C) 2001-2019 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_hook_null.c
 *
 */


#include <stdio.h>
#include <common.h>
#include <string.h>
#include <autoconf.h>
#include <base_addr.h>
#include <board_config.h>
#include <driver/gpio.h>
#include <driver/delay.h>

#include <smartbot_uart.h>
#include <smartbot_vad.h>
#include <smartbot_led.h>
#include <smartbot_settings.h>

#include "../vsp_hook.h"
#include "../../common/vsp_plc_event.h"

#define LOG_TAG "[HOOK]"

//=================================================================================================
// Hook Event Process
int HookProcessInit(void)
{
    smartbot_uart_init();
    smartbot_led_init();
    smartbot_vad_init();
    smartbot_settings_init();
    return 0;
}

int HookEventResponse(PLC_EVENT plc_event)
{
    smartbot_uart_response(&plc_event);
    smartbot_led_response(&plc_event);
    smartbot_vad_response(&plc_event);

    return 0;
}

int HookProcessTick(void)
{
    smartbot_uart_loop();
    return 0;
}


