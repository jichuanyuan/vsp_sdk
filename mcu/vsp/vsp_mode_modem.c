/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_mode_modem.c: VSP MODEM mode
 *
 */

#include <autoconf.h>

#include <stdio.h>
#include <base_addr.h>

#include <driver/audio_mic.h>
#include <driver/cpu.h>
#include <driver/delay.h>

#include <driver/dsp.h>
#include <driver/led.h>

#include "vsp_mode.h"
#include "vsp_buffer.h"

#define LOG_TAG "[MODEM]"

//=================================================================================================

static int _ModemAudioInRecordCallback(int frame_index, void *priv)
{
    VSP_CONTEXT *ctx_addr;
    unsigned int ctx_size;
    VspGetDDRContext(frame_index, &ctx_addr, &ctx_size);
    ctx_addr->frame_index = frame_index * 1;
    ctx_addr->ctx_index = frame_index;
    ctx_addr->mic_mask = AudioInGetMicEnable();
    ctx_addr->ref_mask = 0xFFFF;
    ctx_addr->direction = -1;

    // Send a context to DSP directly
    VSP_MSG_MCU_DSP message;
    message.header.type = VMT_MD_PROCESS;
    message.header.param = VSP_PROCESS_MODEM;
    message.header.magic = frame_index;
    message.header.size = sizeof(VMB_MD_PROCESS) / sizeof(unsigned int);
    message.process.context_addr = (void *)MCU_TO_DEV(ctx_addr);
    message.process.context_size = ctx_size;

    DspPostVspMessage((unsigned int *)&message, message.header.size + 1);

    return 0;
}

static int _ModemDspCallback(volatile VSP_MSG_DSP_MCU *request, void *priv)
{
    if (request->header.type == VMT_DM_PROCESS_DONE) {
        if (request->header.param == VSP_PROCESS_MODEM) {
            VSP_MSG_MCU_CPU message;
            message.header.type = VMT_MC_PROCESS_DONE;
            message.header.size = sizeof(VMB_MC_PROCESS_DONE) / sizeof(unsigned int);
            message.header.magic = request->header.magic;
            message.header.param = request->header.param;
            message.process_done.context_addr = request->process_done.context_addr;
            message.process_done.context_size = request->process_done.context_size;
            CpuPostVspMessage(&message.header.value, message.header.size + 1);
        }
    }
    return 0;
}

static int _ModemCleanUpDspCallback(volatile VSP_MSG_DSP_MCU *response, void *priv)
{
    VSP_MSG_MCU_DSP *request = (VSP_MSG_MCU_DSP *)priv;
    if (response->header.magic == request->header.magic && response->header.type == VMT_DM_CLEANUP_DONE)
        return 0;
    return -1;
}

static int _ModemCleanUpDsp(unsigned timeout_ms)
{
    VSP_MSG_MCU_DSP message;
    message.header.type = VMT_MD_CLEANUP;
    message.header.magic = get_time_ms();
    message.header.param = 0;
    message.header.size = 0;
    return DspSendVspMessage((unsigned int *)&message, message.header.size + 1,
                             _ModemCleanUpDspCallback, &message, timeout_ms);
}

static int _ModemModeInit(VSP_MODE_TYPE prev_mode)
{
    printf(LOG_TAG"Init MODEM mode\n");
    DspSetVspCallback(_ModemDspCallback, NULL);

    AUDIO_IN_CONFIG audio_in_config;
    if (VspGetDDRAudioInConfig(&audio_in_config)) {
        printf("Can't get Audio Configuration!\n");
        return -1;
    }

    // Sample_rate: 48000KHz
    // Select Channel: 0
    // Frame Length: 10ms
    // Frame Number in a Context: 1
    audio_in_config.sample_rate = 48000;
    audio_in_config.frame_size  = 10 * 48000 / 1000 * 1 * sizeof(short);
    audio_in_config.buffer_size = audio_in_config.channel_size;
    audio_in_config.record_callback = _ModemAudioInRecordCallback;

    if (AudioInInit(&audio_in_config, 0)) {
        printf(LOG_TAG"Failed to initialize the Audio In Device!\n");
        return -1;
    }
    return 0;
}

static void _ModemModeDone(VSP_MODE_TYPE next_mode)
{
    AudioInDone();
    mdelay(30);
    _ModemCleanUpDsp(50);
    DspSetVspCallback(NULL, NULL);

    printf(LOG_TAG"Exit MODEM mode\n");
}

//-------------------------------------------------------------------------------------------------

const VSP_MODE_INFO vsp_modem_mode_info = {
    .type = VSP_MODE_MODEM,
    .init = _ModemModeInit,
    .done = _ModemModeDone,
    .proc = NULL,
    .tick = NULL,
};
