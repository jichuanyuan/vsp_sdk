/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED! 
 *
 * base_printf.h: Support printf on UART
 *
 */

#ifndef __BASE_PRINTF_H__
#define __BASE_PRINTF_H__

#include <autoconf.h>

#ifdef CONFIG_DSP_ENABLE_PRINTF

#ifdef __cplusplus
extern "C"{
#endif

# ifdef CONFIG_DSP_ENABLE_UART_PRINTF

void DspUartInit();
#define DspLogInit DspUartInit

int DspUartPrintf(char *fmt, ...);
#  ifdef CONFIG_DSP_ENABLE_NORMAL_PRINTF
#define printf DspUartPrintf
#  else
#define printf(...)
#  endif

#  ifdef CONFIG_DSP_ENABLE_U_PRINTF
#define u_printf DspUartPrintf
#  else
#define u_printf(...)
#  endif

# endif

# ifdef CONFIG_DSP_ENABLE_HOST_PRINTF

void DspHostInit();
#define DspLogInit DspHostInit

void DspHostPrintf(char *fmt, ...);
#  ifdef CONFIG_DSP_ENABLE_NORMAL_PRINTF
#define printf DspHostPrintf
#  else
#define printf(...)
#  endif

#  ifdef CONFIG_DSP_ENABLE_U_PRINTF
#define u_printf DspHostPrintf
#  else
#define u_printf(...)
#  endif

# endif

#ifdef __cplusplus
}
#endif

#else

#define u_printf(...)
#define printf(...)
#define DspLogInit() while(0)

#endif

#endif  /* __BASE_PRINTF_H__ */

