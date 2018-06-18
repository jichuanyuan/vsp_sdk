/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_algorithm.h: Algorithm Link Code
 *
 */

#ifndef __VSP_ALGORITHM_H__
#define __VSP_ALGORITHM_H__

#include <vsp_context.h>

int VspPrintContexInfo(VSP_CONTEXT *context);
int VspMicBufferDcacheRegionInvalidate(VSP_CONTEXT *context);
int VspMicBufferDcacheRegionWriteback(VSP_CONTEXT *context);

int VspDoAec(VSP_CONTEXT *context);
int VspDoDoa(VSP_CONTEXT *context);
int VspDoVad(VSP_CONTEXT *context);
int VspDoBeamforming(VSP_CONTEXT *context);

int VspDoSoftAgc(VSP_CONTEXT *context);
int VspDoLogFbank40(VSP_CONTEXT *context);
int VspDoLogFbank123(VSP_CONTEXT *context);
int VspDoLogFbankM2N(VSP_CONTEXT *context);

int VspDoSnpuTask(VSP_CONTEXT *context);
int VspUpdateKws(VSP_CONTEXT *context);
int VspSetKws(int kws_index);

#endif  /* __VSP_ALGORITHM_H__ */

