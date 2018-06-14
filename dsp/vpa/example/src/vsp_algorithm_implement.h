/* Algorithm implement
 * Copyright (C) 1991-2017 Nationalchip Co., Ltd
 *
 * vsp_algorithm_implement.h
 *
 */
#ifndef __VSP_ALGORITHM_IMPLEMENT__
#define __VSP_ALGORITHM_IMPLEMENT__

#include <vsp_context.h>

int VspPrintContexInfo(VSP_CONTEXT *context);
int VspMicBufferDcacheRegionInvalidate(VSP_CONTEXT *context);
int VspMicBufferDcacheRegionWriteback(VSP_CONTEXT *context);
int VspDoAec(VSP_CONTEXT *context);
int VspDoDoa(VSP_CONTEXT *context);
int VspDoVad(VSP_CONTEXT *context);
int VspDoBeamforming(VSP_CONTEXT *context);
int VspDoDenoise(VSP_CONTEXT *context);
int VspDoSoftAgc(VSP_CONTEXT *context);
int VspDoLogFbank(VSP_CONTEXT *context);

#endif

