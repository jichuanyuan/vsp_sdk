#
# Voice Signal Preprocess
# Copyright (C) 2001-2021 NationalChip Co., Ltd
# ALL RIGHTS RESERVED!
#
# Makefile: extern adc driver
#
#=================================================================================#

ifeq ($(CONFIG_BOARD_EXTERN_ADC_AD85030), y)
    dev_objs += drivers/extern_adc/adc_ad85030.o
else ifeq ($(CONFIG_BOARD_EXTERN_ADC_AD82584f), y)
	dev_objs += drivers/extern_adc/adc_ad82584f.o
else ifeq ($(CONFIG_BOARD_EXTERN_ADC_ES7243), y)
    dev_objs += drivers/extern_adc/adc_es7243.o
else ifeq ($(CONFIG_BOARD_EXTERN_ADC_ES7243E), y)
	dev_objs += drivers/extern_adc/adc_es7243e.o
endif
