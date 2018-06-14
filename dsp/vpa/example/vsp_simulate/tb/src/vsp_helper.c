/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_helper.c: some helper functions for process a context
 *
 */

#include <stdlib.h>
#include <stdio.h>
#include <xtensa/config/core.h>
#include "vsp_helper.h"

int VspProcessInvalidateMicBuffer(VSP_CONTEXT *context)
{
    VSP_CONTEXT_HEADER *ctx_header  = context->ctx_header;
    int frame_num_per_context       = ctx_header->frame_num_per_context;
    int frame_length                = sizeof(short) * ctx_header->frame_length * ctx_header->sample_rate / 1000;
    int frame_num_per_channel       = ctx_header->frame_num_per_channel;
    int frame_length_per_channel    = frame_length * frame_num_per_channel;
    int current_frame_index         = context->frame_index % frame_num_per_channel;
    
    for (int i = 0; i < ctx_header->mic_num; i++) {
        void *mic_buffer = (void *)ctx_header->mic_buffer + i * frame_length_per_channel + current_frame_index * frame_length;
        xthal_dcache_region_invalidate(mic_buffer, frame_num_per_context * frame_length);
    }
    
    return 0;
}

int VspProcessWritebackMicBuffer(VSP_CONTEXT *context)
{
    VSP_CONTEXT_HEADER *ctx_header  = context->ctx_header;
    int frame_num_per_context       = ctx_header->frame_num_per_context;
    int frame_length                = sizeof(short) * ctx_header->frame_length * ctx_header->sample_rate / 1000;
    int frame_num_per_channel       = ctx_header->frame_num_per_channel;
    int frame_length_per_channel    = frame_length * frame_num_per_channel;
    int current_frame_index         = context->frame_index % frame_num_per_channel;
    
    for (int i = 0; i < ctx_header->mic_num; i++) {
        void *mic_buffer = (void *)ctx_header->mic_buffer + i * frame_length_per_channel + current_frame_index * frame_length;
        xthal_dcache_region_writeback(mic_buffer, frame_num_per_context * frame_length);
    }
    
    return 0;
}

int VspProcessInvalidateRefBuffer(VSP_CONTEXT *context)
{
    VSP_CONTEXT_HEADER *ctx_header  = context->ctx_header;
    int frame_num_per_context       = ctx_header->frame_num_per_context;
    int frame_length                = sizeof(short) * ctx_header->frame_length * ctx_header->sample_rate / 1000;
    int frame_num_per_channel       = ctx_header->frame_num_per_channel;
    int frame_length_per_channel    = frame_length * frame_num_per_channel;
    int current_frame_index         = context->frame_index % frame_num_per_channel;
    
    for (int i = 0; i < ctx_header->ref_num; i++) {
        void *ref_buffer = (void *)ctx_header->mic_buffer + i * frame_length_per_channel + current_frame_index * frame_length;
        xthal_dcache_region_invalidate(ref_buffer, frame_num_per_context * frame_length);
    }
    
    return 0;
}

int VspProcessWritebackRefBuffer(VSP_CONTEXT *context)
{
    
    return 0;
}

short * VspProcessGetMicFrame(VSP_CONTEXT *context, unsigned int channel_num, unsigned int frame_index)
{
    VSP_CONTEXT_HEADER *ctx_header  = context->ctx_header;
    int frame_length                = ctx_header->frame_length * ctx_header->sample_rate / 1000;
    int frame_num_per_channel       = ctx_header->frame_num_per_channel;
    int frame_length_per_channel    = frame_length * frame_num_per_channel;
    int current_frame_index         = context->frame_index % frame_num_per_channel;
    short *mic_frame_buffer         = NULL;
   
    if (current_frame_index + frame_index < 0) return NULL;
    mic_frame_buffer = ctx_header->mic_buffer + channel_num * frame_length_per_channel + (current_frame_index + frame_index) * frame_length;
    
    return mic_frame_buffer;
}

short * VspProcessGetMicFrame16Khz(VSP_CONTEXT *context, unsigned int channel_num, unsigned int frame_index)
{
    VSP_CONTEXT_HEADER *ctx_header  = context->ctx_header;
    int frame_length                = ctx_header->frame_length * 16000 / 1000;
    int frame_num_per_channel       = ctx_header->frame_num_per_channel;
    int frame_length_per_channel    = frame_length * frame_num_per_channel;
    int current_frame_index         = context->frame_index % frame_num_per_channel;
    short *mic_frame_buffer         = NULL;
   
    if (current_frame_index + frame_index < 0) return NULL;
    mic_frame_buffer = ctx_header->mic_16k_buffer + channel_num * frame_length_per_channel + (current_frame_index + frame_index) * frame_length;
    
    return mic_frame_buffer;
}
short * VspProcessGetRefFrame(VSP_CONTEXT *context, unsigned int channel_num, unsigned int frame_index)
{
    VSP_CONTEXT_HEADER *ctx_header  = context->ctx_header;
    int frame_length                = ctx_header->frame_length * ctx_header->sample_rate / 1000;
    int frame_num_per_channel       = ctx_header->frame_num_per_channel;
    int frame_length_per_channel    = frame_length * frame_num_per_channel;
    int current_frame_index         = context->frame_index % frame_num_per_channel;
    short *ref_frame_buffer         = NULL;
    
    if (current_frame_index + frame_index < 0) return NULL;
    ref_frame_buffer = ctx_header->ref_buffer + channel_num * frame_length_per_channel + (current_frame_index + frame_index) * frame_length;
    
    return ref_frame_buffer;
}

// b = 0.982635498046875  -1.965270996093750   0.982635498046875
// a = 1.000000000000000  -1.964965820312500   0.965576171875000
// Fstop: 100 Hz
int VspProcessFilterDC(VSP_CONTEXT *context)
{
    VSP_CONTEXT_HEADER *ctx_header  = context->ctx_header;
    int frame_num_per_context       = ctx_header->frame_num_per_context;
    int frame_length                = ctx_header->frame_length * ctx_header->sample_rate / 1000;
    short *valid_mic_buffer         = NULL;
    // Q = 14
    // a = 1        -1.965      0.96558
    // b = 0.98264  -1.9653     0.98264
    short a2 = -32194;
    short a3 = 15820;
    short b1 = 16099;
    short b2 = -32199;
    short b3 = 16099;
    static int s1[8] = {0,};
    static int s2[8] = {0,};
    int x = 0;
    int y = 0;

    if (ctx_header->mic_num > 8) {
        printf ("MIC_NUM is config error!\n");
        return 0;
    }

    for (int i = 0; i < ctx_header->mic_num; i++) {
        valid_mic_buffer = VspProcessGetMicFrame(context, i, 0);
        for(int j = 0; j < frame_num_per_context * frame_length; j++) {
            x = valid_mic_buffer[j];
            y = (b1 * x + s1[i]) / 16384;
            s1[i] = b2 * x + s2[i] - a2 * y;
            s2[i] = b3 * x - a3 * y;
            valid_mic_buffer[j] = (short) y;
        }
    }

    return 0;
}

int VspProcessFilter4K(VSP_CONTEXT *context)
{
    VSP_CONTEXT_HEADER *ctx_header  = context->ctx_header;
    int frame_num_per_context       = ctx_header->frame_num_per_context;
    int frame_length                = ctx_header->frame_length * ctx_header->sample_rate / 1000;
    short *valid_mic_buffer         = NULL;
    // Q = 14
    // a = 1.0000   -0.6202    0.2404
    // b = 0.4652   -0.9303    0.4652
    short a2 = -1508;
    short a3 = 2836;
    short b1 = 5182;
    short b2 = -10364;
    short b3 = 5182;
    static int s1[8] = {0,};
    static int s2[8] = {0,};
    int x = 0;
    int y = 0;

    if (ctx_header->mic_num > 8) {
        printf ("MIC_NUM is config error!\n");
        return 0;
    }

    for (int i = 0; i < ctx_header->mic_num; i++) {
        valid_mic_buffer = VspProcessGetMicFrame(context, i, 0);
        for(int j = 0; j < frame_num_per_context * frame_length; j++) {
            x = valid_mic_buffer[j];
            y = (b1 * x + s1[i]) / 16384;
            s1[i] = b2 * x + s2[i] - a2 * y;
            s2[i] = b3 * x - a3 * y;
            valid_mic_buffer[j] = (short) y;
        }
    }

    return 0;
}
void * VspMalloc(unsigned int size)
{
    return NULL;
}

void VspFree(void *ptr)
{
    
}
