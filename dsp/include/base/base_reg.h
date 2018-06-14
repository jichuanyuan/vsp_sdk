/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * dsp_base.h: Support read and write register
 *
 */

#ifndef __BASE_REG_H__
#define __BASE_REG_H__

void DspWriteReg(const unsigned int addr, const unsigned int data);
unsigned int DspReadReg(const unsigned int addr);

#endif  /* __BASE_REG_H__ */
