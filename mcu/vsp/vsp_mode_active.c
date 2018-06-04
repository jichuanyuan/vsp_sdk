/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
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

#include <driver/audio_mic.h>
#include <driver/audio_ref.h>
#include <driver/cpu.h>
#include <driver/dsp.h>
#include <driver/delay.h>

#include "vsp_kws_model.h"
#include "vsp_led_player.h"
#include "vsp_mode.h"
#include "vsp_buffer.h"

#define LOG_TAG "[ACTIVE]"

//=================================================================================================

#define DVAD_TIMEOUT_COUNT      (CONFIG_VSP_VAD_TIMEOUT)

typedef enum {
    VSP_ACTIVE_STATE_AVAD,     // Process Audio for VAD signal
    VSP_ACTIVE_STATE_DVAD,     // Process Audio for KWS signal
} VSP_ACTIVE_STATE;

static struct {
    VSP_ACTIVE_STATE    state;
    int                 count_down;         // Count Down
    SNPU_TASK           kws_task;
} s_active_state = {0};

//=================================================================================================

static int _ActiveAudioInRecordCallback(int frame_index, void *priv)
{
    // Delay a frame to make sure REF is fullfilled or algorithm may visit data across context
    if (frame_index > 0) {
        VSP_CONTEXT *ctx_addr;
        unsigned int ctx_size;
        unsigned context_index = frame_index - 1;
        VspGetDDRContext(context_index, &ctx_addr, &ctx_size);
        ctx_addr->frame_index = context_index * CONFIG_VSP_FRAME_NUM_PER_CONTEXT;
        ctx_addr->ctx_index = context_index;
        ctx_addr->mic_mask = AudioInGetMicEnable();
        ctx_addr->ref_mask = 0xFFFF;
        ctx_addr->direction = -1;
    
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

#ifdef CONFIG_VSP_ENABLE_KWS_SNPU
static int _ActiveSnpuCallback(SNPU_STATE state, void *priv)
{
    // Send the context to DSP for postprocess
    int index = ((VSP_CONTEXT*)priv)->ctx_index;
    VSP_CONTEXT *context;
    unsigned int context_size = 0;
    VspGetDDRContext(index, &context, &context_size);

    VSP_MSG_MCU_DSP message;
    message.header.type = VMT_MD_PROCESS;
    message.header.magic = index;
    message.header.size = sizeof(VMB_MD_PROCESS) / sizeof(unsigned int);
    message.header.param = VSP_PROCESS_CTC;
    message.process.context_addr = (void *)MCU_TO_DEV(context);
    message.process.context_size = context_size;
    DspPostVspMessage((unsigned int *)&message, message.header.size + 1);

    return 0;
}
#endif

//-------------------------------------------------------------------------------------------------

static int _ActiveDspCallback(volatile VSP_MSG_DSP_MCU *request, void *priv)
{
    if (request->header.type == VMT_DM_PROCESS_DONE) {
#ifdef CONFIG_VSP_ENABLE_KWS_SNPU
        VSP_CONTEXT *context = (VSP_CONTEXT *)DEV_TO_MCU(request->process_done.context_addr);
        if (request->header.param == VSP_PROCESS_ACTIVE) {
            if (context->vad) {
                if (s_active_state.state == VSP_ACTIVE_STATE_AVAD) { // switch to DVAD
                    s_active_state.state = VSP_ACTIVE_STATE_DVAD;
                    s_active_state.count_down = DVAD_TIMEOUT_COUNT;

                    // Send a batch of Requests(contexts) to SNPU
                    // SNPU Task Rules:
                    // The prev_context stores input and previous state;
                    // The curr_context stores output and current state;
                    VSP_CONTEXT *prev_context;
                    VSP_CONTEXT *curr_context;
                    unsigned int context_size;

                    unsigned int start_ctx_index = context->ctx_index > CONFIG_VSP_VAD_LATENCY ? context->ctx_index - CONFIG_VSP_VAD_LATENCY : 1;
                    VspGetDDRContext(start_ctx_index - 1, &prev_context, &context_size);
                    // Cleanup the LSTM State of the first context
                    memset(DEV_TO_MCU(prev_context->kws_state), 0, sizeof(SNPU_FLOAT) * CONFIG_VSP_KWS_MODEL_STATE_SIZE);

                    for (int i = start_ctx_index; i <= context->ctx_index; i++) {
                        VspGetDDRContext(i, &curr_context, &context_size);
                        s_active_state.kws_task.input  = (void*)(prev_context->kws_input);
                        s_active_state.kws_task.output = (void*)(curr_context->kws_state);
                        SnpuRunTask(&s_active_state.kws_task, _ActiveSnpuCallback, (void *)curr_context);

                        prev_context = curr_context;
                    }
                }
                else if (s_active_state.state == VSP_ACTIVE_STATE_DVAD) {
                    s_active_state.count_down = DVAD_TIMEOUT_COUNT;
                    // Send Request to SNPU
                    // The prev_context used in send logfbanks to snpu
                    // The curr_context used in get output, and it well be return by snpu's callback.
                    VSP_CONTEXT *prev_context;
                    VSP_CONTEXT *curr_context = context;
                    unsigned int context_size;
                    // context->ctx_index must > 1
                    VspGetDDRContext(context->ctx_index - 1, &prev_context, &context_size);

                    s_active_state.kws_task.input  = (void *)(prev_context->kws_input);
                    s_active_state.kws_task.output = (void *)(curr_context->kws_state);
                    SnpuRunTask(&s_active_state.kws_task, _ActiveSnpuCallback, (void *)curr_context);
                }
            }
            else {
                s_active_state.state = VSP_ACTIVE_STATE_AVAD;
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
        else if (request->header.param == VSP_PROCESS_CTC) {
            VSP_MSG_MCU_CPU message;
            message.header.type = VMT_MC_PROCESS_DONE;
            message.header.size = sizeof(VMB_MC_PROCESS_DONE) / sizeof(unsigned int);
            message.header.magic = request->header.magic;
            message.header.param = request->header.param;
            message.process_done.context_addr = request->process_done.context_addr;
            message.process_done.context_size = request->process_done.context_size;
            CpuPostVspMessage(&message.header.value, message.header.size + 1);
        }
#else
        // For DSP KWS or other case, only post the context to CPU.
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
#endif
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
    message.header.type  = VMT_MD_SET_PARAM;
    message.header.param = request->header.param;
    message.header.magic = request->header.magic;
    message.header.size  = sizeof(VMB_CM_SET_PARAM) / sizeof(unsigned int);
    message.set_param.param_addr = request->set_param.param_addr;
    message.set_param.param_size = request->set_param.param_size;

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

static int _ActiveInitializeDspCallback(volatile VSP_MSG_DSP_MCU *response, void *priv)
{
    VSP_MSG_MCU_DSP *request = (VSP_MSG_MCU_DSP *)priv;
    if (response->header.magic == request->header.magic &&
        response->header.type == VMT_DM_HELLO_DONE &&
        response->header.param == 0 &&
        response->hello_done.message_version == VSP_MESSAGE_VERSION)
        return 0;
    return -1;
}

static int _ActiveInitializeDsp(unsigned timeout_ms)
{
    VSP_CONTEXT *context_addr;
    unsigned int context_size;
    if (VspGetDDRContext(0, &context_addr, &context_size))
        return -1;

    VSP_CONTEXT_HEADER *ctx_header_addr = DEV_TO_MCU(context_addr->ctx_header);
    ctx_header_addr->ref_offset_to_mic = 0;

    VSP_MSG_MCU_DSP message;
    message.header.type = VMT_MD_HELLO;
    message.header.magic = get_time_ms();
    message.header.param = 0;
    message.header.size = sizeof(VMB_MD_HELLO) / sizeof(unsigned int);
    message.hello.message_version = VSP_MESSAGE_VERSION;
    message.hello.context_header_addr = context_addr->ctx_header;
    message.hello.context_header_size = sizeof(VSP_CONTEXT_HEADER);
    return DspSendVspMessage((unsigned int *)&message, message.header.size + 1,
                             _ActiveInitializeDspCallback, &message, timeout_ms);
}

//-------------------------------------------------------------------------------------------------

static int _ActiveCleanUpDspCallback(volatile VSP_MSG_DSP_MCU *response, void *priv)
{
    VSP_MSG_MCU_DSP *request = (VSP_MSG_MCU_DSP *)priv;
    if (response->header.magic == request->header.magic && response->header.type == VMT_DM_CLEANUP_DONE)
        return 0;
    return -1;
}

static int _ActiveCleanUpDsp(unsigned timeout_ms)
{
    VSP_MSG_MCU_DSP message;
    message.header.type = VMT_MD_CLEANUP;
    message.header.magic = get_time_ms();
    message.header.param = 0;
    message.header.size = 0;
    return DspSendVspMessage((unsigned int *)&message, message.header.size + 1,
                             _ActiveCleanUpDspCallback, &message, timeout_ms);
}

//=================================================================================================

static int _ActiveModeInit(void)
{
    printf(LOG_TAG"Init ACTIVE mode\n");
    
    if (VspLedPlay(&s_active_led_task)) {
        printf(LOG_TAG"Failed to start LED Ring!\n");
        return -1;
    }

#ifdef CONFIG_VSP_ENABLE_KWS_SNPU
    SnpuInit();
    SnpuLoadFirmware();
    VspKwsModelInitSnpuTask(&s_active_state.kws_task);
#endif  /* CONFIG_VSP_ENABLE_KWS_SNPU */

    if (_ActiveInitializeDsp(50)) {
        printf(LOG_TAG"Failed to initialize DSP!\n");
        return -1;
    }
    DspSetVspCallback(_ActiveDspCallback, NULL);
    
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

    s_active_state.state = VSP_ACTIVE_STATE_AVAD;
    printf(LOG_TAG"ActiveMode Initialized at %llu(us)\n", get_time_us());

    return 0;
}

static void _ActiveModeDone(void)
{
#ifdef CONFIG_VSP_ENABLE_KWS_SNPU
    SnpuDone();
#endif  /* CONFIG_VSP_ENABLE_KWS_SNPU */

    AudioInDone();

    DspSetVspCallback(NULL, NULL);
    _ActiveCleanUpDsp(50);

    VspLedStop();
    printf(LOG_TAG"Exit ACTIVE mode\n");
}

static int _ActiveModeProc(volatile VSP_MSG_CPU_MCU *request)
{
    switch (request->header.type) {
        case VMT_CM_SET_PARAM:
            return _ActiveModeProcSetParam(request);
        default:
            return -1;
    }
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
