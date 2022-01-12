/* Voice Signal Preprocess
 * Copyright (C) 2001-2019 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_mode_active.c: VSP ACTIVE mode
 *      In ACTIVE mode, A7 is active, so we open reference route.
 *
 */

#include <autoconf.h>

#include <stdio.h>
#include <string.h>
#include <base_addr.h>
#include <vsp_param.h>

#include <driver/audio_mic.h>
#include <driver/audio_ref.h>
#include <driver/cpu.h>
#include <driver/dsp.h>
#include <driver/delay.h>

#include "vsp_mode.h"
#include "vsp_buffer.h"

#include "common/vsp_vpa.h"
#include "common/vsp_led_player.h"

#define LOG_TAG "[ACTIVE]"

//=================================================================================================

static int _ActiveAudioInRecordCallback(int frame_index, void *priv)
{
    // Delay a frame to make sure REF is fullfilled or algorithm may visit data across context
    if (frame_index > 0) {
        VSP_CONTEXT *ctx_addr;
        unsigned int ctx_size;
        unsigned context_index = frame_index - 1; // prev_context
        VspGetDDRContext(context_index, &ctx_addr, &ctx_size);

        ctx_addr->mic_mask      = AudioInGetMicEnable();
        ctx_addr->ref_mask      = 0xFFFF;
        ctx_addr->frame_index   = context_index * CONFIG_VSP_FRAME_NUM_PER_CONTEXT;
        ctx_addr->ctx_index     = context_index;
        ctx_addr->vad           = 0;
        ctx_addr->kws           = 0;
        ctx_addr->mic_gain      = AudioInGetMicGain();
        ctx_addr->ref_gain      = AudioInGetRefGain();
        ctx_addr->direction     = -1;

        // Send a context to DSP
        VSP_MSG_MCU_DSP message;
        message.header.type = VMT_MD_PROCESS;
        message.header.param = VSP_PROCESS_ACTIVE;
        message.header.magic = context_index;
        message.header.size = sizeof(VMB_MD_PROCESS) / sizeof(unsigned int);
        message.process.context_addr = (void *)MCU_TO_DEV(ctx_addr);
        message.process.context_size = ctx_size;

        DspPostVspMessage((unsigned int *)&message, message.header.size + 1);
    }

    return 0;
}

//-------------------------------------------------------------------------------------------------

static int _ActiveDspCallback(volatile VSP_MSG_DSP_MCU *request, void *priv)
{
    if (request->header.type == VMT_DM_PROCESS_DONE) {
        // Only post the context to CPU.
        if (request->header.param == VSP_PROCESS_ACTIVE) {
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
    else if (request->header.type == VMT_DM_SET_PARAM_DONE) {
        VSP_MSG_MCU_CPU message;
        message.header.type = VMT_MC_SET_PARAM_DONE;
        message.header.size = sizeof(VMB_MC_SET_PARAM_DONE) / sizeof(unsigned int);
        message.header.magic = request->header.magic;
        message.header.param = request->header.param;
        message.set_param_done.param_addr = request->set_param_done.param_addr;
        message.set_param_done.param_size = request->set_param_done.param_size;
        CpuPostVspMessage(&message.header.value, message.header.size + 1);
    }

    return 0;
}

//=================================================================================================
static int _ActiveModeProcSetParam(volatile VSP_MSG_CPU_MCU *request)
{
    // Send a opt to DSP
    VSP_MSG_MCU_DSP message;
    VSP_PARAM *vsp_param;
    message.header.type  = VMT_MD_SET_PARAM;
    message.header.param = request->header.param;
    message.header.magic = request->header.magic;
    message.header.size  = sizeof(VMB_CM_SET_PARAM) / sizeof(unsigned int);
    message.set_param.param_addr = request->set_param.param_addr;
    message.set_param.param_size = request->set_param.param_size;

    vsp_param = (VSP_PARAM *)DEV_TO_MCU(request->set_param.param_addr);
    if (vsp_param->type == VSP_PARAM_TYPE_MIC_GAIN_CONTROL) {
        if (vsp_param->param.mic_gain_control.mic_gain >= 0 ) {
            printf("set mic_gain %d\n", vsp_param->param.mic_gain_control.mic_gain);
            AudioInSetMicGain(vsp_param->param.mic_gain_control.mic_gain);
        } else {
            printf("set mic_gain error:%d\n", vsp_param->param.mic_gain_control.mic_gain);
        }
    } else if (vsp_param->type == VSP_PARAM_TYPE_REF_GAIN_CONTROL) {
        if(vsp_param->param.ref_gain_control.ref_gain >= 0) {
            printf("set ref_gain %d\n", vsp_param->param.ref_gain_control.ref_gain);
            AudioInSetRefGain(vsp_param->param.ref_gain_control.ref_gain);
        } else {
            printf("set ref_gain error:%d\n", vsp_param->param.ref_gain_control.ref_gain);
        }
    }

    DspPostVspMessage((unsigned int *)&message, message.header.size + 1);

    return 0;
}

//-------------------------------------------------------------------------------------------------

static int _ActiveLEDFrameDone(unsigned int index, void *priv_data)
{
    VSP_MSG_MCU_CPU message;
    message.header.type = VMT_MC_SYNC_LED_QUEUE;
    message.header.size = 0;
    CpuPostVspMessage(&message.header.value, message.header.size + 1);
    return 0;
}

static const VSP_LED_TASK s_active_led_task = {
    .mode = VSP_LED_MODE_SLAVE,
    .frame_done = _ActiveLEDFrameDone,
};

//=================================================================================================

static int _ActiveModeInit(VSP_MODE_TYPE prev_mode)
{
    printf(LOG_TAG"Init ACTIVE mode\n");

    if (VspLedPlay(&s_active_led_task)) {
        printf(LOG_TAG"Failed to start LED Ring!\n");
        return -1;
    }

    if (VspInitDDRBuffer()) {
        printf(LOG_TAG"Failed to initialize Buffer!\n");
        return -1;
    }

    if (VspInitCmdDDRBuffer()) {
        printf(LOG_TAG"Failed to initialize Cmd Buffer!\n");
        return -1;
    }

    if (VspInitializeVpa(VspGetDDRContextHeader(), _ActiveDspCallback, NULL)) {
        printf(LOG_TAG"Failed to initialize VPA!\n");
        return -1;
    }

    AUDIO_IN_CONFIG audio_in_config;
    AUDIO_REF_CONFIG audio_ref_config;
    if (VspGetDDRAudioInConfig(&audio_in_config) || VspGetDDRAudioRefConfig(&audio_ref_config)) {
        printf(LOG_TAG"Can't get Audio Configuration!\n");
        return -1;
    }

    audio_in_config.record_callback = _ActiveAudioInRecordCallback;
    audio_in_config.avad_callback = NULL;
    if (AudioInInit(&audio_in_config, 0)) {
        printf(LOG_TAG"Failed to initialize the Audio In Device!\n");
        return -1;
    }

    printf(LOG_TAG"ActiveMode Initialized at %llu(us)\n", get_time_us());
    return 0;
}

static void _ActiveModeDone(VSP_MODE_TYPE next_mode)
{
    AudioInDone();
    VspCleanupVpa();
    VspLedStop();
    if (next_mode == VSP_MODE_STANDBY) {
        // Invalidate all DDR contexts;
        for (int i = 0; i < CONFIG_VSP_DDR_CONTEXT_NUM; i++) {
            VSP_CONTEXT *context_addr;
            unsigned int context_size;
            VspGetDDRContext(i, &context_addr, &context_size);
            context_addr->ctx_header = NULL;
        }
    }

    printf(LOG_TAG"Exit ACTIVE mode\n");
}

static int _ActiveModeProc(volatile VSP_MSG_CPU_MCU *request)
{
    switch (request->header.type) {
        case VMT_CM_SET_PARAM:
            _ActiveModeProcSetParam(request);

            VSP_MSG_MCU_CPU message;
            message.header.type = VMT_MC_SET_PARAM_DONE;
            message.header.size = sizeof(VMB_MC_SET_PARAM_DONE) / sizeof(unsigned int);
            message.header.magic = request->header.magic;
            message.header.param = request->header.param;
            message.set_param_done.param_addr = NULL;
            message.set_param_done.param_size = 0;
            CpuPostVspMessage(&message.header.value, message.header.size + 1);

            break;
        default:
            return -1;
    }

    return 0;
}

static void _ActiveModeTick(void)
{
    VspLedFlush();
}

//-------------------------------------------------------------------------------------------------

const VSP_MODE_INFO vsp_active_mode_info = {
    .type = VSP_MODE_ACTIVE,
    .init = _ActiveModeInit,
    .done = _ActiveModeDone,
    .proc = _ActiveModeProc,
    .tick = _ActiveModeTick,
};
