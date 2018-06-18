/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_kws.h: KWS related process
 *
 */

#ifndef __VSP_KWS_H__
#define __VSP_KWS_H__

int VspDoCtcPrepare(VSP_CONTEXT *context);
int VspDoCtcCheck(VSP_CONTEXT *context);
int VspDoCtcScorePrepare();
int VspDoCtcScore(VSP_CONTEXT *context, unsigned char *kws_index);
int VspInitCtcUserKwsLabel(void *param_addr, unsigned int param_size);
int VspFreeCtcUserKwsLabel();

#endif /* __VSP_KWS_H__ */
