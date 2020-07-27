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
#include <vsp_param.h>

#include <base/base_reg.h>
#include <base/base_printf.h>
#include <base/base_mcu.h>
#include <base/base_snpu.h>
#include <base/base_otp.h>

#include <vsp/vsp_process.h>
#include <vsp/vsp_helper.h>

#include "vsp_algorithm.h"
#include "owl_kws.h"

//=================================================================================================
unsigned char sr[64] = {0};

int VspInitialize(VSP_CONTEXT_HEADER *context_header)
{
#ifdef CONFIG_VSP_VPA_EXAMPLE_ENABLE_KWS
    VspDoCtcScorePrepare();
#endif
    return 0;
}

int VspCleanUp(void)
{
    // writeback all dcache to prohibit DSP access DDR later.
#ifdef CONFIG_VSP_VPA_EXAMPLE_ENABLE_KWS
    VspFreeCtcUserKwsLabel();
#endif
    xthal_dcache_all_writeback();
    return 0;
}

int VspHandleException(int execption)
{
    return 0;
}

static void _VspGetOtpInfo(VSP_PARAM *vsp_param)
{
    if (vsp_param->param.key.buff_size != 56) {
        printf ("Invalid param_addr\n");
        printf("\n(>﹏<) Verify Signature Failed!! (>﹏<)\n\n");
        while(1);
    }

    // Get signature
    memcpy ((void *)sr, (void *)(vsp_param->param.key.buff_addr), 56);
    unsigned int dsp_key = OtpGetValue(OTP_DSP_KEY_LOW);
    sr[56 + 0] = (char)(dsp_key >>  0) & 0xff;
    sr[56 + 1] = (char)(dsp_key >>  8) & 0xff;
    sr[56 + 2] = (char)(dsp_key >> 16) & 0xff;
    sr[56 + 3] = (char)(dsp_key >> 24) & 0xff;
    dsp_key = OtpGetValue(OTP_DSP_KEY_HIGH);
    sr[56 + 4] = (char)(dsp_key >>  0) & 0xff;
    sr[56 + 5] = (char)(dsp_key >>  8) & 0xff;
    sr[56 + 6] = (char)(dsp_key >> 16) & 0xff;
    sr[56 + 7] = (char)(dsp_key >> 24) & 0xff;

    // Get ChipID
    unsigned int public_id_low = OtpGetValue(OTP_PUBLIC_ID_LOW);
    unsigned int public_id_high = OtpGetValue(OTP_PUBLIC_ID_HIGH);
}

int VspSetParam(void *param_addr, unsigned int param_size)
{
    if (!param_addr) {
        printf ("Invalid param_addr\n");
        return -1;
    }

#ifdef CONFIG_VSP_VPA_EXAMPLE_ENABLE_KWS
    VspInitCtcUserKwsLabel(param_addr, param_size);
#endif

    xthal_dcache_region_invalidate(param_addr, param_size);
    VSP_PARAM *vsp_param = (VSP_PARAM *)param_addr;
    switch (vsp_param->type) {
        case VSP_PARAM_TYPE_OTP_KEY:
            _VspGetOtpInfo(vsp_param);
            break;

        default:
            break;
    }

    return 0;
}

//=================================================================================================

int VspProcessActive(VSP_CONTEXT *context)
{
    int result = 0;
    result |= VspProcessInvalidateMicBuffer(context);
    result |= VspProcessInvalidateRefBuffer(context);
    // Software AGC
#ifdef CONFIG_VSP_VPA_EXAMPLE_ENABLE_AGC
    result |= VspDoSoftAgc(context);
#endif
    // AEC
#ifdef CONFIG_VSP_VPA_EXAMPLE_ENABLE_AEC
    result |= VspDoAec(context);
#endif
    // VAD
#ifdef CONFIG_VSP_VPA_EXAMPLE_ENABLE_VAD
    result |= VspDoVad(context);
#endif
    // Beamforming
#ifdef CONFIG_VSP_VPA_EXAMPLE_ENABLE_BEAMFORMING
    result |= VspDoBeamforming(context);
#endif
    // LogFBanks Features
#ifdef CONFIG_VSP_VPA_EXAMPLE_ENABLE_FEATURES
    result |= VspDoLogFbank(context);
#endif
    // Kws
#ifdef CONFIG_VSP_VPA_EXAMPLE_ENABLE_KWS
    // Send out SNPU tasks
    result |= VspDoSnpuTask(context);

    // Send last kws result
    result |= VspUpdateKws(context);
#endif
    result |= VspProcessWritebackMicBuffer(context);

    return result;
}

//=================================================================================================

int VspProcessStandby(VSP_CONTEXT *context)
{
    int result = 0;
    result |= VspProcessInvalidateMicBuffer(context);
    // Software AGC
#ifdef CONFIG_VSP_VPA_EXAMPLE_ENABLE_AGC
    result |= VspDoSoftAgc(context);
#endif
    // DOA
#ifdef CONFIG_VSP_VPA_EXAMPLE_ENABLE_DOA
    result |= VspDoDoa(context);
#endif
    // VAD
#ifdef CONFIG_VSP_VPA_EXAMPLE_ENABLE_VAD
    result |= VspDoVad(context);
#endif
    // Beamforming
#ifdef CONFIG_VSP_VPA_EXAMPLE_ENABLE_BEAMFORMING
    result |= VspDoBeamforming(context);
#endif
    // LogFBanks Features
#ifdef CONFIG_VSP_VPA_EXAMPLE_ENABLE_FEATURES
    result |= VspDoLogFbank(context);
#endif
    // Wakeup word
#ifdef CONFIG_VSP_VPA_EXAMPLE_ENABLE_KWS
    // Send out SNPU tasks
    result |= VspDoSnpuTask(context);

    // Send last kws result
    result |= VspUpdateKws(context);
#endif
    return result;
}

//=================================================================================================

int VspProcessTalking(VSP_CONTEXT *context)
{
#ifdef CONFIG_VSP_VPA_ENABLE_TALKING
/*
    TODO:
*/
#endif
    return 0;
}

//=================================================================================================

int VspSnpuCallback(unsigned int module_id, unsigned int state, void *private_data)
{
#ifdef CONFIG_VSP_VPA_EXAMPLE_ENABLE_KWS
    VSP_CONTEXT *context = (VSP_CONTEXT *)private_data;
    xthal_dcache_region_invalidate(context->snpu_buffer, context->ctx_header->snpu_buffer_size * sizeof(SNPU_FLOAT));
    unsigned char kws_index = 0;
    VspDoCtcScore(context, &kws_index);
    return VspSetKws(kws_index);
#else
    return -1;
#endif
}
