/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_process.c: TOP of VSP algorithm library.
 *
 */

#include <autoconf.h>

#include <xtensa/config/core.h>

#include <stdlib.h>
#include <string.h>

#include <vsp_context.h>

#include <base/dsp_base.h>
#include <base/dsp_printf.h>

#include <vsp/vsp_process.h>
#include <vsp/vsp_helper.h>

//=================================================================================================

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

//=================================================================================================

int VspProcessActive(VSP_CONTEXT *context)
{
    return 0;
}

//=================================================================================================

int VspProcessStandby(VSP_CONTEXT *context)
{
    return 0;
}

//=================================================================================================

int VspProcessTalking(VSP_CONTEXT *context)
{
    return 0;
}

//=================================================================================================

int VspProcessTest(VSP_CONTEXT *context)
{
    return 0;
}

//=================================================================================================

int VspSnpuCallback(unsigned int module_id, unsigned int state, void *private_data)
{
    return 0;
}

