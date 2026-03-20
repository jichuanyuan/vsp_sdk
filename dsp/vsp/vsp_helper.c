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
#include <math.h>
#include <xtensa/config/core.h>
#include <vsp_context.h>
#include <vsp_param.h>

#include <vsp/vsp_helper.h>

#include <base/base_printf.h>
// #include <hifi4/NatureDSP_types.h>
// #include <hifi4/NatureDSP_Signal.h>

int VspProcessInvalidateMicBuffer(VSP_CONTEXT *context)
{
    VSP_CONTEXT_HEADER *ctx_header  = context->ctx_header;
    int frame_num_per_context       = ctx_header->frame_num_per_context;
    int frame_length                = sizeof(short) * ctx_header->frame_length * ctx_header->sample_rate / 1000;
    int frame_num_per_channel       = ctx_header->frame_num_per_channel;
    int frame_length_per_channel    = frame_length * frame_num_per_channel;
    int current_frame_index         = context->frame_index % frame_num_per_channel;

    for (int i = 0; i < ctx_header->mic_num; i++) {
        void *mic_buffer = (void *)((char *)ctx_header->mic_buffer + i * frame_length_per_channel + current_frame_index * frame_length);
        xthal_dcache_region_invalidate(mic_buffer, frame_num_per_context * frame_length);
    }

    return 0;
}

int VspProcessInvalidateNextMicBuffer(VSP_CONTEXT *context)
{
    VSP_CONTEXT_HEADER *ctx_header  = context->ctx_header;
    int frame_num_per_context       = ctx_header->frame_num_per_context;
    int frame_length                = sizeof(short) * ctx_header->frame_length * ctx_header->sample_rate / 1000;
    int frame_num_per_channel       = ctx_header->frame_num_per_channel;
    int frame_length_per_channel    = frame_length * frame_num_per_channel;
    int current_frame_index         = (context->frame_index + ctx_header->frame_num_per_context) % frame_num_per_channel;

    for (int i = 0; i < ctx_header->mic_num; i++) {
        void *mic_buffer = (void *)((char *)ctx_header->mic_buffer + i * frame_length_per_channel + current_frame_index * frame_length);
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
        void *mic_buffer = (void *)((char *)ctx_header->mic_buffer + i * frame_length_per_channel + current_frame_index * frame_length);
        xthal_dcache_region_writeback(mic_buffer, frame_num_per_context * frame_length);
    }

    return 0;
}

int VspProcessWritebackNextMicBuffer(VSP_CONTEXT *context)
{
    VSP_CONTEXT_HEADER *ctx_header  = context->ctx_header;
    int frame_num_per_context       = ctx_header->frame_num_per_context;
    int frame_length                = sizeof(short) * ctx_header->frame_length * ctx_header->sample_rate / 1000;
    int frame_num_per_channel       = ctx_header->frame_num_per_channel;
    int frame_length_per_channel    = frame_length * frame_num_per_channel;
    int current_frame_index         = (context->frame_index + ctx_header->frame_num_per_context) % frame_num_per_channel;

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
        void *ref_buffer = (void *)((char *)ctx_header->ref_buffer + i * frame_length_per_channel + current_frame_index * frame_length);
        xthal_dcache_region_invalidate(ref_buffer, frame_num_per_context * frame_length);
    }

    return 0;
}

int VspProcessInvalidateNextRefBuffer(VSP_CONTEXT *context)
{
    VSP_CONTEXT_HEADER *ctx_header  = context->ctx_header;
    int frame_num_per_context       = ctx_header->frame_num_per_context;
    int frame_length                = sizeof(short) * ctx_header->frame_length * ctx_header->sample_rate / 1000;
    int frame_num_per_channel       = ctx_header->frame_num_per_channel;
    int frame_length_per_channel    = frame_length * frame_num_per_channel;
    int current_frame_index         = (context->frame_index + ctx_header->frame_num_per_context) % frame_num_per_channel;

    for (int i = 0; i < ctx_header->ref_num; i++) {
        void *ref_buffer = (void *)((char *)ctx_header->ref_buffer + i * frame_length_per_channel + current_frame_index * frame_length);
        xthal_dcache_region_invalidate(ref_buffer, frame_num_per_context * frame_length);
    }

    return 0;
}

int VspProcessWritebackRefBuffer(VSP_CONTEXT *context)
{
    VSP_CONTEXT_HEADER *ctx_header  = context->ctx_header;
    int frame_num_per_context       = ctx_header->frame_num_per_context;
    int frame_length                = sizeof(short) * ctx_header->frame_length * ctx_header->sample_rate / 1000;
    int frame_num_per_channel       = ctx_header->frame_num_per_channel;
    int frame_length_per_channel    = frame_length * frame_num_per_channel;
    int current_frame_index         = context->frame_index % frame_num_per_channel;

    for (int i = 0; i < ctx_header->ref_num; i++) {
        void *ref_buffer = (void *)((char *)ctx_header->ref_buffer + i * frame_length_per_channel + current_frame_index * frame_length);
        xthal_dcache_region_writeback(ref_buffer, frame_num_per_context * frame_length);
    }

    return 0;
}

int VspProcessWritebackNextRefBuffer(VSP_CONTEXT *context)
{
    VSP_CONTEXT_HEADER *ctx_header  = context->ctx_header;
    int frame_num_per_context       = ctx_header->frame_num_per_context;
    int frame_length                = sizeof(short) * ctx_header->frame_length * ctx_header->sample_rate / 1000;
    int frame_num_per_channel       = ctx_header->frame_num_per_channel;
    int frame_length_per_channel    = frame_length * frame_num_per_channel;
    int current_frame_index         = (context->frame_index + ctx_header->frame_num_per_context) % frame_num_per_channel;

    for (int i = 0; i < ctx_header->ref_num; i++) {
        void *ref_buffer = (void *)ctx_header->ref_buffer + i * frame_length_per_channel + current_frame_index * frame_length;
        xthal_dcache_region_writeback(ref_buffer, frame_num_per_context * frame_length);
    }

    return 0;
}

int VspProcessInvalidateRxBuffer(VSP_CONTEXT *context)
{
    VSP_CONTEXT_HEADER *ctx_header  = context->ctx_header;
    int frame_num_per_context       = ctx_header->frame_num_per_context;
    int frame_length                = sizeof(short) * ctx_header->frame_length * ctx_header->sample_rate / 1000;
    int frame_num_per_channel       = ctx_header->frame_num_per_channel;
    int current_frame_index         = context->frame_index % frame_num_per_channel;

    void *rx_buffer = (void *)((char *)ctx_header->rx_buffer + current_frame_index * frame_length * ctx_header->rx_num);
    xthal_dcache_region_invalidate(rx_buffer, ctx_header->rx_num * frame_num_per_context * frame_length);

    return 0;
}

int VspProcessWritebackShareBuffer(VSP_CONTEXT *context)
{
    VSP_CONTEXT_HEADER *ctx_header  = context->ctx_header;
    if (ctx_header->share_buffer == NULL || ctx_header->share_buffer_size == 0)
        return -1;

    xthal_dcache_region_writeback(ctx_header->share_buffer, ctx_header->share_buffer_size);

    return 0;
}

int VspProcessInvalidateShareBuffer(VSP_CONTEXT *context)
{
    VSP_CONTEXT_HEADER *ctx_header  = context->ctx_header;
    if (ctx_header->share_buffer == NULL || ctx_header->share_buffer_size == 0)
        return -1;

    xthal_dcache_region_invalidate(ctx_header->share_buffer, ctx_header->share_buffer_size);

    return 0;
}

short * VspProcessGetMicFrame(VSP_CONTEXT *context, unsigned int channel_num, int frame_index)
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

short * VspProcessGetRefFrame(VSP_CONTEXT *context, unsigned int channel_num, int frame_index)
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

short * VspProcessGetOutFrame(VSP_CONTEXT *context, unsigned int channel_num, int frame_index)
{
    VSP_CONTEXT_HEADER *ctx_header  = context->ctx_header;
    int frame_length                = ctx_header->frame_length * ctx_header->sample_rate / 1000;
    int frame_num_per_context       = ctx_header->frame_num_per_context;
    short *out_frame_buffer         = NULL;

    if (frame_index < 0) return NULL;
    out_frame_buffer = context->out_buffer + channel_num * frame_num_per_context * frame_length + frame_index * frame_length;

    return out_frame_buffer;
}

short * VspProcessGetRxFrame(VSP_CONTEXT *context, unsigned int channel_num, int frame_index)
{
    VSP_CONTEXT_HEADER *ctx_header  = context->ctx_header;
    int frame_length                = ctx_header->frame_length * ctx_header->sample_rate / 1000;
    int frame_num_per_channel       = ctx_header->frame_num_per_channel;
    int current_frame_index         = context->frame_index % frame_num_per_channel;
    short *rx_frame_buffer          = NULL;

    if (current_frame_index + frame_index < 0) return NULL;
    rx_frame_buffer = ctx_header->rx_buffer + (current_frame_index + frame_index) * ctx_header->rx_num * frame_length;

    return rx_frame_buffer;
}

short * VspProcessGetSpkFrame(VSP_CONTEXT *context, unsigned int channel_num, int frame_index)
{
    VSP_CONTEXT_HEADER *ctx_header  = context->ctx_header;
    int frame_length                = ctx_header->frame_length * ctx_header->sample_rate / 1000;
    int frame_num_per_channel       = ctx_header->frame_num_per_channel;
    int current_frame_index         = context->frame_index % frame_num_per_channel;
    short *spk_frame_buffer         = NULL;

    if (current_frame_index + frame_index < 0) return NULL;
    spk_frame_buffer = ctx_header->spk_buffer + (current_frame_index + frame_index) * ctx_header->spk_num * frame_length;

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

int VspCopyRxChannelToOut(VSP_CONTEXT *context, int src_rx_index, int dst_out_index)
{
    VSP_CONTEXT_HEADER *ctx_header = context->ctx_header;

    SAMPLE *src_data = NULL;
    SAMPLE *dst_data = NULL;
    int rx_num = ctx_header->rx_num;
    int out_num = ctx_header->out_num;
    int frame_sample_num            = ctx_header->frame_length * ctx_header->sample_rate / 1000;
    int context_sample_num          = frame_sample_num * ctx_header->frame_num_per_context;
    int context_sample_length       = context_sample_num * sizeof(SAMPLE);

    if(src_rx_index < rx_num)
        src_data = VspProcessGetRxFrame(context, 0, 0);
    else
        return -1;

    if (dst_out_index < out_num)
        dst_data = context->out_buffer + (context_sample_num * dst_out_index);
    else
        return -1;

    if (!(src_data || dst_data))
    return -1;

    if (ctx_header->rx_num == 2) {
        for (int i = 0; i < context_sample_num; i++) {
            dst_data[i] = src_data[i*2+src_rx_index];
        }
    }
    else if (ctx_header->rx_num == 1) {
        memcpy(dst_data, src_data, context_sample_length);
    }


    xthal_dcache_region_writeback(dst_data, context_sample_length);

    return 0;
}

int VspCopyMicRefRxChannelToOut(VSP_CONTEXT *context, int dst_out_index)
{
    VSP_CONTEXT_HEADER *ctx_header = context->ctx_header;

    unsigned int mic_num = ctx_header->mic_num;
    unsigned int ref_num = ctx_header->ref_num;
    unsigned int rx_num  = ctx_header->rx_num;

    for (int i = 0; i < mic_num; i++) {
        VspCopyMicChannelToOut(context, i, dst_out_index+i);
    }

    for (int i = 0; i < ref_num; i++) {
        VspCopyRefChannelToOut(context, i, dst_out_index+mic_num+i);
    }

    for (int i = 0; i < rx_num; i++) {
        VspCopyRxChannelToOut(context, i, dst_out_index+mic_num+ref_num+i);
    }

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

int VspCopyOutChannelToSpk(VSP_CONTEXT *context, int src_out_index_l, int src_out_index_r)
{
    VSP_CONTEXT_HEADER *ctx_header = context->ctx_header;

    SAMPLE *src_data_l = NULL;
    SAMPLE *src_data_r = NULL;
    SAMPLE *dst_data   = NULL;
    int out_num = ctx_header->out_num;
    int spk_num = ctx_header->spk_num;
    int frame_sample_num            = ctx_header->frame_length * ctx_header->sample_rate / 1000;
    int context_sample_num          = frame_sample_num * ctx_header->frame_num_per_context;
    int context_sample_length       = context_sample_num * sizeof(SAMPLE);

    if (src_out_index_l < out_num && src_out_index_r < out_num) {
        src_data_l = context->out_buffer + (context_sample_num * src_out_index_l);
        src_data_r = context->out_buffer + (context_sample_num * src_out_index_r);
    }
    else
        return -1;

    dst_data = VspProcessGetSpkFrame(context, 0, 0);

    if (!(src_data_l || src_data_r || dst_data))
        return -1;

    if (spk_num == 2) {
        for (int i = 0; i < context_sample_num; i++) {
            dst_data[i*2]   = src_data_l[i];
            dst_data[i*2+1] = src_data_r[i];
        }
        xthal_dcache_region_writeback(dst_data, context_sample_length*2);

    } else if (spk_num == 1) {
        memcpy(dst_data, src_data_l, context_sample_length);
        xthal_dcache_region_writeback(dst_data, context_sample_length);
    } else {
        return -1;
    }

    return 0;
}

int VspCopy6Channel16kDataTo2Channel48kSpk(VSP_CONTEXT *context, short *l0, short *l1, short *l2, short *r0, short *r1, short *r2)
{
    VSP_CONTEXT_HEADER *ctx_header = context->ctx_header;

    if (ctx_header->spk_num < 6)
        return -1;

    SAMPLE *dst_data = NULL;
    int frame_sample_num            = ctx_header->frame_length * ctx_header->sample_rate / 1000;
    int context_sample_num          = frame_sample_num * ctx_header->frame_num_per_context;
    int context_sample_length       = context_sample_num * sizeof(SAMPLE);

    dst_data = VspProcessGetSpkFrame(context, 0, 0);

    if (!dst_data)
        return -1;

    for (int j = 0; j < context_sample_num; j++)
    {
        if (l0 != NULL)
            dst_data[6 * j] = l0[j] | 0x1;
        else
            dst_data[6 * j] = 0x1;

        if (r0 != NULL)
            dst_data[6 * j + 1] = r0[j] | 0x1;
        else
            dst_data[6 * j + 1] = 0x1;

        if (l1 != NULL)
            dst_data[6 * j + 2] = l1[j] & ~0x1;
        else
            dst_data[6 * j + 2] = 0x0;

        if (r1 != NULL)
            dst_data[6 * j + 3] = r1[j] & ~0x1;
        else
            dst_data[6 * j + 3] = 0x0;

        if (l2 != NULL)
            dst_data[6 * j + 4] = l2[j] & ~0x1;
        else
            dst_data[6 * j + 4] = 0x0;

        if (r2 != NULL)
            dst_data[6 * j + 5] = r2[j] & ~0x1;
        else
            dst_data[6 * j + 5] = 0x0;
    }
    xthal_dcache_region_writeback(dst_data, context_sample_length*6);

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

    ch_num = ctx_header->rx_num;
    if (src_ch_index < ch_num && !src_data)
        src_data = VspProcessGetRxFrame(context, src_ch_index, 0);
    else
        src_ch_index -= ch_num;
    if (dst_ch_index < ch_num && !dst_data)
        dst_data = VspProcessGetRxFrame(context, dst_ch_index, 0);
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

    ch_num = ctx_header->rx_num;
    if (src_ch_index < ch_num && !src_data)
        src_data = VspProcessGetRxFrame(context, src_ch_index, 0);
    else
        src_ch_index -= ch_num;
    if (dst_ch_index < ch_num && !dst_data)
        dst_data = VspProcessGetRxFrame(context, dst_ch_index, 0);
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

    ch_num = ctx_header->rx_num;
    if (src_ch_index < ch_num && !src_data)
        src_data = VspProcessGetRxFrame(context, src_ch_index, 0);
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

int VSPDoOutputInterlaced(VSP_CONTEXT *context)
{
    VSP_CONTEXT_HEADER *ctx_header  = context->ctx_header;

    // Sample Num
    int frame_sample_num            = ctx_header->frame_length * ctx_header->sample_rate / 1000;
    int context_sample_num          = frame_sample_num * ctx_header->frame_num_per_context;

    // Channel Number
    int interlaced_channel_num      = CONFIG_VSP_OUT_INTERLACED_NUM;

    // Buffer
    short *input_buffer[CONFIG_VSP_OUT_NUM] = {NULL};
    short temp_buffer[CONFIG_VSP_OUT_NUM][context_sample_num];

    for (int i = 0; i < interlaced_channel_num; i++) {
        input_buffer[i] = context->out_buffer + i * context_sample_num;
        memcpy(temp_buffer[i], input_buffer[i], context_sample_num * sizeof(SAMPLE));
        input_buffer[i] = temp_buffer[i];
    }
    short *out_buffer               = (short *)context->out_buffer;
    // Copy Data
    if (ctx_header->out_interlaced) {
        // Interlace copy
        for (int j = 0; j < context_sample_num; j++) {
            for (int k = 0; k < interlaced_channel_num; k++) {
                *out_buffer = *input_buffer[k];
                out_buffer++;
                input_buffer[k]++;
            }
        }
    }
    xthal_dcache_region_writeback(context->out_buffer, interlaced_channel_num * context_sample_num * sizeof(short));
    return 0;
}

int VSPDoSetOutputGain(VSP_CONTEXT *context, unsigned int channel_index, int gain_dB)
{
    VSP_CONTEXT_HEADER *ctx_header = context->ctx_header;
    if (ctx_header->share_buffer != NULL && ctx_header->share_buffer_size != 0) {
        VSP_VPA_OLAB_OP_PARAM *olab_op_param = (VSP_VPA_OLAB_OP_PARAM *)ctx_header->share_buffer;
        gain_dB = olab_op_param->asr_out_gain;
    }

    if (gain_dB == 0) return 0;

    int frame_sample_num = ctx_header->frame_length * ctx_header->sample_rate / 1000;
    int context_sample_num = frame_sample_num * ctx_header->frame_num_per_context;

    short *out_buffer = context->out_buffer + context_sample_num * channel_index;
    float linear_gain = powf(10.f, gain_dB / 20.f);

    for (int i = 0; i < context_sample_num; i++) {
        float amplitude = (float)out_buffer[i] / 32768.f * linear_gain;

        // 限幅到 [-1.0, 1.0]
        if (amplitude > 1.f) amplitude = 1.f;
        else if (amplitude < -1.f) amplitude = -1.f;

        // 统一缩放并防止溢出
        float scaled = amplitude * 32768.f;
        if (scaled > 32767.f) scaled = 32767.f;  // 防止正向溢出
        out_buffer[i] = (short)scaled;
    }

    return 0;
}

#define PI 3.14159265358979323846
short * VSPSetOutChannelSine(VSP_CONTEXT *context, int out_ch_index, int amplitude, int frequency)
{
    VSP_CONTEXT_HEADER *ctx_header  = context->ctx_header;
    int frame_length                = ctx_header->frame_length * ctx_header->sample_rate / 1000;
    int context_sample_num          = frame_length * ctx_header->frame_num_per_context;
    int sample_rate                 = ctx_header->sample_rate;
    unsigned int sin_index          = context->ctx_index*context_sample_num;

    // 检查参数有效性
    if (amplitude < 0 || amplitude > 32767) {
        printf("错误：幅值必须在0到32767之间\n");
        return NULL;
    }

    if (frequency <= 0 || frequency > sample_rate/2) {
        printf("错误：频率(%d Hz)必须大于0且小于奈奎斯特频率(%d Hz)\n", frequency, sample_rate/2);
        return NULL;
    }

    if (out_ch_index >= ctx_header->out_num) {
        printf("错误：输出通道索引(%d)超出范围\n", out_ch_index);
        return NULL;
    }

    // 计算样本数
    unsigned int num_samples = context_sample_num;
    short* audio_data = context->out_buffer + context_sample_num * out_ch_index;

    // 生成正弦波
    for (int i = 0; i < num_samples; i++) {
        double time = (double)sin_index / sample_rate;
        double angle = 2.0 * PI * frequency * time;
        // 生成-amplitude到amplitude之间的值
        audio_data[i] = (short)(amplitude * sin(angle));
        sin_index++;
    }

    return audio_data;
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

int VspProcessFilterLowFreDirectIIIRRFilter(VSP_CONTEXT *context, int src_ch_index, float *b, float *a, float *s1, float *s2)
{
    VSP_CONTEXT_HEADER *ctx_header  = context->ctx_header;
    int frame_num_per_context       = ctx_header->frame_num_per_context;
    int frame_length                = ctx_header->frame_length * ctx_header->sample_rate / 1000;
    int ch_index                    = src_ch_index;
    short *src_data                 = NULL;
    short *valid_mic_buffer         = NULL;
    float x = 0;
    float y = 0;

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

    ch_num = ctx_header->rx_num;
    if (src_ch_index < ch_num && !src_data)
        src_data = VspProcessGetRxFrame(context, src_ch_index, 0);
    else
        src_ch_index -= ch_num;

    ch_num = ctx_header->out_num;
    if (src_ch_index < ch_num && !src_data)
        src_data =  VspProcessGetOutFrame(context, src_ch_index, 0);
    else if (!src_data)
        return -1;
    // printf(LOG_TAG"%s|%d: src_ch_index error %d\n", __FUNCTION__, __LINE__, src_ch_index);

    if (!src_data) return -1;

    valid_mic_buffer = src_data;
    for(int j = 0; j < frame_num_per_context * frame_length; j++) {
        x = (float)valid_mic_buffer[j] / 32768.0f;
        y = (b[0] * x + s1[ch_index]);
        s1[ch_index] = b[1] * x + s2[ch_index] - a[1] * y;
        s2[ch_index] = b[2] * x - a[2] * y;
        valid_mic_buffer[j] = (short)(y * 32767.0f);
    }

    return 0;
}

int VspProcessFilterLowFreFloatII(VSP_CONTEXT *context, int src_ch_index)
{
//     // FC 150Hz
// #if 1
//     int section = 5; // 10 order iir
//     float a[5][3] = {
//         {1.0000, -1.9783, 0.9817},
//         {1.0000, -1.9446, 0.9479},
//         {1.0000, -1.9167, 0.9201},
//         {1.0000, -1.8970, 0.9003},
//         {1.0000, -1.8868, 0.8901}
//     };
//     float b[5][3] = {
//         {0.9900, -1.9800, 0.9900},
//         {0.9731, -1.9462, 0.9731},
//         {0.9592, -1.9184, 0.9592},
//         {0.9493, -1.8987, 0.9493},
//         {0.9442, -1.8885, 0.9442}
//     };
// #else
//     int section = 3; // 6 order iir
//     float a[3][3] = {
//         {1.0000, -1.9666,  0.9700},
//         {1.0000, -1.9167,  0.9201},
//         {1.0000, -1.8891,  0.8924},

//     };
//     float b[3][3] = {
//         {0.9841, -1.9683,  0.9841},
//         {0.9592, -1.9184,  0.9592},
//         {0.9454, -1.8907,  0.9454},
//     };
// #endif

    // FC 120Hz
#if 1
    int section = 5; // 10 order iir
    float a[5][3] = {
        {1.0000,-1.9832, 0.9854},
        {1.0000,-1.9560, 0.9581},
        {1.0000,-1.9334, 0.9355},
        {1.0000,-1.9173, 0.9194},
        {1.0000,-1.9090, 0.9111}
    };
    float b[5][3] = {
        {0.9921,-1.9843, 0.9921},
        {0.9785,-1.9570, 0.9785},
        {0.9672,-1.9345, 0.9672},
        {0.9592,-1.9184, 0.9592},
        {0.9550,-1.9100, 0.9550}
    };
#else
    int section = 3; // 6 order iir
    float a[3][3] = {
        {1.0000,-1.9737, 0.9759},
        {1.0000,-1.9334, 0.9355},
        {1.0000,-1.9108, 0.9130},

    };
    float b[3][3] = {
        {0.9874,-1.9748, 0.9874},
        {0.9672,-1.9345, 0.9672},
        {0.9559,-1.9119, 0.9559},
    };
#endif

//     // FC 90Hz
// #if 1
//     int section = 5; // 10 order iir
//     float a[5][3] = {
//         {1.0000, -1.9878,  0.9890},
//         {1.0000, -1.9672,  0.9684},
//         {1.0000, -1.9500,  0.9512},
//         {1.0000, -1.9377,  0.9390},
//         {1.0000, -1.9313,  0.9326}
//     };
//     float b[5][3] = {
//         {0.9942, -1.9884,  0.9942},
//         {0.9839, -1.9678,  0.9839},
//         {0.9753, -1.9506,  0.9753},
//         {0.9692, -1.9383,  0.9692},
//         {0.9660, -1.9319,  0.9660}
//     };
// #else
//     int section = 3; // 6 order iir
//     float a[3][3] = {
//         {1.0000, -1.9806,  0.9819},
//         {1.0000, -1.9500,  0.9512},
//         {1.0000, -1.9328,  0.9340},

//     };
//     float b[3][3] = {
//         {0.9906, -1.9813,  0.9906},
//         {0.9753, -1.9506,  0.9753},
//         {0.9667, -1.9334,  0.9667},
//     };
// #endif
    static float s1[5][CIB_OUT+CONFIG_VSP_OUT_NUM] = {{0,},};
    static float s2[5][CIB_OUT+CONFIG_VSP_OUT_NUM] = {{0,},};
    for (int i = section-1; i >= 0 ; i--) {
        VspProcessFilterLowFreDirectIIIRRFilter(context, src_ch_index, &b[i][0], &a[i][0], &s1[i][0], &s2[i][0]);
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

int VspHeapMonitorInit(void)
{
    extern int _heap_sentry, _stack_sentry;
    memset(&_stack_sentry, 0x55, (unsigned int)&_heap_sentry - (unsigned int)&_stack_sentry);

    return 0;
}

int VspHeapMonitorRun(void)
{
#ifdef CONFIG_DSP_ENABLE_HEAP_MEMORY_MONITOR
    extern int _heap_sentry, _stack_sentry;

    int heap_top, stack_top; // 堆栈顶指针
    int stack_heap_size = 0; // 堆栈大小

    unsigned char *heap_end    = (unsigned char *)((unsigned int)&_heap_sentry);
    unsigned char *stack_start = (unsigned char *)((unsigned int)&_stack_sentry);
    int l = (unsigned int)&_heap_sentry - (unsigned int)&_stack_sentry;

    int cout = 0;
    for (int i = 0; i < l; i++) {
        if (stack_start[i] == 0x55) {
            cout++;
        } else {
            if (cout > stack_heap_size) {
                stack_top = (unsigned int)stack_start + i - cout; // 堆栈顶指针
                heap_top = (unsigned int)stack_start + i; // 堆栈顶指针
                stack_heap_size = cout;
                // printf("[H]eapTop: %#x, StackTop: %#x, Size: %d\n", heap_top, stack_top, stack_heap_size);
            }
            cout = 0;
        }
    }
# if 1
    printf("[EmptyMem] %f KB, stack_start: %#x, heap_end: %#x,\n"
        , (float)stack_heap_size/1024.f
        , stack_start
        , heap_end);
# else
    printf("[EmptyMem] %f KB, s_start: %#x, s_top: %#x, h_top: %#x, h_end: %#x,\n"
    , (float)stack_heap_size/1024.f
    , stack_start
    , stack_top
    , heap_top
    , heap_end);
# endif
#endif
    return 0;
}
