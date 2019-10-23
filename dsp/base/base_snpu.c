/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * base_reg.c: Support read and write register
 *
 */

#include <xtensa/xtruntime.h>
#include <xtensa/config/core.h>
#include <xtensa/tie/xt_ioports.h>

#include <vsp_message.h>

#include <base/base_mcu.h>
#include <base/base_snpu.h>
#include <vsp/vsp_attr.h>

IRAM0_TEXT_ATTR int SnpuRunTask(SNPU_TASK *task, void *private_data)
{
    VSP_MSG_DSP_MCU request;
    request.header.type = VMT_DM_RUN_SNPU_TASK;
    request.header.size = sizeof(request.run_snpu_task) / sizeof(unsigned int);
    request.header.param = 0;
    request.header.magic = 0;
    request.run_snpu_task.module_id = task->module_id;
    request.run_snpu_task.ops       = task->ops;
    request.run_snpu_task.data      = task->data;
    request.run_snpu_task.input     = task->input;
    request.run_snpu_task.output    = task->output;
    request.run_snpu_task.cmd       = task->cmd;
    request.run_snpu_task.tmp_mem   = task->tmp_mem;
    request.run_snpu_task.priv_data = private_data;

    return McuPostVspMessage((unsigned int *)&request, request.header.size + 1);
}
