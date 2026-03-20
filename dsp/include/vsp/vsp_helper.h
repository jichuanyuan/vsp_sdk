/* Voice Signal Preprocess
 * Copyright (C) 2001-2023 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_helper.h: Some helper function for process context
 *
 */

#ifndef __VSP_HELPER_H__
#define __VSP_HELPER_H__

#include <vsp_context.h>

int VspProcessInvalidateMicBuffer(VSP_CONTEXT *context);
int VspProcessInvalidateNextMicBuffer(VSP_CONTEXT *context);
int VspProcessWritebackMicBuffer(VSP_CONTEXT *context);
int VspProcessWritebackNextMicBuffer(VSP_CONTEXT *context);

int VspProcessInvalidateRefBuffer(VSP_CONTEXT *context);
int VspProcessInvalidateNextRefBuffer(VSP_CONTEXT *context);
int VspProcessWritebackRefBuffer(VSP_CONTEXT *context);
int VspProcessWritebackNextRefBuffer(VSP_CONTEXT *context);

int VspProcessInvalidateRxBuffer(VSP_CONTEXT *context);
int VspProcessWritebackRxBuffer(VSP_CONTEXT *context);

int VspProcessWritebackShareBuffer(VSP_CONTEXT *context);
int VspProcessInvalidateShareBuffer(VSP_CONTEXT *context);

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

/**
 * Copies the microphone reference RX channel to the output.
 *
 * @param context The VSP context.
 * @param dst_out_index The index of the destination output.
 * @return  0 if successful, -1 otherwise.
 */
int VspCopyMicRefRxChannelToOut(VSP_CONTEXT *context, int dst_out_index);

/**
 * Copies the specified output channels to the speaker.
 *
 * @param context - The VSP context.
 * @param src_out_index_l - The index of the left output channel to copy.
 * @param src_out_index_r - The index of the right output channel to copy.
 * @return  0 if successful, -1 otherwise.
 */
int VspCopyOutChannelToSpk(VSP_CONTEXT *context, int src_out_index_l, int src_out_index_r);

/**
 * Copies 6 channel 16k data to 2 channel 48k speaker.
 *
 * @param context The VSP_CONTEXT object.
 * @param l0 The left channel 0 data.
 * @param l1 The left channel 1 data.
 * @param l2 The left channel 2 data.
 * @param r0 The right channel 0 data.
 * @param r1 The right channel 1 data.
 * @param r2 The right channel 2 data.
 * @return 0 if successful, -1 otherwise.
 */
int VspCopy6Channel16kDataTo2Channel48kSpk(VSP_CONTEXT *context, short *l0, short *l1, short *l2, short *r0, short *r1, short *r2);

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

/*
 * set output channel to sine wave
 */
short * VSPSetOutChannelSine(VSP_CONTEXT *context, int out_ch_index, int amplitude, int frequency);

// ===============================================================================================

int VSPDoOutputInterlaced(VSP_CONTEXT *context);
int VSPDoSetOutputGain(VSP_CONTEXT *context, unsigned int channel_index, int gain_dB);

// ===============================================================================================

int VspProcessFilterDC(VSP_CONTEXT *context);
int VspProcessFilterDCFloat(VSP_CONTEXT *context);
int VspProcessFilterLowFreFloat(VSP_CONTEXT *context);
int VspProcessFilterLowFreFloatII(VSP_CONTEXT *context, int src_ch_index);

void * VspMalloc();
void VspFree();

unsigned short VspFloat32ToFloat16(const unsigned int in_data);
void VspFloat32ArrayToFloat16Array(const unsigned int *in_data, unsigned short *out_data, const unsigned int num);
unsigned int VspFloat16toFloat32(const unsigned short in_data);
void VspFloat16ArrayToFloat32Array(const unsigned short *in_data, unsigned int *out_data, const unsigned int num);

int VspSnpuRequest(VSP_CONTEXT *context_addr, unsigned int context_size);
int VspSnpuResponse(VSP_CONTEXT *context_addr, unsigned int context_size);
int VspHeapMonitorInit(void);
int VspHeapMonitorRun(void);

#endif  /* __VSP_HELPER_H__ */
