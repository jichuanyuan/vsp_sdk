/* Voice Signal Preprocess
 * Copyright (C) 2001-2019 NationalChip Co., Ltd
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

#define LOG_TAG "[PLC_EVENT]"

//=================================================================================================

#define VSP_PLC_MISC_QUEUE_LEN 8
unsigned char s_plc_misc_event_queue_buffer[VSP_PLC_MISC_QUEUE_LEN * sizeof(PLC_EVENT)] = {0};
VSP_QUEUE s_plc_misc_event_queue;

#ifdef CONFIG_VSP_PLC_VOICE_PROCESS_ENABLE
#define VSP_PLC_VOICE_PLAYER_QUEUE_LEN 8
unsigned char s_plc_voice_player_event_queue_buffer[VSP_PLC_VOICE_PLAYER_QUEUE_LEN * sizeof(PLC_EVENT)] = {0};
VSP_QUEUE s_plc_voice_player_event_queue;

typedef struct {
    unsigned char  event_id;    // Defined in plc_json
    unsigned       reserved:24; // Reserver for future
    unsigned int   wav_offset;  // The wav offset address in flash, the base address is CONFIG_VSP_PLC_VOICE_PLAYER_LOAD_EVENT_CONFIG_FROM
    unsigned int   wav_size;
} PLC_VOICE_PLAYER_EVENT_INFO;

PLC_VOICE_PLAYER_EVENT_INFO s_plc_voice_player_event_info[CONFIG_VSP_PLC_VOICE_PLAYER_EVENT_CONFIG_NUM];
#endif

//=================================================================================================
//VoicePlayer
#ifdef CONFIG_VSP_PLC_VOICE_PROCESS_ENABLE
static int _PlcVoicePlayerLoadConfig(void)
{
    printf("_PlcVoicePlayerLoadConfig\n");
    int result = -1;
    ssize_t offset = CONFIG_VSP_PLC_VOICE_PLAYER_LOAD_EVENT_CONFIG_FROM;
    if (SpiFlashInit(NULL, 0) != 0) {
        printf(LOG_TAG"Flash init error!\n");
        return -1;
    }

    result = SpiFlashRead(offset, (unsigned char *)(s_plc_voice_player_event_info), CONFIG_VSP_PLC_VOICE_PLAYER_EVENT_CONFIG_NUM * sizeof(PLC_VOICE_PLAYER_EVENT_INFO));

    return result;
}

int _PlcEventProcVoicePlayer(unsigned int event_id)
{
    for (int i = 0; i < CONFIG_VSP_PLC_VOICE_PLAYER_EVENT_CONFIG_NUM; i++) {
        if (s_plc_voice_player_event_info[i].event_id == event_id) {
            VspVoicePlayerPlay(s_plc_voice_player_event_info[i].wav_offset, s_plc_voice_player_event_info[i].wav_size);
            break;
        }
    }
    return 0;
}
#endif

//=================================================================================================
int VspGetPlcStatus(PLC_GET_STATUS get_status, PLC_STATUS_RESULT *plc_status_result)
{
    switch (get_status) {
        case PGS_TALKING: {
            plc_status_result->talking.value = HookGetTalkingStatus();
            break;
        }
        default:
            break;
    }

    return 0;
}

//=================================================================================================
int VspTriggerPlcEvent(PLC_EVENT plc_event)
{
    if (plc_event.event_id > 99)
        printf(LOG_TAG"event_id = %d\n", plc_event.event_id);
//    if (is voice event)
#ifdef CONFIG_VSP_PLC_VOICE_PROCESS_ENABLE
    VspQueuePut(&s_plc_voice_player_event_queue, (const unsigned char *)&plc_event);
    return 0;
#endif

    VspQueuePut(&s_plc_misc_event_queue, (const unsigned char *)&plc_event);
    return 0;
}

int VspInitializePlcEvent(void)
{
#ifdef CONFIG_VSP_PLC_VOICE_PROCESS_ENABLE
    _PlcVoicePlayerLoadConfig();
    VspQueueInit(&s_plc_voice_player_event_queue, s_plc_voice_player_event_queue_buffer, VSP_PLC_VOICE_PLAYER_QUEUE_LEN * sizeof(PLC_EVENT), sizeof(PLC_EVENT));
    VspVoicePlayerInit(NULL);
#endif

    HookProcessInit();
    VspQueueInit(&s_plc_misc_event_queue, s_plc_misc_event_queue_buffer, VSP_PLC_MISC_QUEUE_LEN * sizeof(PLC_EVENT), sizeof(PLC_EVENT));

    return 0;
}

void VspPlcEventTick(void)
{
#ifdef CONFIG_VSP_PLC_VOICE_PROCESS_ENABLE
    // Play audio by frame
    VspVoicePlayerTick(NULL);
#endif

    HookProcessTick();

    PLC_EVENT plc_event = {.event_id = 0};
#ifdef CONFIG_VSP_PLC_VOICE_PROCESS_ENABLE
    if (!VspQueueIsEmpty(&s_plc_voice_player_event_queue)) {
        VspQueueGet(&s_plc_voice_player_event_queue, (unsigned char *)&plc_event);
        _PlcEventProcVoicePlayer(plc_event.event_id);
    }
#endif

    if (!VspQueueIsEmpty(&s_plc_misc_event_queue)) {
        VspQueueGet(&s_plc_misc_event_queue, (unsigned char *)&plc_event);
        HookEventResponse(plc_event);
    }
}

