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

short * VspProcessGetMicFrame(VSP_CONTEXT *context, unsigned int channel_num, int frame_index);
short * VspProcessGetRefFrame(VSP_CONTEXT *context, unsigned int channel_num, int frame_index);
short * VspProcessGetRxFrame(VSP_CONTEXT *context, unsigned int channel_num, int frame_index);
short * VspProcessGetOutFrame(VSP_CONTEXT *context, unsigned int channel_num, int frame_index);
short * VspProcessGetSpkFrame(VSP_CONTEXT *context, unsigned int channel_num, int frame_index);

#endif  /* __VSP_HELPER_H__ */
