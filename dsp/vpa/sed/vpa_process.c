/* Voice Signal Preprocess
 * Copyright (C) 2001-2024 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_process.c: TOP of VSP algorithm library.
 *
 */

#include <autoconf.h>

#include <stdlib.h>
#include <string.h>

#include <vsp_context.h>

#include <base/base_reg.h>
#include <base/base_printf.h>
#include <base/base_snpu.h>

#include <vsp/vsp_process.h>
#include <vsp/vsp_helper.h>

#include <xtensa/config/core.h>

#include "vpa_algorithm.h"

//=================================================================================================

int VspInitialize(VSP_CONTEXT_HEADER *context_header)
{
    VpaSedInit(context_header);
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
    VpaSedProcess(context);

    VpaSedResultUpdate(context);

    VSPDoOutputInterlaced(context);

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
    return VpaSedModelCallback(module_id, state, private_data);
}
