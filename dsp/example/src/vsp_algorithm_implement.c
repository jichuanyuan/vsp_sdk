/* Algorithm implement
 * Copyright (C) 1991-2017 Nationalchip Co., Ltd
 *
 * vsp_algorithm_implement.c
 *
 */

#include <stdlib.h>
#include <string.h>

#include <xtensa/config/core.h>

#include <vsp_context.h>
#include <vsp/vsp_helper.h>

#include <base/dsp_base.h>
#include <base/dsp_printf.h>

#include "algorithm_common.h"
#include "algorithm_logfbank.h"
#include "speex/speex_echo.h"
#include "speex/speex_preprocess.h"

#include "webrtc/common_audio/vad/include/webrtc_vad.h"
#include "webrtc/common_audio/vad/vad_core.h"

//#define OPEN_PRINTF
//#define OPEN_DEBUG_PRINTF
#define OPEN_ERROR_PRINTF

#define USE_WEBRTC_VAD        // wetrtc vad

#define MAX_MIC_NUM         8   // support the max mic number is 8
#define FFT_SIZE            512 // used for logfbank
#define TMP_BUFFER_SIZE     160*10 // >=160*6 don't modify the value, used for agc and other 9*160 for aec

#define ATTRIBUTE_IRAM0_TEXT    __attribute__((section(".iram0.text")))
#define ATTRIBUTE_DRAM0_DATA    __attribute__((section(".dram0.data")))
#define ATTRIBUTE_DRAM0_BSS     __attribute__((section(".dram0.bss")))
static short tmp_buffer[TMP_BUFFER_SIZE] ATTRIBUTE_DRAM0_BSS;       // used for calc aec and beamforming and logfbank
static short e_buffer[TMP_BUFFER_SIZE + 100] ATTRIBUTE_DRAM0_BSS;   // used for calc aec
static short r_buffer[FFT_SIZE] ATTRIBUTE_DRAM0_BSS;   // used for calc aec

int VspPrintContexInfo(VSP_CONTEXT *context)
{
#ifdef OPEN_PRINTF
    VSP_CONTEXT_HEADER *ctx_header  = context->ctx_header;           // should be changed to Device Address
    int frame_ms                    = ctx_header->frame_length;
    int sample_rate                 = ctx_header->sample_rate;
    int frame_num_per_context       = ctx_header->frame_num_per_context;
    int frame_num_per_channel       = ctx_header->frame_num_per_channel;
    int frame_length                = sizeof(short) * ctx_header->frame_length * ctx_header->sample_rate / 1000;
    int frame_length_per_channel    = frame_length * frame_num_per_channel;
    int current_frame_index         = context->frame_index % frame_num_per_channel;
    int frame_index                 = context->frame_index;

    printf("======================== VSP_CONTEXT ========================\n");
    printf("\tframe_ms:                 %d\n", frame_ms);
    printf("\tsample_rate:              %d\n", sample_rate);
    printf("\tmic_mask:                 %d\n", context->mic_mask);
    printf("\tref_mask:                 %d\n", context->ref_mask);
    printf("\tframe_index:              %d\n", frame_index);
    printf("\tlogfbanks_dim:            %d\n", ctx_header->logfbanks_dim);
    printf("\tlogfbanks_group_num:      %d\n", ctx_header->logfbanks_group_num);
    printf("\tmic_num:                  %d\n", ctx_header->mic_num);
    printf("\tref_num:                  %d\n", ctx_header->ref_num);
    printf("\tout_buffer_size:          %d\n", ctx_header->out_buffer_size);
    printf("\tfar_field_pattern_num:    %d\n", ctx_header->far_field_pattern_num);
    printf("\tframe_length:             %d\n", frame_length);
    printf("\tframe_num_per_context:    %d\n", frame_num_per_context);
    printf("\tframe_num_per_channel:    %d\n", frame_num_per_channel);
    printf("\tframe_length_per_channel: %d\n", frame_length_per_channel);
    printf("\tcurrent_frame_index:      %d\n", current_frame_index);
    printf("\tframe_index:              %d\n", frame_index);
    printf("\tlogfbanks_addr:           %d\n", context->logfbanks);
    printf("\tfarfield_pattern:         %d\n", context->farfield_pattern);
    printf("\tout_buffer:               %d\n", context->out_buffer);
    printf("======================== VSP_CONTEXT ========================\n");
#endif

    return 0;
}

ATTRIBUTE_IRAM0_TEXT int VspDoAec(VSP_CONTEXT *context)
{
#define DO_AEC_NUM  6
    VSP_CONTEXT_HEADER *ctx_header      = context->ctx_header;
    int sample_rate                     = ctx_header->sample_rate;
    int frame_num_per_context           = ctx_header->frame_num_per_context;
    int frame_num_per_channel           = ctx_header->frame_num_per_channel;
    int frame_length                    = ctx_header->frame_length * ctx_header->sample_rate / 1000;
    int frame_length_per_channel        = frame_length * frame_num_per_channel;
    int current_frame_index             = context->frame_index % frame_num_per_channel;
    int speaker_num                     = ctx_header->ref_num;
    int frame_size                      = 256;// if modify this value, need confirm kiss_fft.c
    int filter_length                   = 256;// if modify this value, need confirm kiss_fft.c
    int mic_num                         = ctx_header->mic_num;
    static SpeexEchoState *st           = NULL;
    static int untreated_length         = 0;
    int echo_count                      = 0;

#ifdef OPEN_PRINTF
    printf(" | aec");
#endif

    if (mic_num > DO_AEC_NUM) mic_num = DO_AEC_NUM;

    if (speaker_num * frame_size * sizeof(short) > sizeof(r_buffer)) {
#ifdef OPEN_ERROR_PRINTF
        printf ("\n\t[error] r_buffer is too little\n");
#endif
        return -1;
    }

    if (!st || (0 == context->frame_index)) {
        if (st) {
            speex_echo_state_destroy(st);
        }
        st = speex_echo_state_init_mc(frame_size, filter_length, mic_num, speaker_num);
        if (!st) {
#ifdef OPEN_ERROR_PRINTF
            printf ("\n\t[error] init aec failed\n");
#endif
            return -1;
        }
        speex_echo_ctl(st, SPEEX_ECHO_SET_SAMPLING_RATE, &sample_rate);
    }
   
    echo_count = (frame_num_per_context * frame_length + untreated_length) / frame_size; 
    
    for (int k = 0; k < echo_count; k++) {
        // collect mic
        for (int i = 0; i < mic_num; i++) {
            if (current_frame_index == 0 && k == 0) {
                short *mic_buffer = VspProcessGetMicFrame(context, i, 0);
                if (mic_buffer == NULL) return -1;
                mic_buffer += frame_length_per_channel - untreated_length;
                for (int j = 0; j < untreated_length; j++) {
                    tmp_buffer[j*mic_num + i] = mic_buffer[j];
                }
                mic_buffer = VspProcessGetMicFrame(context, i, 0);
                for (int j = untreated_length; j < frame_size; j++) {
                    tmp_buffer[j*mic_num + i] = mic_buffer[j - untreated_length];
                }
            }
            else {
                short *mic_buffer = VspProcessGetMicFrame(context, i, 0);
                if (mic_buffer == NULL) return -1;
                mic_buffer += k * frame_size - untreated_length;
                for (int j = 0; j < frame_size; j++) {
                    tmp_buffer[j*mic_num + i] = mic_buffer[j];
                }
            }
        }

        // collect ref
        for (int i = 0; i < speaker_num; i++) {
            if (current_frame_index == 0 && k == 0) {
                short *ref_buffer = VspProcessGetRefFrame(context, i, 0);
                if (ref_buffer == NULL) return -1;
                ref_buffer += frame_length_per_channel - untreated_length;
                for (int j = 0; j < untreated_length; j++) {
                    r_buffer[j*speaker_num + i] = ref_buffer[j];
                }
                ref_buffer = VspProcessGetRefFrame(context, i, 0);
                for (int j = untreated_length; j < frame_size; j++) {
                    r_buffer[j*speaker_num + i] = ref_buffer[j - untreated_length];
                }
            }
            else {
                short *ref_buffer = VspProcessGetRefFrame(context, i, 0);
                if (ref_buffer == NULL) return -1;
                ref_buffer += k * frame_size - untreated_length;
                for (int j = 0; j < frame_size; j++) {
                    r_buffer[j*speaker_num + i] = ref_buffer[j];
                }
            }
        }
  
        speex_echo_cancellation(st, tmp_buffer, r_buffer, e_buffer);
        
        for (int i = 0; i < mic_num; i++) {
            if (current_frame_index == 0 && k == 0) {
                short *mic_buffer = VspProcessGetMicFrame(context, i, 0);
                if (mic_buffer == NULL) return -1;
                mic_buffer += frame_length_per_channel - untreated_length;
                if (untreated_length) xthal_dcache_region_invalidate(mic_buffer, untreated_length * sizeof(short));
                for (int j = 0; j < untreated_length; j++) {
                    mic_buffer[j] = e_buffer[j*mic_num + i];
                }
                if (untreated_length) xthal_dcache_region_writeback(mic_buffer, untreated_length * sizeof(short));
                mic_buffer = VspProcessGetMicFrame(context, i, 0);
                if (mic_buffer == NULL) return -1;
                xthal_dcache_region_invalidate(mic_buffer, (frame_size - untreated_length) * sizeof(short));
                for (int j = untreated_length; j < frame_size; j++) {
                    mic_buffer[j - untreated_length] = e_buffer[j*mic_num + i];
                }
                xthal_dcache_region_writeback(mic_buffer, (frame_size - untreated_length) * sizeof(short));
            }
            else {
                short *mic_buffer = VspProcessGetMicFrame(context, i, 0);
                if (mic_buffer == NULL) return -1;
                mic_buffer += k * frame_size - untreated_length;
                xthal_dcache_region_invalidate(mic_buffer, frame_size * sizeof(short));
                for (int j = 0; j < frame_size; j++) {
                    mic_buffer[j] = e_buffer[j*mic_num + i];
                }
                xthal_dcache_region_writeback(mic_buffer, frame_size * sizeof(short));
            }
        }
    }

    untreated_length = (frame_num_per_context * frame_length + untreated_length) - echo_count * frame_size;

    return 0;
}

int VspDoVad(VSP_CONTEXT *context)
{
    VSP_CONTEXT_HEADER *ctx_header  = context->ctx_header;           // should be changed to Device Address
    int frame_num_per_channel       = ctx_header->frame_num_per_channel;
    int frame_num_per_context       = ctx_header->frame_num_per_context;
    int frame_length                = ctx_header->frame_length * ctx_header->sample_rate / 1000;
    int channel_length              = frame_length * frame_num_per_channel;
    int context_length              = frame_length * frame_num_per_context;
    int current_frame_index         = context->frame_index % frame_num_per_channel;
    int valid_mic_index             = 0;
    short *valid_mic_buffer         = ctx_header->mic_buffer + valid_mic_index * channel_length + current_frame_index * frame_length;

#ifdef OPEN_PRINTF
    printf(" | vad");
#endif

#ifdef USE_WEBRTC_VAD
    static VadInst *st;
    if (!st || (0 == context->frame_index)) {
        if (st) {
            WebRtcVad_Free(st);
            st = NULL;
        }
        st = WebRtcVad_Create();
        if (NULL == st) {
#ifdef OPEN_ERROR_PRINTF
            printf ("\n\t[error] creat webrtc vad failed\n");
#endif
            return -1;
        }
        WebRtcVad_Init(st);
        WebRtcVad_set_mode(st, 3);
    }
	
    if (context_length % 160 != 0) {
        printf ("\n\t[error] webrtc ns only support 10, 20 or 30 ms frames\n");
        return -1;
    }
	
    if (context_length >= 480) {
        context_length = 480;
    }
	
    context->vad = WebRtcVad_Process(st, ctx_header->sample_rate, valid_mic_buffer, context_length);
#endif

#if (defined OPEN_PRINTF) || (defined OPEN_DEBUG_PRINTF)
    static int last_vad             = 0;
    if (last_vad != context->vad) {
        last_vad = context->vad;
        printf(" [vad: %d]", context->vad);
#if (defined OPEN_DEBUG_PRINTF)
        printf("\n");
#endif
    }
#endif

    return 0;
}


