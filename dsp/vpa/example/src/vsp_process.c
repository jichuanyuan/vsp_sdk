/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_process.c: Process a context
 *
 */

#include <autoconf.h>

#include <xtensa/config/core.h>

#include <stdlib.h>
#include <string.h>

#include <vsp_context.h>

#include <base/base_printf.h>

#include <vsp/vsp_process.h>
#include <vsp/vsp_helper.h>

#include "vsp_algorithm_implement.h"

int VspInitialize(VSP_CONTEXT_HEADER *context_header)
{
    
    return 0;
}

int VspCleanUp(void)
{
    // writeback all dcache to prohibit DSP access DDR later.
    xthal_dcache_all_writeback();
    return 0;
}

int VspHandleException(int execption)
{
    return 0;
}

int VspSetParam(void *param_addr, unsigned int param_size)
{
    return 0;
}

int VspProcessActive(VSP_CONTEXT *context)
{
    int result = 0;

    result |= VspProcessInvalidateMicBuffer(context);
//    result |= VspProcessFilterDC(context);

    // aec
#ifdef CONFIG_VSP_VPA_EXAMPLE_ENABLE_AEC
    result |= VspDoAec(context);
#endif

    // vad
#ifdef CONFIG_VSP_VPA_EXAMPLE_ENABLE_VAD
    result |= VspDoVad(context);
#endif

    // Interlace
#ifdef CONFIG_VSP_VPA_EXAMPLE_ENABLE_INTERLACE
    result |= VspDoInterlace(context);
#endif

    result |= VspProcessWritebackMicBuffer(context);
    return result;
}

int VspProcessStandby(VSP_CONTEXT *context)
{
    int result = 0;

    //VspPrintContexInfo(context);
    result |= VspProcessInvalidateMicBuffer(context);
    result |= VspProcessFilterDC(context);
    result |= VspProcessWritebackMicBuffer(context);

    // vad
#ifdef CONFIG_VSP_VPA_EXAMPLE_ENABLE_VAD
    result |= VspDoVad(context);
#endif

    return result;
}

int VspSnpuCallback(unsigned int state, void *private_data)
{
    return 0;
}


