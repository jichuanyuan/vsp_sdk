/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_mode_bypass.c: VSP BYPASS mode
 *      In BYPASS mode, A7 is active, so we open reference route.
 *
 */

#include <autoconf.h>

#include <stdio.h>
#include <base_addr.h>

#include <driver/audio_mic.h>
#include <driver/audio_ref.h>
#include <driver/cpu.h>

#include "vsp_mode.h"
#include "vsp_buffer.h"

#define LOG_TAG "[BYPASS]"

//=================================================================================================

static int _BypassAudioInCallback(int frame_index, void *priv)
{
    // Send a context to CPU directly
    // Delay a frame to make sure REF is fullfilled
    if (frame_index > 0) {
        VSP_CONTEXT *ctx_addr;
        unsigned int ctx_size;
        unsigned context_index = frame_index - 1;
        VspGetDDRContext(context_index, &ctx_addr, &ctx_size);

        ctx_addr->mic_mask      = AudioInGetMicEnable();
        ctx_addr->ref_mask      = 0xFFFF;
        ctx_addr->frame_index   = context_index * CONFIG_VSP_FRAME_NUM_PER_CONTEXT;
        ctx_addr->ctx_index     = context_index;
        ctx_addr->vad           = 0;
        ctx_addr->kws           = 0;
        ctx_addr->gain_current  = AudioInGetMicGain();
        ctx_addr->gain_setting  = ctx_addr->gain_current;
        ctx_addr->direction     = -1;
        
        // Send a context to CPU
        VSP_MSG_MCU_CPU message;
        message.header.type = VMT_MC_PROCESS_DONE;
        message.header.magic = context_index;
        message.header.size = sizeof(VMB_MC_PROCESS_DONE) / sizeof(unsigned int);
        message.process_done.context_addr = (void *)MCU_TO_DEV(ctx_addr);
        message.process_done.context_size = ctx_size;
        CpuPostVspMessage((unsigned int *)&message, message.header.size + 1);
    }
    
    return 0;
}

static int _BypassModeInit(VSP_MODE_TYPE prev_mode)
{
    printf(LOG_TAG"Init BYPASS mode\n");

    if (VspInitDDRBuffer()) {
        printf(LOG_TAG"Failed to initialize Buffer!\n");
        return -1;
    }

    AUDIO_IN_CONFIG audio_in_config;
    if (VspGetDDRAudioInConfig(&audio_in_config)) {
        printf(LOG_TAG"Can't get Audio MIC Configuration!\n");
        return -1;
    }
    
    audio_in_config.record_callback = _BypassAudioInCallback;
    audio_in_config.avad_callback = NULL;
    if (AudioInInit(&audio_in_config, 0)) {
        printf(LOG_TAG"Failed to initialize the Audio In Device!\n");
        return -1;
    }
    
    return 0;
}

static void _BypassModeDone(VSP_MODE_TYPE next_mode)
{
    AudioInDone();
    printf(LOG_TAG"Exit BYPASS mode\n");
}

//-------------------------------------------------------------------------------------------------

const VSP_MODE_INFO vsp_bypass_mode_info = {
    .type = VSP_MODE_BYPASS,
    .init = _BypassModeInit,
    .done = _BypassModeDone,
    .proc = NULL,
    .tick = NULL
};
