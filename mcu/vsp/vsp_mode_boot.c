/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_mode_boot.c: VSP boot mode
 *
 */

#include <stdio.h>

#include <base_addr.h>

#include <driver/audio_out.h>
#include <driver/delay.h>
#include <driver/timer.h>
#include <driver/cpu.h>
#include <driver/pmu.h>
#include <driver/clock.h>

#include "vsp_mode.h"
#include "vsp_led_player.h"
#include "vsp_mode_boot_led.h"

#ifdef CONFIG_VSP_BOOT_MODE_PLAY_MUSIC

#include "vsp_mode_boot_wav.h"
#define MUSIC_BUFFER ((const short *)(vsp_mode_boot_wav_buffer - 0x20000000 + 48))
#define MUSIC_LENGTH ((vsp_mode_boot_wav_buffer_len - 48) / 1024 * 1024)

#else

#define MUSIC_BUFFER NULL
#define MUSIC_LENGTH 0

#endif

#define LOG_TAG "[BOOT]"

//=================================================================================================

static const VSP_LED_TASK s_boot_led_task = {
    .mode = VSP_LED_MODE_MASTER,
    .origin = 0,
    .frame_num = sizeof(vsp_mode_boot_led_buffer) / sizeof(vsp_mode_boot_led_buffer[0]) / 12,
    .pixel_num = 12,
    .frames = (void *)vsp_mode_boot_led_buffer,
};

static int _BootModeInit(VSP_MODE_TYPE prev_mode)
{
    printf(LOG_TAG"Init BOOT mode\n");
    ClockEnable(CLOCK_UDC);
    
    CpuWakeup();
    
    VspLedPlay(&s_boot_led_task);
    
    const short *music_buffer = MUSIC_BUFFER;
    const uint32_t music_length = MUSIC_LENGTH;
    AudioOutInit(AUDIO_OUT_SAMPLE_RATE_22050, AUDIO_OUT_CHANNEL_MONO, music_buffer, music_length);
#ifdef CONFIG_VSP_BOOT_MODE_PLAY_MUSIC
    AudioOutPlayBuffer(0, music_length);
#endif

#ifdef CONFIG_VSP_BOOT_MODE_CHECK_BATTERY
    // a piece of bad code
    unsigned short voltage = 0;
    PmuReadVoltage(&voltage);
    if (voltage <= 743) {  //R1:R2 = 82:20, now threshold is 7.4V
        printf(LOG_TAG"Battery Voltage = %d < 7.4V, Power Off!\n", voltage);
        PmuPowerOff();
    }
#endif
    
    return 0;
}

static void _BootModeDone(VSP_MODE_TYPE next_mode)
{
    VspLedStop();
    printf(LOG_TAG"Exit BOOT mode\n");
}

static void _BootModeTick(void)
{
    VspLedFlush();
}

//-------------------------------------------------------------------------------------------------

const VSP_MODE_INFO vsp_boot_mode_info = {
    .type = VSP_MODE_BOOT,
    .init = _BootModeInit,
    .done = _BootModeDone,
    .proc = NULL,
    .tick = _BootModeTick,
};
