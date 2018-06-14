/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_helper.h: Some helper function for process context
 *
 */

#ifndef __VSP_HELPER_H__
#define __VSP_HELPER_H__

#include <vsp_context.h>

void * VspMalloc();
void VspFree();

int VspProcessInvalidateMicBuffer(VSP_CONTEXT *context);
int VspProcessWritebackMicBuffer(VSP_CONTEXT *context);

int VspProcessInvalidateRefBuffer(VSP_CONTEXT *context);
int VspProcessWritebackRefBuffer(VSP_CONTEXT *context);

short * VspProcessGetMicFrame(VSP_CONTEXT *context, unsigned int channel_num, unsigned int frame_index);
short * VspProcessGetRefFrame(VSP_CONTEXT *context, unsigned int channel_num, unsigned int frame_index);

int VspProcessFilterDC(VSP_CONTEXT *context);
int VspProcessFilter10K(VSP_CONTEXT *context);

#endif  /* __VSP_HELPER_H__ */
