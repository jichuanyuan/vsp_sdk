/* Voice Signal Preprocess
 * Copyright (C) 2001-2023 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * extern_adc.h: extern DAC drivers
 *
 */

#ifndef __EXTERN_DAC_H__
#define __EXTERN_DAC_H__

/**
@brief Initialize the ES8156 audio codec via I2C.
@param i2c_bus The I2C bus number.
@return int 0 if successful, otherwise an error code. */
int es8156_init(unsigned int i2c_bus);

#endif
