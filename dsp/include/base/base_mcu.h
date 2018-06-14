/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * base_mcu.h: Support communication between DSP and MCU
 *
 */

#ifndef __BASE_MCU_H__
#define __BASE_MCU_H__

typedef void (*MCU_VSP_CALLBACK)();
void McuSetVspCallback(MCU_VSP_CALLBACK callback);
void McuEnableVspCallback(int enable);

int McuPostVspMessage(const unsigned int *response, const unsigned int size);
int McuWaitMessageDone(unsigned int try_times);

#endif  /* __BASE_MCU_H__ */
