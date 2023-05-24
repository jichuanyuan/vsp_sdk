/* Voice Signal Preprocess
 * Copyright (C) 2001-2023 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_helper.c: some helper functions for process a context
 *
 */

#include <string.h>
#include "../vsp_buffer.h"
#include "vsp_helper.h"

short * VspProcessGetMicFrame(VSP_CONTEXT *context, unsigned int channel_num, int frame_index)
{
    VSP_CONTEXT_HEADER *ctx_header  =  VspGetSRAMContextHeader();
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
    VSP_CONTEXT_HEADER *ctx_header  =  VspGetSRAMContextHeader();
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
    VSP_CONTEXT_HEADER *ctx_header  =  VspGetSRAMContextHeader();
    int frame_length                = ctx_header->frame_length * ctx_header->sample_rate / 1000;
    int frame_num_per_context       = ctx_header->frame_num_per_context;
    short *out_frame_buffer         = NULL;

    if (frame_index < 0) return NULL;
    out_frame_buffer = context->out_buffer + channel_num * frame_num_per_context * frame_length + frame_index * frame_length;

    return out_frame_buffer;
}

short * VspProcessGetRxFrame(VSP_CONTEXT *context, unsigned int channel_num, int frame_index)
{
    VSP_CONTEXT_HEADER *ctx_header  =  VspGetSRAMContextHeader();
    int frame_length                = ctx_header->frame_length * ctx_header->sample_rate / 1000;
    int frame_num_per_channel       = ctx_header->frame_num_per_channel;
    int frame_length_per_channel    = frame_length * frame_num_per_channel;
    int current_frame_index         = context->frame_index % frame_num_per_channel;
    short *rx_frame_buffer          = NULL;

    if (current_frame_index + frame_index < 0) return NULL;
    rx_frame_buffer = ctx_header->rx_buffer + channel_num * frame_length_per_channel + (current_frame_index + frame_index) * frame_length;

    return rx_frame_buffer;
}

short * VspProcessGetSpkFrame(VSP_CONTEXT *context, unsigned int channel_num, int frame_index)
{
    VSP_CONTEXT_HEADER *ctx_header  =  VspGetSRAMContextHeader();
    int frame_length                = ctx_header->frame_length * ctx_header->sample_rate / 1000;
    int frame_num_per_channel       = ctx_header->frame_num_per_channel;
    int frame_length_per_channel    = frame_length * frame_num_per_channel;
    int current_frame_index         = context->frame_index % frame_num_per_channel;
    short *spk_frame_buffer         = NULL;

    if (current_frame_index + frame_index < 0) return NULL;
    spk_frame_buffer = ctx_header->spk_buffer + channel_num * frame_length_per_channel + (current_frame_index + frame_index) * frame_length;

    return spk_frame_buffer;
}
