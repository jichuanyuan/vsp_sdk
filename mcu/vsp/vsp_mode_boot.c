/* Voice Signal Preprocess
 * Copyright (C) 2001-2019 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_mode_boot.c: VSP boot mode
 *
 */

#include <stdio.h>
#include <string.h>

#include <base_addr.h>
#include <board_config.h>

#include <driver/audio_out.h>
#include <driver/delay.h>
#include <driver/timer.h>
#include <driver/cpu.h>
#include <driver/pmu.h>
#include <driver/clock.h>

#include "common/vsp_led_player.h"

#include "vsp_mode.h"
#include "vsp_mode_boot_led.h"

#ifdef CONFIG_VSP_BOOT_LOAD_BOOT_MUSIC_FROM_SRAM

#include "vsp_mode_boot_wav.h"
#define MUSIC_BUFFER ((const short *)vsp_mode_boot_wav_buffer)

#else

#define MUSIC_BUFFER NULL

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

typedef struct
{
    unsigned int riff_id;
    unsigned int riff_size;
    unsigned int riff_format;
} RIFF_HEADER;

typedef struct
{
    unsigned int    format_id;
    unsigned int    format_size;
    unsigned short  format_tag;
    unsigned short  channels;
    unsigned int    sample_rate;
    unsigned int    bytes_rate;
    unsigned short  block_align;
    unsigned short  bits;
} WAVE_FORMAT;

typedef struct
{
    unsigned int data_tag;
    unsigned int data_size;
} WAVE_DATA_INFO;

typedef struct
{
    RIFF_HEADER riff_header;
    WAVE_FORMAT wave_format;
    WAVE_DATA_INFO data_info;
} WAVE_HEADER;

static int _BootLoadGetBootMusicInfo(const unsigned char *music_buffer, unsigned int *music_length, unsigned int *sample_rate, unsigned short *channel_type)
{
    WAVE_HEADER wave_header;

    if (NULL == music_buffer) return -1;
    memcpy((void *)&wave_header, (void *)music_buffer, sizeof(WAVE_HEADER));

#ifdef CONFIG_MCU_ENABLE_DEBUG
    printf ("riff_id    :0x%x\n", wave_header.riff_header.riff_id);
    printf ("riff_size  :%d\n",   wave_header.riff_header.riff_size);
    printf ("format_id  :0x%x\n", wave_header.wave_format.format_id);
    printf ("format_size:0x%x\n", wave_header.wave_format.format_size);
    printf ("format_tag :0x%x\n", wave_header.wave_format.format_tag);
    printf ("channels   :0x%x\n", wave_header.wave_format.channels);
    printf ("sample_rate:%d\n",   wave_header.wave_format.sample_rate);
    printf ("bytes_rate :0x%x\n", wave_header.wave_format.bytes_rate);
    printf ("block_align:0x%x\n", wave_header.wave_format.block_align);
    printf ("bits       :0x%x\n", wave_header.wave_format.bits);
    printf ("data_tag   :0x%x\n", wave_header.data_info.data_tag);
    printf ("data_size  :%d\n",   wave_header.data_info.data_size);
#endif

    if (wave_header.riff_header.riff_id != 0x46464952) return -1; // RIFF
    if (wave_header.wave_format.bits    != 0x10)       return -1; // 16bit
    if (wave_header.data_info.data_tag  != 0x61746164) return -1; // data
    if (wave_header.data_info.data_size  > 524288)     return -1; // size > 512K

    unsigned int wav_sample_rate = wave_header.wave_format.sample_rate;
    if (8000 == wav_sample_rate)       *sample_rate = AUDIO_OUT_SAMPLE_RATE_8000;
    else if (11025 == wav_sample_rate) *sample_rate = AUDIO_OUT_SAMPLE_RATE_11025;
    else if (16000 == wav_sample_rate) *sample_rate = AUDIO_OUT_SAMPLE_RATE_16000;
    else if (22050 == wav_sample_rate) *sample_rate = AUDIO_OUT_SAMPLE_RATE_22050;
    else if (24000 == wav_sample_rate) *sample_rate = AUDIO_OUT_SAMPLE_RATE_24000;
    else if (32000 == wav_sample_rate) *sample_rate = AUDIO_OUT_SAMPLE_RATE_32000;
    else if (44100 == wav_sample_rate) *sample_rate = AUDIO_OUT_SAMPLE_RATE_44100;
    else if (48000 == wav_sample_rate) *sample_rate = AUDIO_OUT_SAMPLE_RATE_48000;
    else {
        printf (LOG_TAG"Don't support this sample_rate:%d\n", wav_sample_rate);
        return -1;
    }
    *music_length = wave_header.data_info.data_size / 1024 * 1024;
    *channel_type = wave_header.wave_format.channels <= 1 ? AUDIO_OUT_CHANNEL_MONO : AUDIO_OUT_CHANNEL_STEREO;

    return 0;
}

static int _BootModeInit(VSP_MODE_TYPE prev_mode)
{
    printf(LOG_TAG"Init BOOT mode\n");
    ClockEnable(CLOCK_UDC);

    CpuWakeup();

    VspLedPlay(&s_boot_led_task);

#if defined (CONFIG_VSP_BOOT_LOAD_BOOT_MUSIC_FROM_FLASH) || defined (CONFIG_VSP_BOOT_LOAD_BOOT_MUSIC_FROM_NOR_FLASH)
    const unsigned char *music_buffer = (unsigned char *)CONFIG_DSP_SRAM_BASE;
#else
    const unsigned char *music_buffer = (unsigned char *)MUSIC_BUFFER;
#endif
    unsigned int music_length   = 0;
    unsigned int sample_rate    = 0;
    unsigned short channel_type = 0;
    AUDIO_OUT_BUFFER_CONFIG buffer_config = {
        .sample_rate  = AUDIO_OUT_SAMPLE_RATE_22050,
        .channel_type = AUDIO_OUT_CHANNEL_MONO,
        .buffer_addr  = (const short *)music_buffer,
        .buffer_size  = music_length
    };
    if (0 == _BootLoadGetBootMusicInfo(music_buffer, &music_length, &sample_rate, &channel_type)) {
        music_buffer = MCU_TO_DEV(music_buffer + 48);
        buffer_config.sample_rate  = sample_rate;
        buffer_config.channel_type = (AUDIO_OUT_CHANNEL_TYPE)channel_type;
        buffer_config.buffer_addr  = (const short *)music_buffer;
        buffer_config.buffer_size  = music_length;
        AudioOutInit(NULL, &buffer_config);
        AudioOutPlay(AUDIO_OUT_ROUTE_BUFFER, 0, music_length);
    } else {
        AudioOutInit(NULL, &buffer_config);
        printf ("Don't Need Play Boot Music\n");
    }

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
