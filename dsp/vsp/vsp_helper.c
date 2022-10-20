/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_helper.c: some helper functions for process a context
 *
 */

#include <autoconf.h>

#include <stdlib.h>
#include <string.h>
#include <xtensa/config/core.h>

#include <vsp/vsp_helper.h>

#include <base/base_printf.h>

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
        void *ref_buffer = (void *)ctx_header->ref_buffer + i * frame_length_per_channel + current_frame_index * frame_length;
        xthal_dcache_region_invalidate(ref_buffer, frame_num_per_context * frame_length);
    }

    return 0;
}

int VspProcessWritebackRefBuffer(VSP_CONTEXT *context)
{

    return 0;
}

int VspProcessInvalidateSpkBuffer(VSP_CONTEXT *context)
{
    VSP_CONTEXT_HEADER *ctx_header  = context->ctx_header;
    int frame_num_per_context       = ctx_header->frame_num_per_context;
    int frame_length                = sizeof(short) * ctx_header->frame_length * ctx_header->sample_rate / 1000;
    int frame_num_per_channel       = ctx_header->frame_num_per_channel;
    int frame_length_per_channel    = frame_length * frame_num_per_channel;
    int current_frame_index         = context->frame_index % frame_num_per_channel;

    for (int i = 0; i < ctx_header->spk_num; i++) {
        void *spk_buffer = (void *)ctx_header->spk_buffer + i * frame_length_per_channel + current_frame_index * frame_length;
        xthal_dcache_region_invalidate(spk_buffer, frame_num_per_context * frame_length);
    }
    xthal_dcache_region_invalidate(ctx_header->spk_buffer, ctx_header->spk_buffer_size);

    return 0;
}

int VspProcessWritebackSpkBuffer(VSP_CONTEXT *context)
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

short * VspProcessGetOutFrame(VSP_CONTEXT *context, unsigned int channel_num, unsigned int frame_index)
{
    VSP_CONTEXT_HEADER *ctx_header  = context->ctx_header;
    int frame_length                = ctx_header->frame_length * ctx_header->sample_rate / 1000;
    int frame_num_per_context       = ctx_header->frame_num_per_context;
    short *out_frame_buffer         = NULL;

    if (frame_index < 0) return NULL;
    out_frame_buffer = context->out_buffer + channel_num * frame_num_per_context * frame_length + frame_index * frame_length;

    return out_frame_buffer;
}

short * VspProcessGetSpkFrame(VSP_CONTEXT *context, unsigned int channel_num, unsigned int frame_index)
{
    VSP_CONTEXT_HEADER *ctx_header  = context->ctx_header;
    int frame_length                = ctx_header->frame_length * ctx_header->sample_rate / 1000;
    int frame_num_per_channel       = ctx_header->frame_num_per_channel;
    int frame_length_per_channel    = frame_length * frame_num_per_channel;
    int current_frame_index         = context->frame_index % frame_num_per_channel;
    short *spk_frame_buffer         = NULL;

    if (current_frame_index + frame_index < 0) return NULL;
    spk_frame_buffer = ctx_header->spk_buffer + channel_num * frame_length_per_channel + (current_frame_index + frame_index) * frame_length;

    return spk_frame_buffer;
}

VSP_CONTEXT * VspProcessGetContext(const VSP_CONTEXT *context, unsigned int index)
{
    VSP_CONTEXT_HEADER *ctx_header  = context->ctx_header;
    unsigned int context_num        = ctx_header->ctx_num;
    unsigned int ctx_size           = ctx_header->ctx_size;
    unsigned int curr_index         = index % context_num;
    void *ctx_buffer                = ctx_header->ctx_buffer;

    return (VSP_CONTEXT *)((unsigned int)ctx_buffer + curr_index * ctx_size);
}

//=================================================================================================

int VspCopyMicChannelToOut(VSP_CONTEXT *context, int src_mic_index, int dst_out_index)
{
    VSP_CONTEXT_HEADER *ctx_header = context->ctx_header;

    SAMPLE *src_data = NULL;
    SAMPLE *dst_data = NULL;
    int mic_num = ctx_header->mic_num;
    int out_num = ctx_header->out_num;
    int frame_sample_num            = ctx_header->frame_length * ctx_header->sample_rate / 1000;
    int context_sample_num          = frame_sample_num * ctx_header->frame_num_per_context;
    int context_sample_length       = context_sample_num * sizeof(SAMPLE);


    if(src_mic_index < mic_num)
        src_data = VspProcessGetMicFrame(context, src_mic_index, 0);
    else
        return -1;

    if (dst_out_index < out_num)
        dst_data = context->out_buffer + (context_sample_num * dst_out_index);
    else
        return -1;

    if (!(src_data || dst_data))
        return -1;

    memcpy(dst_data, src_data, context_sample_length);
    xthal_dcache_region_writeback(dst_data, context_sample_length);

    return 0;
}

int VspCopyRefChannelToOut(VSP_CONTEXT *context, int src_ref_index, int dst_out_index)
{
    VSP_CONTEXT_HEADER *ctx_header = context->ctx_header;

    SAMPLE *src_data = NULL;
    SAMPLE *dst_data = NULL;
    int ref_num = ctx_header->ref_num;
    int out_num = ctx_header->out_num;
    int frame_sample_num            = ctx_header->frame_length * ctx_header->sample_rate / 1000;
    int context_sample_num          = frame_sample_num * ctx_header->frame_num_per_context;
    int context_sample_length       = context_sample_num * sizeof(SAMPLE);

    if(src_ref_index < ref_num)
        src_data = VspProcessGetRefFrame(context, src_ref_index, 0);
    else
        return -1;

    if (dst_out_index < out_num)
        dst_data = context->out_buffer + (context_sample_num * dst_out_index);
    else
        return -1;

    if (!(src_data || dst_data))
        return -1;

    memcpy(dst_data, src_data, context_sample_length);
    xthal_dcache_region_writeback(dst_data, context_sample_length);

    return 0;
}

int VspCopySpkChannelToOut(VSP_CONTEXT *context, int src_spk_index, int dst_out_index)
{
    VSP_CONTEXT_HEADER *ctx_header = context->ctx_header;

    SAMPLE *src_data = NULL;
    SAMPLE *dst_data = NULL;
    int spk_num = ctx_header->spk_num;
    int out_num = ctx_header->out_num;
    int frame_sample_num            = ctx_header->frame_length * ctx_header->sample_rate / 1000;
    int context_sample_num          = frame_sample_num * ctx_header->frame_num_per_context;
    int context_sample_length       = context_sample_num * sizeof(SAMPLE);

    if(src_spk_index < spk_num)
        src_data = VspProcessGetSpkFrame(context, src_spk_index, 0);
    else
        return -1;

    if (dst_out_index < out_num)
        dst_data = context->out_buffer + (context_sample_num * dst_out_index);
    else
        return -1;

    if (!(src_data || dst_data))
    return -1;

    memcpy(dst_data, src_data, context_sample_length);
    xthal_dcache_region_writeback(dst_data, context_sample_length);

    return 0;
}

int VspCopyOutChannelToOut(VSP_CONTEXT *context, int src_out_index, int dst_out_index)
{
    VSP_CONTEXT_HEADER *ctx_header = context->ctx_header;

    SAMPLE *src_data = NULL;
    SAMPLE *dst_data = NULL;
    int out_num = ctx_header->out_num;
    int frame_sample_num            = ctx_header->frame_length * ctx_header->sample_rate / 1000;
    int context_sample_num          = frame_sample_num * ctx_header->frame_num_per_context;
    int context_sample_length       = context_sample_num * sizeof(SAMPLE);

    if(src_out_index < out_num)
        src_data = VspProcessGetOutFrame(context, src_out_index, 0);
    else
        return -1;

    if (dst_out_index < out_num)
        dst_data = context->out_buffer + (context_sample_num * dst_out_index);
    else
        return -1;

    if (!(src_data || dst_data))
        return -1;

    memcpy(dst_data, src_data, context_sample_length);
    xthal_dcache_region_writeback(dst_data, context_sample_length);

    return 0;
}

//=================================================================================================

int VspCopyChannelData(VSP_CONTEXT *context, int src_ch_index, int dst_ch_index)
{
    VSP_CONTEXT_HEADER *ctx_header  = context->ctx_header;

    SAMPLE *src_data = NULL;
    SAMPLE *dst_data = NULL;
    int ch_num = ctx_header->mic_num;
    if (src_ch_index < ch_num && !src_data)
        src_data = VspProcessGetMicFrame(context, src_ch_index, 0);
    else
        src_ch_index -= ch_num;
    if (dst_ch_index < ch_num && !dst_data)
        dst_data = VspProcessGetMicFrame(context, dst_ch_index, 0);
    else
        dst_ch_index -= ch_num;

    ch_num = ctx_header->ref_num;
    if (src_ch_index < ch_num && !src_data)
        src_data = VspProcessGetRefFrame(context, src_ch_index, 0);
    else
        src_ch_index -= ch_num;
    if (dst_ch_index < ch_num && !dst_data)
        dst_data = VspProcessGetRefFrame(context, dst_ch_index, 0);
    else
        dst_ch_index -= ch_num;

    ch_num = ctx_header->spk_num;
    if (src_ch_index < ch_num && !src_data)
        src_data = VspProcessGetSpkFrame(context, src_ch_index, 0);
    else
        src_ch_index -= ch_num;
    if (dst_ch_index < ch_num && !dst_data)
        dst_data = VspProcessGetSpkFrame(context, dst_ch_index, 0);
    else
        dst_ch_index -= ch_num;

    ch_num = ctx_header->out_num;
    int frame_sample_num            = ctx_header->frame_length * ctx_header->sample_rate / 1000;
    int context_sample_num          = frame_sample_num * ctx_header->frame_num_per_context;
    if (src_ch_index < ch_num && !src_data)
        src_data = context->out_buffer + (context_sample_num * src_ch_index);
    else if (!src_data)
        //printf("%s|%d: src_ch_index error %d\n", __FUNCTION__, __LINE__, src_ch_index);
        return -1;
    if (dst_ch_index < ch_num && !dst_data)
        dst_data = context->out_buffer + (context_sample_num * dst_ch_index);
    else if (!dst_data)
        return -1;
        //printf("%s|%d: dst_ch_index error %d\n", __FUNCTION__, __LINE__, dst_ch_index);

    if (!(src_data || dst_data)) return -1;

    memcpy(dst_data, src_data, context_sample_num * sizeof(SAMPLE));
    xthal_dcache_region_writeback(dst_data, context_sample_num * sizeof(SAMPLE));

    return 0;
}

int VspSwapChannelData(VSP_CONTEXT *context, int src_ch_index, int dst_ch_index)
{
    VSP_CONTEXT_HEADER *ctx_header  = context->ctx_header;

    SAMPLE *src_data = NULL;
    SAMPLE *dst_data = NULL;
    int ch_num = ctx_header->mic_num;
    if (src_ch_index < ch_num && !src_data)
        src_data = VspProcessGetMicFrame(context, src_ch_index, 0);
    else
        src_ch_index -= ch_num;
    if (dst_ch_index < ch_num && !dst_data)
        dst_data = VspProcessGetMicFrame(context, dst_ch_index, 0);
    else
        dst_ch_index -= ch_num;

    ch_num = ctx_header->ref_num;
    if (src_ch_index < ch_num && !src_data)
        src_data = VspProcessGetRefFrame(context, src_ch_index, 0);
    else
        src_ch_index -= ch_num;
    if (dst_ch_index < ch_num && !dst_data)
        dst_data = VspProcessGetRefFrame(context, dst_ch_index, 0);
    else
        dst_ch_index -= ch_num;

    ch_num = ctx_header->spk_num;
    if (src_ch_index < ch_num && !src_data)
        src_data = VspProcessGetSpkFrame(context, src_ch_index, 0);
    else
        src_ch_index -= ch_num;
    if (dst_ch_index < ch_num && !dst_data)
        dst_data = VspProcessGetSpkFrame(context, dst_ch_index, 0);
    else
        dst_ch_index -= ch_num;

    ch_num = ctx_header->out_num;
    int frame_sample_num            = ctx_header->frame_length * ctx_header->sample_rate / 1000;
    int context_sample_num          = frame_sample_num * ctx_header->frame_num_per_context;
    if (src_ch_index < ch_num && !src_data)
        src_data = context->out_buffer + (context_sample_num * src_ch_index);
    else if (!src_data)
        return -1;
//        printf(LOG_TAG"%s|%d: src_ch_index error %d\n", __FUNCTION__, __LINE__, src_ch_index);
    if (dst_ch_index < ch_num && !dst_data)
        dst_data = context->out_buffer + (context_sample_num * dst_ch_index);
    else if (!dst_data)
        return -1;
//        printf(LOG_TAG"%s|%d: dst_ch_index error %d\n", __FUNCTION__, __LINE__, dst_ch_index);

    if (!(src_data || dst_data)) return -1;

#if 0
//    SAMPLE temp_buffer[context_sample_num];
    SAMPLE *temp_buffer = (SAMPLE*)malloc(context_sample_num * sizeof(SAMPLE));
    if (!temp_buffer)
        printf(LOG_TAG"Line:%d malloc error: %dB\n", __LINE__, context_sample_num * sizeof(SAMPLE));
    memcpy(temp_buffer, src_data, context_sample_num * sizeof(SAMPLE));
    memcpy(src_data, dst_data, context_sample_num * sizeof(SAMPLE));
    xthal_dcache_region_writeback(src_data, context_sample_num * sizeof(SAMPLE));
    memcpy(dst_data, temp_buffer, context_sample_num * sizeof(SAMPLE));
    xthal_dcache_region_writeback(dst_data, context_sample_num * sizeof(SAMPLE));

    if (temp_buffer)
        free(temp_buffer);
#else

    SAMPLE ttt = 0;
    for (int i=0; i < context_sample_num; ++i) {
        ttt         = src_data[i];
        src_data[i] = dst_data[i];
        dst_data[i] = ttt;
    }
    xthal_dcache_region_writeback(src_data, context_sample_num * sizeof(SAMPLE));
    xthal_dcache_region_writeback(dst_data, context_sample_num * sizeof(SAMPLE));
#endif


    return 0;
}

int VspSetChannelData(VSP_CONTEXT *context, int src_ch_index, char data)
{
    VSP_CONTEXT_HEADER *ctx_header  = context->ctx_header;

    SAMPLE *src_data = NULL;
    // SAMPLE *dst_data = NULL;
    int ch_num = ctx_header->mic_num;
    if (src_ch_index < ch_num && !src_data)
        src_data = VspProcessGetMicFrame(context, src_ch_index, 0);
    else
        src_ch_index -= ch_num;

    ch_num = ctx_header->ref_num;
    if (src_ch_index < ch_num && !src_data)
        src_data = VspProcessGetRefFrame(context, src_ch_index, 0);
    else
        src_ch_index -= ch_num;

    ch_num = ctx_header->spk_num;
    if (src_ch_index < ch_num && !src_data)
        src_data = VspProcessGetRefFrame(context, src_ch_index, 0);
    else
        src_ch_index -= ch_num;

    ch_num = ctx_header->out_num;
    int frame_sample_num            = ctx_header->frame_length * ctx_header->sample_rate / 1000;
    int context_sample_num          = frame_sample_num * ctx_header->frame_num_per_context;
    if (src_ch_index < ch_num && !src_data)
        src_data = context->out_buffer + (context_sample_num * src_ch_index);
    else if (!src_data)
        return -1;
    // printf(LOG_TAG"%s|%d: src_ch_index error %d\n", __FUNCTION__, __LINE__, src_ch_index);

    if (!src_data) return -1;


    xthal_dcache_region_invalidate(src_data, context_sample_num * sizeof(short));
    memset(src_data, data, context_sample_num * sizeof(SAMPLE));
    xthal_dcache_region_writeback(src_data, context_sample_num * sizeof(SAMPLE));

    return 0;
}

//=================================================================================================

int VSPDoOutputInterlaced(VSP_CONTEXT *context, int skip_channel_num)
{
    VSP_CONTEXT_HEADER *ctx_header  = context->ctx_header;

    // Sample Num
    int frame_sample_num            = ctx_header->frame_length * ctx_header->sample_rate / 1000;
    int context_sample_num          = frame_sample_num * ctx_header->frame_num_per_context;

    // Channel Number
    int output_channel_num          = CONFIG_VSP_OUT_NUM - skip_channel_num; // 最后一个通道不作处理
    // int expected_channel_num        = CONFIG_VSP_OUT_INTERLACED_NUM;
    int expected_channel_num        = CONFIG_VSP_OUT_INTERLACED_NUM > output_channel_num ? output_channel_num : CONFIG_VSP_OUT_INTERLACED_NUM;

    // Buffer
    short *input_buffer[CONFIG_VSP_OUT_NUM]          = {NULL};
    short temp_buffer[CONFIG_VSP_OUT_NUM][context_sample_num];

    for (int i = 0; i < expected_channel_num; i++) {
        input_buffer[i] = context->out_buffer + i * context_sample_num;
        xthal_dcache_region_invalidate(input_buffer[i], context_sample_num * sizeof(SAMPLE));
        memcpy(temp_buffer[i], input_buffer[i], context_sample_num * sizeof(SAMPLE));
        input_buffer[i] = temp_buffer[i];
    }
    short *out_buffer               = (short *)context->out_buffer;
    // Copy Data
    if (ctx_header->out_interlaced) {
        // Interlace copy
        for (int j = 0; j < context_sample_num; j++) {
            for (int k = 0; k < expected_channel_num; k++) {
                *out_buffer = *input_buffer[k];
                out_buffer++;
                input_buffer[k]++;
            }
        }
    }
    xthal_dcache_region_writeback(context->out_buffer, expected_channel_num * context_sample_num * sizeof(short));
    return 0;
}

//=================================================================================================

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

int VspProcessFilterDCFloat(VSP_CONTEXT *context)
{
    VSP_CONTEXT_HEADER *ctx_header  = context->ctx_header;
    int frame_num_per_context       = ctx_header->frame_num_per_context;
    int frame_length                = ctx_header->frame_length * ctx_header->sample_rate / 1000;
    short *valid_mic_buffer         = NULL;
    // Q = 14
    // a = 1        -1.965      0.96558
    // b = 0.98264  -1.9653     0.98264
    float a2 = -1.965 ;
    float a3 = 0.96558;
    float b1 = 0.98264;
    float b2 = -1.9653;
    float b3 = 0.98264;
    static float s1[8] = {0,};
    static float s2[8] = {0,};
    float x = 0;
    float y = 0;

    if (ctx_header->mic_num > 8) {
        printf ("MIC_NUM is config error!\n");
        return 0;
    }

    for (int i = 0; i < ctx_header->mic_num; i++) {
        valid_mic_buffer = VspProcessGetMicFrame(context, i, 0);
        for(int j = 0; j < frame_num_per_context * frame_length; j++) {
            x = valid_mic_buffer[j];
            y = (b1 * x + s1[i]);
            s1[i] = b2 * x + s2[i] - a2 * y;
            s2[i] = b3 * x - a3 * y;
            valid_mic_buffer[j] = (short) y;
        }
    }

    return 0;
}

// Fstop: 400 Hz 不建议使用
int VspProcessFilterLowFreFloat(VSP_CONTEXT *context)
{
    VSP_CONTEXT_HEADER *ctx_header  = context->ctx_header;
    int frame_num_per_context       = ctx_header->frame_num_per_context;
    int frame_length                = ctx_header->frame_length * ctx_header->sample_rate / 1000;
    short *valid_mic_buffer         = NULL;
    // Q = 14
    // a = 1        -1.965      0.96558
    // b = 0.98264  -1.9653     0.98264
    float a2 = -1.7786 ;
    float a3 = 0.8008;
    float b1 = 0.8949;
    float b2 = -1.7897;
    float b3 = 0.8949;
    static float s1[8] = {0,};
    static float s2[8] = {0,};
    float x = 0;
    float y = 0;

    if (ctx_header->mic_num > 8) {
        printf ("MIC_NUM is config error!\n");
        return 0;
    }

    for (int i = 0; i < ctx_header->mic_num; i++) {
        valid_mic_buffer = VspProcessGetMicFrame(context, i, 0);
        // printf ("valid_mic_buffer: %x\n", valid_mic_buffer);
        for(int j = 0; j < frame_num_per_context * frame_length; j++) {
            x = valid_mic_buffer[j];
            y = (b1 * x + s1[i]);
            s1[i] = b2 * x + s2[i] - a2 * y;
            s2[i] = b3 * x - a3 * y;
            valid_mic_buffer[j] = (short) y;
            // float y = (b1 * x + b)
        }
    }

    return 0;
}
//=================================================================================================

void * VspMalloc(unsigned int size)
{
    return NULL;
}

void VspFree(void *ptr)
{

}

//=================================================================================================

#define E_BIT_WIDTH (5)
#define D_BIT_WIDTH (10)

unsigned short VspFloat32ToFloat16(const unsigned int in_data)
{
    const int e_bit_width = 5; // 16bits中有e_bit_width指数位
    const int d_bit_width = 15 - e_bit_width; // 16bits中有d_bit_width小数位
    unsigned int s, e, d; // 符号位， 指数位， 小数位
    int e_out, d_out;
    unsigned short out_data;
    unsigned char round_bit;

    s = (in_data & 0x80000000) >> 31;
    e = (in_data & 0x7f800000) >> 23;
    d = (in_data & 0x007fffff);
    e_out = e - (1 << 7) + (1 << (e_bit_width - 1));
    d_out = (d >> (23 - d_bit_width));
    round_bit = ((d >> (23 - d_bit_width - 1)) & 1);
    if (e_out < 0) // overflow
        out_data = (s << 15) | 0;
    else if (e_out >= (1 << e_bit_width) - 1) // overflow
        out_data = (s << 15) | 0x7fff;
    else
        out_data = (s << 15) | (((e_out << d_bit_width) | d_out) + round_bit);

    return out_data;
}

void VspFloat32ArrayToFloat16Array(const unsigned int *in_data, unsigned short *out_data, const unsigned int num)
{
    for (int i = 0; i < num; i++)
        out_data[i] = VspFloat32ToFloat16(in_data[i]);
}

unsigned int VspFloat16toFloat32(const unsigned short in_data)
{
    int e_bit_width = 5; // 16bits中有5bits指数位
    unsigned int s, e, d; // 符号位， 指数位， 小数位
    int e_out, d_out;

    s = (in_data & 0x8000) >> 15;
    e = (in_data >> (15 - e_bit_width)) & ((1 << e_bit_width) - 1);
    d = (in_data & ((1 << (15 - e_bit_width)) - 1));
    if (e == 0 && d == 0) { // float 0.0: 0
        e_out = 0;
        d_out = 0;
    } else if (e == (1 << e_bit_width) - 1) { // overflow
        e_out = 0xff;
        d_out = 0;
    } else {
        e_out = e + (1 << 7) - (1 << (e_bit_width - 1));
        d_out = d << (e_bit_width + 8);
    }
    return (s << 31) | (e_out << 23) | d_out;
}

void VspFloat16ArrayToFloat32Array(const unsigned short *in_data, unsigned int *out_data, const unsigned int num)
{
    for (int i = 0; i < num; i ++)
        out_data[i] = VspFloat16toFloat32(in_data[i]);
}
