/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_plc_event.c:
 */

#include <autoconf.h>

#include <stdio.h>
#include <string.h>
#include <base_addr.h>

#include <board_config.h>

#include <driver/audio_out.h>
#include <driver/dsp.h>
#include <driver/delay.h>
#include <driver/spi_flash.h>
#include <driver/misc.h>
#include <driver/gpio.h>
#include <driver/irr.h>
#include <driver/clock.h>
#include <driver/uart.h>
#include "vsp_mode.h"
#include "vsp_buffer.h"
#include "vsp_plc_event.h"

#define LOG_TAG "[PLC_EVENT]"

//=================================================================================================
#ifdef CONFIG_VSP_PLC_MODE_ENABLE_VOICE_BROADCAST

#define SPI_FLASH_BUFFER_SIZE (1024)
static char s_spi_flash_buffer[SPI_FLASH_BUFFER_SIZE+256] __attribute__((aligned(8)));

//=================================================================================================
// Read from flash, to prepare for event response
static unsigned char s_wav_buff[CONFIG_VSP_PLC_WAV_FRAME_SIZE * 2] __attribute__((aligned(8))); // Need 8 bytes aligned

static struct {
    unsigned int   refresh_flag;
    unsigned int   total_frames;
    unsigned int   play_frame_index;
    unsigned int   play_wav_addr;
    unsigned int   wav_offset; // The wav offset address in flash, the base address is CONFIG_VSP_PLC_LOAD_EVENT_CONFIG_FROM
} s_plc_event_play_wav = {.play_wav_addr = (unsigned int)s_wav_buff};

typedef struct {
    unsigned char  event_id;    // Defined in plc_json
    unsigned       reserved:24; // Reserver for future
    unsigned int   wav_offset;  // The wav offset address in flash, the base address is CONFIG_VSP_PLC_LOAD_EVENT_CONFIG_FROM
    unsigned int   wav_size;
} PLC_EVENT_INFO;

static struct {
    PLC_EVENT_INFO event_info[CONFIG_VSP_PLC_EVENT_CONFIG_NUM];
    unsigned char  event_id;
} s_plc_event = {.event_id = 0};

#else

static struct {
    unsigned char  event_id;
} s_plc_event = {.event_id = 0};

#endif

//=================================================================================================
#ifdef CONFIG_VSP_PLC_MODE_ENABLE_VOICE_BROADCAST
static int _PlcEventLoadConfig(void)
{
    printf("_PlcEventLoadConfig\n");
    ssize_t offset = CONFIG_VSP_PLC_LOAD_EVENT_CONFIG_FROM;
    if (SpiFlashInit(s_spi_flash_buffer, SPI_FLASH_BUFFER_SIZE) != 0) {
        printf(LOG_TAG"Flash init error!\n");
        return -1;
    }

    int ret = 0;
    ret = SpiFlashRead(offset, (unsigned char *)(s_plc_event.event_info), CONFIG_VSP_PLC_EVENT_CONFIG_NUM * sizeof(PLC_EVENT_INFO));

    return 0;
}

static int _PlcEventLoadWav(unsigned int wav_offset, void* wav_addr)
{
    ssize_t offset = CONFIG_VSP_PLC_LOAD_EVENT_CONFIG_FROM;
    if (SpiFlashInit(s_spi_flash_buffer, SPI_FLASH_BUFFER_SIZE) != 0) {
        printf(LOG_TAG"Flash init error!\n");
        return -1;
    }

    int ret = 0;
    ret = SpiFlashRead(offset + wav_offset, (unsigned char *)wav_addr, CONFIG_VSP_PLC_WAV_FRAME_SIZE);

    return 0;
}

static int _PlcEventPlayWavByFrameInit(int wav_offset, unsigned  int wav_size)
{
    s_plc_event_play_wav.total_frames     = wav_size / CONFIG_VSP_PLC_WAV_FRAME_SIZE;
    s_plc_event_play_wav.wav_offset       = wav_offset;
    s_plc_event_play_wav.play_frame_index = 0;
    s_plc_event_play_wav.refresh_flag     = 1;

    return 0;
}

static int _PlcEventPlayWavByFrame(void)
{
    if (!s_plc_event_play_wav.refresh_flag) return 0;
    s_plc_event_play_wav.refresh_flag = 0;

    unsigned int play_buffer_offset = 0;
    if (s_plc_event_play_wav.play_frame_index % 2 == 0) {
        play_buffer_offset = 0;
    } else {
        play_buffer_offset = CONFIG_VSP_PLC_WAV_FRAME_SIZE;
    }
    void *play_buffer       = (void *)((unsigned int)s_wav_buff + play_buffer_offset);
    unsigned int wav_offset = s_plc_event_play_wav.wav_offset + s_plc_event_play_wav.play_frame_index * CONFIG_VSP_PLC_WAV_FRAME_SIZE;
    s_plc_event_play_wav.play_frame_index += 1;

    _PlcEventLoadWav(wav_offset, play_buffer);
    AudioOutPlay(AUDIO_OUT_ROUTE_BUFFER, (short *)play_buffer_offset, (CONFIG_VSP_PLC_WAV_FRAME_SIZE / 1024 * 1024));

    return 0;
}

static int _PlcEventAudioOutCallback(unsigned int sdc_addr, void *priv)
{
    if (s_plc_event_play_wav.play_frame_index < s_plc_event_play_wav.total_frames) {
        s_plc_event_play_wav.refresh_flag = 1;
    }

    return 0;
}

static int _PlcEventProcWav(int wav_offset, unsigned int wav_size)
{
    if (!wav_size) return 0;

    AUDIO_OUT_BUFFER_CONFIG buffer_config = {
        .sample_rate = AUDIO_OUT_SAMPLE_RATE_16000,
        .channel_type = AUDIO_OUT_CHANNEL_MONO,
        .buffer_addr = (const short *)MCU_TO_DEV(s_plc_event_play_wav.play_wav_addr),
        .buffer_size = CONFIG_VSP_PLC_WAV_FRAME_SIZE * 2 / 1024 * 1024,
        .play_callback = _PlcEventAudioOutCallback
    };
    AudioOutInit(NULL, &buffer_config);
    AudioOutSetVolume(AUDIO_OUT_ROUTE_BUFFER, 128);

    _PlcEventPlayWavByFrameInit(wav_offset, wav_size);
    _PlcEventPlayWavByFrame();

    return 0;
}
#endif

static int _PlcEventProcVoiceBroadcast(unsigned char event_id)
{
#ifdef CONFIG_VSP_PLC_MODE_ENABLE_VOICE_BROADCAST
    for (int i = 0; i < CONFIG_VSP_PLC_EVENT_CONFIG_NUM; i++) {
        if (s_plc_event.event_info[i].event_id == event_id) {
            _PlcEventProcWav(s_plc_event.event_info[i].wav_offset, s_plc_event.event_info[i].wav_size);
            break;
        }
    }
#endif
    return 0;
}

static int _PlcEventProcLed(unsigned char event_id)
{
#ifdef CONFIG_VSP_PLC_MODE_ENABLE_LED_RESPONSE
    BoardProcessLed(event_id);
#endif
    return 0;
}

static int _PlcEventProcUart(unsigned char event_id)
{
#ifdef CONFIG_VSP_PLC_MODE_ENABLE_UART_RESPONSE
    BoardProcessUart(event_id);
#endif
    return 0;
}

static int _PlcEventProcIrr(unsigned char event_id)
{
#ifdef CONFIG_VSP_PLC_MODE_ENABLE_IRR_RESPONSE
    BoardProcessIrr(event_id);
#endif
    return 0;
}

static int _PlcEventResponse(unsigned char event_id)
{
    if (event_id == 0) return 0;

    _PlcEventProcVoiceBroadcast(event_id);
    _PlcEventProcLed(event_id);
    _PlcEventProcUart(event_id);
    _PlcEventProcIrr(event_id);

    s_plc_event.event_id = 0;
    return 0;
}

//=================================================================================================

int VspTriggerPlcEvent(unsigned char event_id)
{
    if (event_id > 99)
        printf(LOG_TAG"event_id = %d\n", event_id);
    s_plc_event.event_id = event_id;
    return 0;
}

int VspCaptureBoradEvent(void)
{
#ifdef CONFIG_VSP_PLC_MODE_ENABLE_VOICE_BROADCAST_FROM_HOST
    int event_id = BoardProcessGetHostEventId();
    if (event_id != 0) s_plc_event.event_id = event_id;
#endif
    return 0;
}

int VspInitializePlcEvent(void)
{
#if ((defined CONFIG_VSP_PLC_MODE_ENABLE_IRR_RESPONSE) || (defined CONFIG_VSP_PLC_MODE_ENABLE_LED_RESPONSE) \
        || (defined CONFIG_VSP_PLC_MODE_ENABLE_UART_RESPONSE))
    BoardProcessInit();
#endif

#ifdef CONFIG_VSP_PLC_MODE_ENABLE_VOICE_BROADCAST
    _PlcEventLoadConfig();
#endif

    return 0;
}

void VspPlcEventTick(void)
{
#ifdef CONFIG_VSP_PLC_MODE_ENABLE_VOICE_BROADCAST
    // Play audio by frame
    _PlcEventPlayWavByFrame();
#endif

#ifdef CONFIG_VSP_PLC_MODE_ENABLE_UART_RESPONSE
    BoardProcessTick();
#endif

#ifdef CONFIG_VSP_PLC_MODE_ENABLE_VOICE_BROADCAST_FROM_HOST
    VspCaptureBoradEvent();
#endif

    _PlcEventResponse(s_plc_event.event_id);
}

