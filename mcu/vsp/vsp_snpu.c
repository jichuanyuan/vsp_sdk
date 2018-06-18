/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_snpu.h: VSP DSP-SNPU Bridge
 *
 */

#include <autoconf.h>

#include <stdio.h>
#include <base_addr.h>

#include <driver/snpu.h>
#include <driver/dsp.h>

#include "vsp_buffer.h"
#include "vsp_snpu.h"

#define LOG_TAG "[SNPU]"

int VspSnpuInit(void)
{
#ifdef CONFIG_VSP_VPA_NEED_SNPU
    SnpuInit();
    return SnpuLoadFirmware();
#else
    return 0;
#endif
}

int VspSnpuDone(void)
{
#ifdef CONFIG_VSP_VPA_NEED_SNPU
    return SnpuDone();
#else
    return 0;
#endif
}

//=================================================================================================
#ifdef CONFIG_VSP_VPA_NEED_SNPU
static int _SnpuCallback(SNPU_STATE state, void *priv)
{
    int index = ((VSP_CONTEXT*)priv)->ctx_index;
    VSP_CONTEXT *context;
    unsigned int context_size = 0;
    VspGetDDRContext(index, &context, &context_size);

    VSP_MSG_MCU_DSP response;
    response.header.type  = VMT_MD_RUN_SNPU_TASK_DONE;
    response.header.magic = context->ctx_index;
    response.header.param = 0;
    response.header.size  = sizeof(response.run_snpu_task_done) / sizeof(unsigned int);
    response.run_snpu_task_done.state        = state;
    response.run_snpu_task_done.private_data = priv;
    return DspPostVspMessage((unsigned int *)&response, response.header.size + 1);
}
#endif

int VspRunSnpuTask(VMB_DM_RUN_SNPU_TASK *task)
{
#ifdef CONFIG_VSP_VPA_NEED_SNPU
    SNPU_TASK run_snpu_task;
    run_snpu_task.version =  DEV_TO_MCU(task->version);
    run_snpu_task.ops     =  task->ops;
    run_snpu_task.data    =  task->data;
    run_snpu_task.input   =  task->input;
    run_snpu_task.output  =  task->output;
    run_snpu_task.cmd     =  task->cmd;
    run_snpu_task.tmp_mem =  task->tmp_mem;

    return SnpuRunTask(&run_snpu_task, _SnpuCallback, task->priv_data);
#else
    return 0;
#endif
}

