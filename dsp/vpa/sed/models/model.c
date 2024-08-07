/* Voice Signal Preprocess
 * Copyright (C) 2001-2024 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_kws_model.c: KWS Model
 *
 */

#include <autoconf.h>
#include <base_addr.h>
#include <stdio.h>

#include "model.h"

#include "sed.h"


int SedInitSnpuTask(SNPU_TASK *snpu_task)
{
    snpu_task->module_id = 886;
    snpu_task->ops       = (void *)ops_content;
    snpu_task->data      = (void *)cpu_content;
    snpu_task->cmd       = (void *)npu_content;
    snpu_task->tmp_mem   = (void *)tmp_content;
    return 0;
}

const char *SedGetKwsVersion()
{
    return NULL;
}

void *SedGetSnpuOutBuffer(void *snpu_buffer)
{
    return (void *)((struct input_output*)snpu_buffer)->model_probOut;
}

void *SedGetSnpuFeatsBuffer(void *snpu_buffer)
{
    return (void *)((struct input_output*)snpu_buffer)->Feats;
}

void *SedGetSnpuStateBuffer(void *snpu_buffer)
{
    return (void *)((struct input_output*)snpu_buffer)->model_State_c0_out;
}

unsigned int SedGetSnpuFeatsDim()
{
    return 256;
}

unsigned int SedGetSnpuStateDim()
{
    return 64;
}

