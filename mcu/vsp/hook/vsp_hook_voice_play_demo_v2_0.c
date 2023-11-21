/* Voice Signal Preprocess
 * Copyright (C) 2001-2021 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_hook_8008c+bk3266_conference_v1_0.c
 *
 */

#include <stdio.h>
#include <string.h>

#include <autoconf.h>
#include <vsp_message.h>
#include <vsp_context.h>
#include <vsp_ext.h>
#include "../common/vsp_vpa.h"

#include <driver/misc.h>
#include <driver/irr.h>

#include "../vsp_buffer.h"
#include "../common/vsp_plc_event.h"
#include "../common/vsp_voice_player.h"
#include "vsp_hook.h"

#include <board_config.h>

#include <driver/audio_out.h>
#include <driver/dsp.h>
#include <driver/delay.h>
#include <driver/spi_flash.h>
#include <driver/gpio.h>
#include <driver/irr.h>
#include <driver/clock.h>
#include <driver/uart.h>
#include <driver/uart_message.h>
#include <driver/imageinfo.h>
#include <driver/oem.h>
#include <driver/irq.h>
#include <driver/timer.h>
#include <driver/watchdog.h>
#include <driver/usb_gadget.h>
#include <driver/uac2_core.h>

#include "../common/vsp_agc.h"

#define LOG_TAG "[HOOK]"

#ifdef CONFIG_VSP_ENABLE_WAV_VOICE_PLAYER
#include "./tts/wozai_wav_8k.h"
// #include "./tts/wozai_wav_16k.h"
// #include "./tts/wozai_wav_32k.h"
// #include "./tts/wozai_wav_48k.h"
#endif

#ifdef CONFIG_VSP_ENABLE_MP3_VOICE_PLAYER
#include "./tts/wozai_mp3_8k.h"
// #include "./tts/wozai_mp3_16k.h"
// #include "./tts/wozai_mp3_32k.h"
#endif

#define GPIO_BUTTON 0

int HookEventResponse(PLC_EVENT plc_event)
{
    // 按键消抖
    if (GpioGetLevel(GPIO_BUTTON) == GPIO_LEVEL_LOW)
    {
        mdelay(50);
        if (GpioGetLevel(GPIO_BUTTON) == GPIO_LEVEL_LOW)
        {
#ifdef CONFIG_VSP_ENABLE_WAV_VOICE_PLAYER
        VspVoicePlayerPlay((const short *)((unsigned int)wozai_8k_wav - 0x40000000), wozai_8k_wav_len, 1); 
        // VspVoicePlayerPlay((const short *)((unsigned int)wozai_16k_wav - 0x40000000), wozai_16k_wav_len, 1); 
        // VspVoicePlayerPlay((const short *)((unsigned int)wozai_32k_wav - 0x40000000), wozai_32k_wav_len, 1); 
        // VspVoicePlayerPlay((const short *)((unsigned int)wozai_48k_wav - 0x40000000), wozai_48k_wav_len, 1);          
#endif
#ifdef CONFIG_VSP_ENABLE_MP3_VOICE_PLAYER
        VspVoicePlayerPlay((const short *)((unsigned int)wozai_8k_mp3 - 0x40000000), wozai_8k_mp3_len, 2);
        // VspVoicePlayerPlay((const short *)((unsigned int)wozai_16k_mp3 - 0x40000000), wozai_16k_mp3_len, 2); 
        // VspVoicePlayerPlay((const short *)((unsigned int)wozai_32k_mp3 - 0x40000000), wozai_32k_mp3_len, 2);  
#endif
        mdelay(1000);//防止按键多次触发
        }
    }
    return 0;
}

int HookProcessInit(void)
{
    printf("vsp_hook_voice_play_demo_v2_0 Init\n");
    GpioSetDirection(GPIO_BUTTON, GPIO_DIRECTION_INPUT);
    return 0;
}

int HookProcessTick(void)
{
#ifdef CONFIG_VSP_ENABLE_WAV_VOICE_PLAYER    
    VspVoicePlayerTick(NULL);
#endif
    return 0;
}
