/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_mode_test.c: VSP TEST mode
 *      In TEST mode, A7 is data source.
 *
 */

#include <autoconf.h>

#include <stdio.h>
#include <base_addr.h>

#include <driver/cpu.h>
#include <driver/dsp.h>
#include <driver/delay.h>

#include "vsp_mode.h"
#include "vsp_buffer.h"
#include "vsp_snpu.h"

#define LOG_TAG "[TEST]"

//=================================================================================================

static int _TestDspCallback(volatile VSP_MSG_DSP_MCU *request, void *priv)
{
    if (request->header.type == VMT_DM_PROCESS_DONE) {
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
        else if (request->header.param == VSP_PROCESS_CTC) {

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
    else if (request->header.type == VMT_DM_RUN_SNPU_TASK) {
        VspRunSnpuTask((VMB_DM_RUN_SNPU_TASK *)&request->run_snpu_task);
    }

    return 0;
}

//-------------------------------------------------------------------------------------------------

static int _TestModeProcProcess(volatile VSP_MSG_CPU_MCU *request)
{
    VSP_CONTEXT *ctx_addr;
    unsigned int ctx_size;
    unsigned context_index = request->process.context_size;
    VspGetDDRContext(context_index, &ctx_addr, &ctx_size);
    ctx_addr->frame_index = context_index * CONFIG_VSP_FRAME_NUM_PER_CONTEXT;
    ctx_addr->ctx_index = context_index;
    ctx_addr->mic_mask = 0xFFFF;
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

    return 0;
}

//=================================================================================================

static int _TestInitializeDspCallback(volatile VSP_MSG_DSP_MCU *response, void *priv)
{
    VSP_MSG_MCU_DSP *request = (VSP_MSG_MCU_DSP *)priv;
    if (response->header.magic == request->header.magic &&
        response->header.type == VMT_DM_HELLO_DONE &&
        response->header.param == 0 &&
        response->hello_done.message_version == VSP_MESSAGE_VERSION)
        return 0;
    return -1;
}

static int _TestInitializeDsp(unsigned timeout_ms)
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
                             _TestInitializeDspCallback, &message, timeout_ms);
}

//-------------------------------------------------------------------------------------------------

static int _TestCleanUpDspCallback(volatile VSP_MSG_DSP_MCU *response, void *priv)
{
    VSP_MSG_MCU_DSP *request = (VSP_MSG_MCU_DSP *)priv;
    if (response->header.magic == request->header.magic && response->header.type == VMT_DM_CLEANUP_DONE)
        return 0;
    return -1;
}

static int _TestCleanUpDsp(unsigned timeout_ms)
{
    VSP_MSG_MCU_DSP message;
    message.header.type = VMT_MD_CLEANUP;
    message.header.magic = get_time_ms();
    message.header.param = 0;
    message.header.size = 0;
    return DspSendVspMessage((unsigned int *)&message, message.header.size + 1,
                             _TestCleanUpDspCallback, &message, timeout_ms);
}

//=================================================================================================

static int _TestModeInit(void)
{
    printf(LOG_TAG"Init TEST mode\n");

    if (_TestInitializeDsp(50)) {
        printf(LOG_TAG"Failed to initialize DSP!\n");
        return -1;
    }
    DspSetVspCallback(_TestDspCallback, NULL);

    VspSnpuInit();

    return 0;
}

static void _TestModeDone(void)
{
    DspSetVspCallback(NULL, NULL);
    _TestCleanUpDsp(50);

    VspSnpuDone();

    printf(LOG_TAG"Exit TEST mode\n");
}

static int _TestModeProc(volatile VSP_MSG_CPU_MCU *request)
{
    switch (request->header.type) {
        case VMT_CM_PROCESS:
            return _TestModeProcProcess(request);
            break;
        default:
            return -1;
    }
    return 0;
}

//-------------------------------------------------------------------------------------------------

const VSP_MODE_INFO vsp_test_mode_info = {
    .type = VSP_MODE_TEST,
    .init = _TestModeInit,
    .done = _TestModeDone,
    .proc = _TestModeProc,
    .tick = NULL
};
