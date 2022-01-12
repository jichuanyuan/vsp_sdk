/* Voice Signal Preprocess
 * Copyright (C) 2001-2021 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * gpio.h: extern adc driver
 *
 */

#ifndef __EXTERN_ADC_H__
#define __EXTERN_ADC_H__

void ad85030_init(unsigned int i2c_bus, unsigned int gpio_reset);
void ad82584f_init(unsigned int i2c_bus,unsigned int gpio_dsp_reset);
void es7243e_init(unsigned int i2c_bus);
void es7243_init(unsigned int i2c_bus);

#endif
