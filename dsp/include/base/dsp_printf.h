/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED! 
 *
 * dsp_printf.h: Support printf on UART
 *
 */

#ifndef __DSP_PRINTF_H__
#define __DSP_PRINTF_H__

#include <autoconf.h>

#ifdef CONFIG_DSP_ENABLE_PRINTF

#   ifdef CONFIG_DSP_ENABLE_UART_PRINTF

void DspUartInit();
#define DspLogInit DspUartInit

int DspUartPrintf(char *fmt, ...);
#define printf DspUartPrintf

#   endif

#   ifdef CONFIG_DSP_ENABLE_HOST_PRINTF

void DspHostInit();
#define DspLogInit DspHostInit

void DspHostPrintf(char *fmt, ...);
#define printf DspHostPrintf

#   endif

#else

#define printf(...)
#define DspLogInit() while(0)

#endif

#endif  /* __DSP_PRINTF_H__ */

