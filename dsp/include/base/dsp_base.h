/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * dsp_base.h: Support read and write register
 *
 */

#ifndef __DSP_BASE_H__
#define __DSP_BASE_H__

void DspWriteReg(const unsigned int addr, const unsigned int data);
unsigned int DspReadReg(const unsigned int addr);

#endif  /* __DSP_BASE_H__ */
