/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_helper.c: some helper functions for process a context
 *
 */

#include <autoconf.h>

#include <stdlib.h>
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
