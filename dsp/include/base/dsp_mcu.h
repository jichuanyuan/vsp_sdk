/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * dsp_mcu.h: Support communication between DSP and MCU
 *
 */

#ifndef __DSP_MCU_H__
#define __DSP_MCU_H__

typedef void (*MCU_VSP_CALLBACK)();
void McuSetVspCallback(MCU_VSP_CALLBACK callback);
void McuEnableVspCallback(int enable);

int McuPostVspMessage(const unsigned int *response, const unsigned int size);
int McuWaitMessageDone(unsigned int try_times);

#endif  /* __DSP_MCU_H__ */
