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

#include "vsp_kws_model.h"

#include "vsp_kws_model_v2_rc1_nre.h"
//#include "vsp_kws_model_v2_rc0_nre.h"
//#include "vsp_kws_model_v1_nre.h"

#define LOG_TAG "[KWS]"

int VspKwsModelInitSnpuTask(SNPU_TASK *snpu_task)
{
    if (sizeof(struct kws_in_out) !=
        (CONFIG_VSP_KWS_MODEL_INPUT_DIM + CONFIG_VSP_KWS_MODEL_STATE_SIZE + CONFIG_VSP_KWS_MODEL_OUTPUT_DIM) * sizeof(SNPU_FLOAT)) {
        printf(LOG_TAG"Wrong KWS Model I/O Configuration!\n");
        return -1;
    }

    snpu_task->version  = compile_version;
    snpu_task->ops      = MCU_TO_DEV(kws_ops_content);
    snpu_task->data     = MCU_TO_DEV(kws_cpu_content);
    snpu_task->cmd      = MCU_TO_DEV(kws_npu_content);
    snpu_task->tmp_mem  = MCU_TO_DEV(kws_tmp_content);
    printf(LOG_TAG"kws_version: %s\n", kws_version);
    return 0;
}
