/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_kws_model.h: KWS Model
 *
 */

#ifndef __VSP_KWS_MODEL_H__
#define __VSP_KWS_MODEL_H__

#include <base/base_snpu.h>

int OwlKwsInitSnpuTask(SNPU_TASK *snpu_task);
const char *OwlKwsGetKwsVersion();
void *OwlKwsGetSnpuOutBuffer(void *snpu_buffer);
void *OwlKwsGetSnpuFeatsBuffer(void *snpu_buffer);
void *OwlKwsGetSnpuStateBuffer(void *snpu_buffer);
unsigned int OwlKwsGetSnpuFeatsDim();
unsigned int OwlKwsGetSnpuStateDim();

#endif
