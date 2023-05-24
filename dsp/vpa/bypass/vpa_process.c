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

#include <base/base_reg.h>
#include <base/base_printf.h>

#include <vsp/vsp_process.h>
#include <vsp/vsp_helper.h>

#include <adpcm.h>

//=================================================================================================

static int _DoBypassCopy(VSP_CONTEXT *context)
{
    VSP_CONTEXT_HEADER *ctx_header  = context->ctx_header;
    // Sample Num
    int frame_sample_num            = ctx_header->frame_length * ctx_header->sample_rate / 1000;
    int context_sample_num          = frame_sample_num * ctx_header->frame_num_per_context;
    int channel_sample_num          = frame_sample_num * ctx_header->frame_num_per_channel;

    // Current Input Frame Index
    int current_frame_index         = context->frame_index % ctx_header->frame_num_per_channel;

    // Channel Number
    int input_channel_num           = ctx_header->mic_num + ctx_header->ref_num + ctx_header->rx_num;
    int output_channel_num          = ctx_header->out_num;
    int output_interlaced_num       = CONFIG_VSP_OUT_INTERLACED_NUM;
    int copy_channel_num            = input_channel_num < output_channel_num ? input_channel_num : output_channel_num;

    // Buffer
    SAMPLE *out_buffer               = (short *)context->out_buffer;
    SAMPLE *input_buffer[10]         = {NULL};   // 8 + 2
    for (int i = 0; i < copy_channel_num; i++) {
        input_buffer[i] = ((SAMPLE *)ctx_header->mic_buffer) + current_frame_index * frame_sample_num + i * channel_sample_num;
        xthal_dcache_region_invalidate(input_buffer[i], context_sample_num * sizeof(SAMPLE));
    }

    // Copy Data
    if (ctx_header->out_interlaced) {
        // Interlace copy
        for (int j = 0; j < context_sample_num; j++) {
            for (int k = 0; k < output_interlaced_num; k++) {
                if (k < copy_channel_num) {
                    *out_buffer = *input_buffer[k];
                    out_buffer++;
                    input_buffer[k]++;
                } else {
                    *out_buffer = 0;
                    out_buffer++;
                }
            }
        }
    } else {
        // Direct copy
        for (int k = 0; k < copy_channel_num; k++ ) {
#ifdef CONFIG_VSP_VPA_BYPASS_ENABLE_ADPCM_ENCODE
            Pcm2Adpcm(input_buffer[k], out_buffer, context_sample_num);
#else
            memcpy(out_buffer, input_buffer[k], context_sample_num * sizeof(SAMPLE));
#endif
            out_buffer += context_sample_num;
        }
        memset(out_buffer, 0, (output_channel_num - copy_channel_num) * context_sample_num * sizeof(SAMPLE));
    }

    return 0;
}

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
    _DoBypassCopy(context);
    return 0;
}

//=================================================================================================

int VspProcessStandby(VSP_CONTEXT *context)
{
    _DoBypassCopy(context);
    return 0;
}

//=================================================================================================

int VspProcessTalking(VSP_CONTEXT *context)
{
    _DoBypassCopy(context);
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

