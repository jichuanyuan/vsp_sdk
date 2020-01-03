/* Voice Signal Preprocess
 * Copyright (C) 2001-2019 NationalChip Co., Ltd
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
#include <vsp_param.h>

#include "common/vsp_vpa.h"

#include "vsp_mode.h"
#include "vsp_buffer.h"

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
        VSP_PARAM *vsp_param = (VSP_PARAM *)DEV_TO_MCU(request->set_param_done.param_addr);
        if (VSP_PARAM_TYPE_OTP_KEY == vsp_param->type) return 0;
        CpuPostVspMessage(&message.header.value, message.header.size + 1);
    }

    return 0;
}

//-------------------------------------------------------------------------------------------------

static int _TestModeProcProcess(volatile VSP_MSG_CPU_MCU *request)
{
    VSP_CONTEXT *ctx_addr;
    unsigned int ctx_size;
    unsigned context_index = request->process.context_size;
    if (context_index > 0) {
        context_index = context_index - 1;
        VspGetDDRContext(context_index, &ctx_addr, &ctx_size);

        ctx_addr->mic_mask      = 0xFFFF;
        ctx_addr->ref_mask      = 0xFFFF;
        ctx_addr->frame_index   = context_index * CONFIG_VSP_FRAME_NUM_PER_CONTEXT;
        ctx_addr->ctx_index     = context_index;
        ctx_addr->vad           = 0;
        ctx_addr->kws           = 0;
        ctx_addr->mic_gain      = ctx_addr->mic_gain;
        ctx_addr->ref_gain      = ctx_addr->ref_gain;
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

//=================================================================================================

static int _TestModeInit(VSP_MODE_TYPE prev_mode)
{
    printf(LOG_TAG"Init TEST mode\n");

    if (VspInitDDRBuffer()) {
        printf(LOG_TAG"Failed to initialize Buffer!\n");
        return -1;
    }

    if (VspInitializeVpa(VspGetDDRContextHeader(), _TestDspCallback, NULL)) {
        printf(LOG_TAG"Failed to initialize VPA!\n");
        return -1;
    }
    return 0;
}

static void _TestModeDone(VSP_MODE_TYPE next_mode)
{
    VspCleanupVpa();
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
