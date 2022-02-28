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

int VspProcessInvalidateMicBuffer(VSP_CONTEXT *context);
int VspProcessWritebackMicBuffer(VSP_CONTEXT *context);

int VspProcessInvalidateRefBuffer(VSP_CONTEXT *context);
int VspProcessWritebackRefBuffer(VSP_CONTEXT *context);

int VspProcessInvalidateSpkBuffer(VSP_CONTEXT *context);
int VspProcessWritebackSpkBuffer(VSP_CONTEXT *context);

short * VspProcessGetMicFrame(VSP_CONTEXT *context, unsigned int channel_num, unsigned int frame_index);
short * VspProcessGetRefFrame(VSP_CONTEXT *context, unsigned int channel_num, unsigned int frame_index);
short * VspProcessGetOutFrame(VSP_CONTEXT *context, unsigned int channel_num, unsigned int frame_index);
short * VspProcessGetSpkFrame(VSP_CONTEXT *context, unsigned int channel_num, unsigned int frame_index);

VSP_CONTEXT * VspProcessGetContext(const VSP_CONTEXT *context, unsigned int index);

int VspProcessFilterDC(VSP_CONTEXT *context);

void * VspMalloc();
void VspFree();

unsigned short VspFloat32ToFloat16(const unsigned int in_data);
void VspFloat32ArrayToFloat16Array(const unsigned int *in_data, unsigned short *out_data, const unsigned int num);
unsigned int VspFloat16toFloat32(const unsigned short in_data);
void VspFloat16ArrayToFloat32Array(const unsigned short *in_data, unsigned int *out_data, const unsigned int num);

int VspSnpuRequest(VSP_CONTEXT *context_addr, unsigned int context_size);
int VspSnpuResponse(VSP_CONTEXT *context_addr, unsigned int context_size);

#endif  /* __VSP_HELPER_H__ */
