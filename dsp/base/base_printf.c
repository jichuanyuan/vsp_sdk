/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * uart_printf.c: Support printf on UART
 *
 */

#include <xtensa/config/core.h>

#include <stdarg.h>
#include <stdio.h>

#include <vsp_message.h>

#include <base_addr.h>

#include <base/base_reg.h>
#include <base/base_printf.h>
#include <base/base_mcu.h>

//=================================================================================================

#define UART_PRINTF_BUFFER_SIZE 1024

static char s_printf_buffer[UART_PRINTF_BUFFER_SIZE];

#ifdef CONFIG_DSP_ENABLE_UART_PRINTF

void DspUartInit()
{
    DspWriteReg(UART_REG_BASE + 0x00, 0x000);
#if defined(CONFIG_DSP_FREQUENCE_200M)
    DspWriteReg(UART_REG_BASE + 0x0c, 200000000 / 16 / 115200);
#elif defined(CONFIG_DSP_FREQUENCE_150M)
    DspWriteReg(UART_REG_BASE + 0x0c, 150000000 / 16 / 115200);
#elif defined(CONFIG_DSP_FREQUENCE_100M)
    DspWriteReg(UART_REG_BASE + 0x0c, 100000000 / 16 / 115200);
#elif defined(CONFIG_DSP_FREQUENCE_297M)
    DspWriteReg(UART_REG_BASE + 0x0c, 297000000 / 16 / 115200);
#elif defined(CONFIG_DSP_FREQUENCE_300M)
    DspWriteReg(UART_REG_BASE + 0x0c, 300000000 / 16 / 115200);
#elif defined(CONFIG_DSP_FREQUENCE_396M)
    DspWriteReg(UART_REG_BASE + 0x0c, 396000000 / 16 / 115200);
#elif defined(CONFIG_DSP_FREQUENCE_390M)
    DspWriteReg(UART_REG_BASE + 0x0c, 390000000 / 16 / 115200);
#elif defined(CONFIG_DSP_FREQUENCE_400M)
    DspWriteReg(UART_REG_BASE + 0x0c, 400000000 / 16 / 115200);
#elif defined(CONFIG_DSP_FREQUENCE_516M)
    DspWriteReg(UART_REG_BASE + 0x0c, 516000000 / 16 / 115200);
#endif
    DspWriteReg(UART_REG_BASE + 0x00, 0x600);
}

static void _DspUartPutc(char c)
{
    unsigned int state;
    do {
        state = DspReadReg(UART_REG_BASE + 0x04);
    } while(!((state >> 7) & 0x1));

    DspWriteReg(UART_REG_BASE + 0x08, c);
}

int DspUartPrintf(char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    int n = vsnprintf(s_printf_buffer, UART_PRINTF_BUFFER_SIZE, fmt, args);
    va_end(args);

    for (int i = 0; i < n; i++) {
        if (s_printf_buffer[i] == '\n')
            _DspUartPutc('\r');
        _DspUartPutc(s_printf_buffer[i]);
    }

    return n;
}

#endif

#ifdef CONFIG_DSP_ENABLE_HOST_PRINTF

static unsigned int s_printf_magic = 0;

void DspHostInit()
{

}

void DspHostPrintf(char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    int n = vsnprintf(s_printf_buffer, UART_PRINTF_BUFFER_SIZE, fmt, args);
    va_end(args);
    xthal_dcache_region_writeback(s_printf_buffer, UART_PRINTF_BUFFER_SIZE);

    VSP_MSG_DSP_MCU request;
    request.header.type = VMT_DM_LOG;
    request.header.size = 2;
    request.header.param = 0;
    request.header.magic = s_printf_magic++;
    request.log.addr = s_printf_buffer;
    request.log.size = n;
    McuPostVspMessage((unsigned int *)&request, 3);
    McuWaitMessageDone(1000000);
}

#endif
