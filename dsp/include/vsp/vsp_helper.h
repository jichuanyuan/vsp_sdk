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

int VspProcessInvalidateRxBuffer(VSP_CONTEXT *context);
int VspProcessWritebackRxBuffer(VSP_CONTEXT *context);

short * VspProcessGetMicFrame(VSP_CONTEXT *context, unsigned int channel_num, int frame_index);
short * VspProcessGetRefFrame(VSP_CONTEXT *context, unsigned int channel_num, int frame_index);
short * VspProcessGetRxFrame(VSP_CONTEXT *context, unsigned int channel_num, int frame_index);
short * VspProcessGetOutFrame(VSP_CONTEXT *context, unsigned int channel_num, int frame_index);
short * VspProcessGetSpkFrame(VSP_CONTEXT *context, unsigned int channel_num, int frame_index);

VSP_CONTEXT * VspProcessGetContext(const VSP_CONTEXT *context, unsigned int index);

// ===============================================================================================

#define CIB_MIC0 (0)
#define CIB_REF0 (0)
#define CIB_RX0  (0)
#define CIB_OUT0 (0)

int VspCopyMicChannelToOut(VSP_CONTEXT *context, int src_mic_index, int dst_out_index);
int VspCopyRefChannelToOut(VSP_CONTEXT *context, int src_ref_index, int dst_out_index);
int VspCopyRxChannelToOut(VSP_CONTEXT *context, int src_spk_index, int dst_out_index);
int VspCopyOutChannelToOut(VSP_CONTEXT *context, int src_out_index, int dst_out_index);
int VspCopyMicRefRxChannelToOut(VSP_CONTEXT *context, int dst_out_index);

int VspCopyOutChannelToSpk(VSP_CONTEXT *context, int src_out_index_l, int src_out_index_r);

// ===============================================================================================

#define    CIB_MIC (0)
#define    CIB_REF (CONFIG_MIC_ARRAY_MIC_NUM)
#define    CIB_RX  (CONFIG_MIC_ARRAY_MIC_NUM + CONFIG_VSP_REF_NUM)
#define    CIB_OUT (CONFIG_MIC_ARRAY_MIC_NUM + CONFIG_VSP_REF_NUM + CONFIG_VSP_RX_NUM)

// CHANNEL_INDEX_BASE;
/*
 *  src_ch_index 和 dst_ch_index 从 0 开始，依次是 mic、ref、rx、output
 *  VspCopyChannelData(context, CIB_RX + 0, CIB_OUT + 1); // 拷贝rx0 到 out1
 */
int VspCopyChannelData(VSP_CONTEXT *context, int src_ch_index, int dst_ch_index);
int VspSwapChannelData(VSP_CONTEXT *context, int src_ch_index, int dst_ch_index);
int VspSetChannelData(VSP_CONTEXT *context, int src_ch_index, char data);

// ===============================================================================================

int VSPDoOutputInterlaced(VSP_CONTEXT *context);
int VSPDoSetOutputGain(VSP_CONTEXT *context, unsigned int channel_index, int gain_dB);

// ===============================================================================================

int VspProcessFilterDC(VSP_CONTEXT *context);
int VspProcessFilterDCFloat(VSP_CONTEXT *context);
int VspProcessFilterLowFreFloat(VSP_CONTEXT *context);
int VspProcessFilterLowFreFloatII(VSP_CONTEXT *context);

void * VspMalloc();
void VspFree();

unsigned short VspFloat32ToFloat16(const unsigned int in_data);
void VspFloat32ArrayToFloat16Array(const unsigned int *in_data, unsigned short *out_data, const unsigned int num);
unsigned int VspFloat16toFloat32(const unsigned short in_data);
void VspFloat16ArrayToFloat32Array(const unsigned short *in_data, unsigned int *out_data, const unsigned int num);

int VspSnpuRequest(VSP_CONTEXT *context_addr, unsigned int context_size);
int VspSnpuResponse(VSP_CONTEXT *context_addr, unsigned int context_size);

#endif  /* __VSP_HELPER_H__ */
