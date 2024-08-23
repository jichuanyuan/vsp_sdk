/* Voice Signal Preprocess
 * Copyright (C) 2001-2023 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_process.c: TOP of VSP algorithm library.
 *
 */

#include <autoconf.h>

#include <xtensa/config/core.h>

#include <stdlib.h>
#include <string.h>
#include <math.h>

#include <vsp_context.h>

#include <base/base_reg.h>
#include <base/base_printf.h>
#include <base/base_mcu.h>
#include <base/base_snpu.h>

#include <vsp/vsp_process.h>
#include <vsp/vsp_helper.h>
#include <vsp/vsp_attr.h>

#include <vsp_algorithm.h>

//=================================================================================================

XIP_TEXT_ATTR int VspInitialize(VSP_CONTEXT_HEADER *context_header)
{
    VspDoExampleInit(context_header);
    return 0;
}

XIP_TEXT_ATTR int VspCleanUp(void)
{
    VspDoExampleDone();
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

IRAM0_TEXT_ATTR int VspProcessActive(VSP_CONTEXT *context)
{
    int result = 0;
    int output_index = 0;
    result |= VspProcessInvalidateMicBuffer(context);
    result |= VspProcessInvalidateRefBuffer(context);
    result |= VspProcessInvalidateRxBuffer(context);

#ifdef CONFIG_VSP_VPA_ENABLE_TX_EXAMPLE
    result |= VspDoTxExampleProc(context, &output_index);
#endif

#ifdef CONFIG_VSP_VPA_ENABLE_RX_EXAMPLE
    result |= VspDoRxExampleProc(context, &output_index);
#endif

#ifdef CONFIG_VSP_VPA_ENABLE_OUTPUT_MIC_REF_RX_DATA
    result |= VspCopyMicRefRxChannelToOut(context, output_index);
#endif

#ifdef CONFIG_VSP_VPA_COPY_OUTPUT_CHANNEL_TO_SPK
#ifdef CONFIG_VSP_VPA_COPY_OUTPUT_CHANNEL_TO_SPK_INDEX_L
    int spk_l = CONFIG_VSP_VPA_COPY_OUTPUT_CHANNEL_TO_SPK_INDEX_L;
#else
    int spk_l = 0;
#endif
#ifdef CONFIG_VSP_VPA_COPY_OUTPUT_CHANNEL_TO_SPK_INDEX_R
    int spk_r = CONFIG_VSP_VPA_COPY_OUTPUT_CHANNEL_TO_SPK_INDEX_L;
#else
    int spk_r = 0;
#endif
    result |= VspCopyOutChannelToSpk(context, spk_l, spk_r); // Spk
#endif

#ifdef CONFIG_VSP_VPA_I2S_OUTPUT_6_CHANNEL_16K_DATA
    result |= VspDoI2sOutput6Channel16kData(context);
#endif

#ifdef CONFIG_VSP_OUT_INTERLACED
    result |= VSPDoOutputInterlaced(context);
#endif

    result |= VspProcessWritebackMicBuffer(context);

    return result;
}

//=================================================================================================

IRAM0_TEXT_ATTR int VspProcessStandby(VSP_CONTEXT *context)
{
    return 0;
}

//=================================================================================================

IRAM0_TEXT_ATTR int VspProcessTalking(VSP_CONTEXT *context)
{
    return 0;
}

//=================================================================================================

IRAM0_TEXT_ATTR int VspProcessTest(VSP_CONTEXT *context)
{
    return 0;
}

//=================================================================================================

int VspSnpuCallback(unsigned int module_id, unsigned int state, void *private_data)
{
    return 0;
}

void VspFreeModemResources(void)
{
}

