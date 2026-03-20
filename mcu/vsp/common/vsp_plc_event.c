/* Voice Signal Preprocess
 * Copyright (C) 2001-2024 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_plc_event.c:
 */

#include <autoconf.h>

#include <stdio.h>
#include <string.h>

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

#include "vsp_voice_player.h"
#include "vsp_queue.h"
#include "vsp_plc_event.h"

#include <vsp_context.h>

#include "../hook/vsp_hook.h"
#include "vsp_i2sin_slave_player.h"
#define LOG_TAG "[PLC_EVENT]"

//=================================================================================================


#define VSP_PLC_MISC_QUEUE_LEN 16
static unsigned char s_plc_misc_event_queue_buffer[VSP_PLC_MISC_QUEUE_LEN * sizeof(PLC_EVENT)] = {0};
VSP_QUEUE s_plc_misc_event_queue;

#ifdef CONFIG_VSP_HAS_TTS_PLAYER
static unsigned int flash_addr = CONFIG_TTS_BIN_ADDRESS_IN_FLASH;
typedef struct {
    int             kws_id;
    int             tts_num;
    unsigned int    offset;
    unsigned int    length;
} TTS_INFO;

typedef struct {
    int list_num;
    TTS_INFO *tts_info;
} TTS_LIST_INFO;


static TTS_LIST_INFO g_tts_list_info;

static int GenerateRandomNumber(int start, int end)
{
    int random_num = (get_time_ms() % (end - start + 1)) + start;

    return random_num;
}

int ReadTTSResouceInfo(int kws_id, unsigned char **play_addr, unsigned int *play_len)
{
    for (int i = 0; i < g_tts_list_info.list_num; i++) {
        if (g_tts_list_info.tts_info[i].kws_id == kws_id) {
            int random = 0;
            if (g_tts_list_info.tts_info[i].tts_num != 1) {
                random = GenerateRandomNumber(0, g_tts_list_info.tts_info[i].tts_num - 1);
            }

            *play_addr = (unsigned char *)(flash_addr + g_tts_list_info.tts_info[i + random].offset);
            *play_len  = g_tts_list_info.tts_info[i + random].length;

            return 0;
        }
    }
    return -1;
}

static int ReadTTSInfoFromFlash(void)
{
#ifdef CONFIG_MCU_ENABLE_XIP
    g_tts_list_info.list_num = *(int*)(MCU_FLASH_XIP_BASE + flash_addr);
    g_tts_list_info.tts_info = (TTS_INFO*)(MCU_FLASH_XIP_BASE + flash_addr + sizeof(int));
#else
#define CONFIG_TTS_INFO_MAX_NUM 50
    static char tts_info_buffer[sizeof(TTS_INFO) * CONFIG_TTS_INFO_MAX_NUM];

    SpiFlashRead(flash_addr, &g_tts_list_info.list_num, sizeof(g_tts_list_info.list_num));
    if (g_tts_list_info.list_num > 0 && g_tts_list_info.list_num <= CONFIG_TTS_INFO_MAX_NUM) {
        SpiFlashRead(flash_addr + sizeof(g_tts_list_info.list_num), tts_info_buffer, sizeof(TTS_INFO) * g_tts_list_info.list_num);
        g_tts_list_info.tts_info = (TTS_INFO *)tts_info_buffer;
    }
#endif

    printf("[TTS INFO][0x%x]\n[list_num]: %d\n", flash_addr, g_tts_list_info.list_num);
    for (int i = 0; i < g_tts_list_info.list_num; i++) {
        printf("[kws_id]%d, [tts_num]%d, [offset]%d, [length]%d\n", \
                g_tts_list_info.tts_info[i].kws_id, g_tts_list_info.tts_info[i].tts_num, \
                g_tts_list_info.tts_info[i].offset, g_tts_list_info.tts_info[i].length);
    }
    return 0;
}

static int _PlcEventProcVoicePlayer(unsigned int event_id)
{
    unsigned char *play_addr = NULL;
    unsigned int play_len   = 0;

    if (0 == ReadTTSResouceInfo(event_id, &play_addr, &play_len)) {
        printf("event_id: %d, play_addr: 0x%p, play_len: %d\n", event_id, play_addr, play_len);
#ifdef CONFIG_TTS_BIN_TYPE_MP3
        VspVoicePlayerPlay((int)play_addr, play_len, PRT_MP3);
#else
        VspVoicePlayerPlay((int)play_addr, play_len, PRT_WAV);
#endif
    }
    return 0;
}
#endif

//=================================================================================================
static PLC_STATUS s_plc_status;

int VspGetPlcStatus(PLC_STATUS_TYPE status_type, PLC_STATUS *plc_status_result)
{
    if(status_type & PST_SWITCH_VPA_MODE) {
        plc_status_result->vpa_mode = s_plc_status.vpa_mode;
    }
    if(status_type & PST_NEW_VOICE_PLAY_TASK) {
        plc_status_result->new_voice_play_task = s_plc_status.new_voice_play_task;
    }

    return 0;
}

int VspSetPlcStatus(PLC_STATUS_TYPE status_type, PLC_STATUS *plc_status_result)
{
    if(status_type & PST_SWITCH_VPA_MODE) {
        s_plc_status.vpa_mode = plc_status_result->vpa_mode;
    }
    if(status_type & PST_NEW_VOICE_PLAY_TASK) {
        s_plc_status.new_voice_play_task = plc_status_result->new_voice_play_task;
    }

    return 0;
}

//=================================================================================================
static int s_init_flag = 0;
int VspTriggerPlcEvent(PLC_EVENT plc_event)
{
    if(!s_init_flag) return -1;

#ifndef CONFIG_VSP_PLC_ENABLE_SYS_EVENT
    if (plc_event.event_id < 100) {
        return -1;
    }
#endif

    VspQueuePut(&s_plc_misc_event_queue, (const unsigned char *)&plc_event);

#ifdef CONFIG_VSP_I2SIN_SLAVE_PLAYER_ENABLE
        VspI2sInSlavePlayerResponse(plc_event);
#endif
    return 0;
}

int VspInitializePlcEvent(void)
{
#ifdef CONFIG_VSP_HAS_TTS_PLAYER
    ReadTTSInfoFromFlash();
    VspVoicePlayerInit(NULL);
#endif

    VspQueueInit(&s_plc_misc_event_queue, s_plc_misc_event_queue_buffer, VSP_PLC_MISC_QUEUE_LEN * sizeof(PLC_EVENT), sizeof(PLC_EVENT));
    HookProcessInit();
#ifdef CONFIG_VSP_I2SIN_SLAVE_PLAYER_ENABLE
    VspI2sInSlavePlayerInit();
#endif

#ifdef CONFIG_VSP_PLC_ENABLE_SYS_EVENT
    PLC_EVENT plc_event = {.event_id = VSP_WAKE_UP_EVENT_ID};
    VspTriggerPlcEvent(plc_event);
#endif

    s_init_flag = 1;
    return 0;
}

void VspPlcEventTick(void)
{
    if(!s_init_flag) return;
#ifdef CONFIG_VSP_HAS_TTS_PLAYER
    // Play audio by frame
    VspVoicePlayerTick(NULL);
#endif

    HookProcessTick();

    PLC_EVENT plc_event = {.event_id = 0};

#ifdef CONFIG_VSP_I2SIN_SLAVE_PLAYER_ENABLE
    VspI2sInSlavePlayerTick();
#endif
    if (VspQueueGet(&s_plc_misc_event_queue, (unsigned char *)&plc_event))
    {
        if (plc_event.event_id >= 100) printf("Event ID: %d\n", plc_event.event_id);
#ifdef CONFIG_VSP_HAS_TTS_PLAYER
        _PlcEventProcVoicePlayer(plc_event.event_id); // tts play
#endif

        HookEventResponse(plc_event);
    }
}

