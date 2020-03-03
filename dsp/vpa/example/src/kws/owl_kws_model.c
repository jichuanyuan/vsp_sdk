/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_kws_model.c: KWS Model
 *
 */

#include <autoconf.h>
#include <base_addr.h>
#include <stdio.h>

#include "owl_kws_model.h"

#include "owl_kws_model_v2_rc1_nre.h"
//#include "vsp_kws_model_v2_rc0_nre.h"
//#include "vsp_kws_model_v1_nre.h"

#define LOG_TAG "[KWS]"

int OwlKwsInitSnpuTask(SNPU_TASK *snpu_task)
{
#ifdef CONFIG_VSP_VPA_EXAMPLE_ENABLE_KWS
    if (sizeof(struct kws_in_out) != CONFIG_VSP_VPA_SNPU_BUFFER_SIZE * sizeof(SNPU_FLOAT)) {
        printf(LOG_TAG"Wrong KWS Model I/O Configuration!\n");
        return -1;
    }

    snpu_task->module_id = 1;
    snpu_task->ops       = (void *)kws_ops_content;
    snpu_task->data      = (void *)kws_cpu_content;
    snpu_task->cmd       = (void *)kws_npu_content;
    snpu_task->tmp_mem   = (void *)kws_tmp_content;
    printf(LOG_TAG"kws_version: %s\n", kws_version);
#endif
    return 0;
}

const char *OwlKwsGetKwsVersion()
{
#ifdef CONFIG_VSP_VPA_EXAMPLE_ENABLE_KWS
    return kws_version;
#else
    return NULL;
#endif
}

void *OwlKwsGetSnpuOutBuffer(void *snpu_buffer)
{
#ifdef CONFIG_VSP_VPA_EXAMPLE_ENABLE_KWS
    return (void *)((struct kws_in_out*)snpu_buffer)->Model_rnn_out;
#else
    return NULL;
#endif
}

void *OwlKwsGetSnpuFeatsBuffer(void *snpu_buffer)
{
#ifdef CONFIG_VSP_VPA_EXAMPLE_ENABLE_KWS
    return (void *)((struct kws_in_out*)snpu_buffer)->Feats;
#else
    return NULL;
#endif
}

void *OwlKwsGetSnpuStateBuffer(void *snpu_buffer)
{
#ifdef CONFIG_VSP_VPA_EXAMPLE_ENABLE_KWS
    return (void *)((struct kws_in_out*)snpu_buffer)->State_c0;
#else
    return NULL;
#endif
}

unsigned int OwlKwsGetSnpuFeatsDim()
{
#if defined CONFIG_VSP_VPA_EXAMPLE_ENABLE_KWS
    return 984;
#else
    return 0;
#endif
}

unsigned int OwlKwsGetSnpuStateDim()
{
#if defined CONFIG_VSP_VPA_EXAMPLE_ENABLE_KWS
    return 180*8;
#else
    return 0;
#endif
}

