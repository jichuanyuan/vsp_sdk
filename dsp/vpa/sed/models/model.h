/* Voice Signal Preprocess
 * Copyright (C) 2001-2024 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_kws_model.h: KWS Model
 *
 */

#ifndef __VSP_KWS_MODEL_H__
#define __VSP_KWS_MODEL_H__

#include <base/base_snpu.h>

int SedInitSnpuTask(SNPU_TASK *snpu_task);
const char *SedGetKwsVersion();
void *SedGetSnpuOutBuffer(void *snpu_buffer);
void *SedGetSnpuFeatsBuffer(void *snpu_buffer);
void *SedGetSnpuStateBuffer(void *snpu_buffer);
unsigned int SedGetSnpuFeatsDim();
unsigned int SedGetSnpuStateDim();

#endif
