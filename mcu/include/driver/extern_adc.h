/* Voice Signal Preprocess
 * Copyright (C) 2001-2023 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * extern_adc.h: extern ADC drivers
 *
 */

#ifndef __EXTERN_ADC_H__
#define __EXTERN_ADC_H__

void ad85030_init(unsigned int i2c_bus, unsigned int gpio_reset);
void ad82584f_init(unsigned int i2c_bus,unsigned int gpio_dsp_reset);

/**
@brief Initialize the ES7243E audio codec via I2C.
@param i2c_bus The I2C bus number.
@param device_address The I2C device address of the ES7243E audio codec. (0010 AD2 AD1 AD0)
@param pga_gain The programmable gain amplifier (PGA) gain setting.
        0 – 0dB
        1 – 3dB
        2 – 6dB
        3 – 9dB
        4 – 12dB
        5 – 15dB
        6 – 18dB
        7 – 21dB
        8 – 24dB
        9 – 27dB
        10 – 30dB
        11 – 33dB
        12 – 34.5dB
        13 – 36dB
        14 – 37.5dB
@return 0 if successful, otherwise an error code. */
int es7243e_init(unsigned int i2c_bus, unsigned int device_address, unsigned int pga_gain);

/**
@brief Initialize the ES7243 audio codec via I2C.
@param i2c_bus The I2C bus number.
@param device_address The I2C device address of the ES7243E audio codec. (00100 AD1 AD0)
@return int 0 if successful, otherwise an error code. */
int es7243_init(unsigned int i2c_bus, unsigned int device_address);

void ES7210_ADC(unsigned int i2c_bus, char i2c_addr);

#endif
