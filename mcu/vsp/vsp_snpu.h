/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_snpu.h: VSP DSP-SNPU Bridge
 *
 */

#ifndef __VSP_SNPU_H__
#define __VSP_SNPU_H__

#include <vsp_message.h>

int VspSnpuInit(void);
int VspSnpuDone(void);
int VspRunSnpuTask(VMB_DM_RUN_SNPU_TASK *task);

#endif /* __VSP_SNPU_H__ */
