/* Algorithm implement
 * Copyright (C) 1991-2017 Nationalchip Co., Ltd
 *
 * vsp_algorithm_implement.c
 *
 */

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <xtensa/config/core.h>

#include "vsp_context.h"
#include "vsp_helper.h"
#include "algorithm/algorithm_common.h"
#include "algorithm/algorithm_fft.h"
#include "algorithm/algorithm_logfbank.h"

#include "speex/speex_echo.h"
#include "speex/speex_preprocess.h"

#include "webrtc/common_audio/vad/include/webrtc_vad.h"
#include "webrtc/common_audio/vad/vad_core.h"
#include "webrtc/common_audio/signal_processing/include/signal_processing_library.h"

#define FFT_SIZE            512
#define FRAME_SIZE          480 // 30ms
#define WIN_SIZE            400 // 25ms
#define SHIFT_SIZE          160 // 10ms
#define GROUP_NUM           8   // frame nums
#define LOGFBANKS_DIM       40
#define TMP_BUFFER_SIZE     160*9 // >=160*6 don't modify the value, used for agc and other

#define USE_WEBRTC_VAD

//#define OPEN_PRINTF
#define OPEN_DEBUG_PRINTF
#define OPEN_ERROR_PRINTF

static int preemph_buffer_tmp[FRAME_SIZE];                  // 480 samples
static int preemph_buffer[FRAME_SIZE];                      // 480 samples
static int fft_buffer[FFT_SIZE/2 + 1];                      //
static int real_buffer[FFT_SIZE/2 + 1];                     //
static int image_buffer[FFT_SIZE/2 + 1];                    //
static short tmp_buffer[TMP_BUFFER_SIZE];                   // used for logfbank
static short e_buffer[TMP_BUFFER_SIZE+100];                 //
static short r_buffer[FFT_SIZE+100];                        //
static float log_fbank_buffer[GROUP_NUM * LOGFBANKS_DIM];   //

const float fbank_means[] = {
	4.71739399, 5.65092761, 6.76021255, 7.77460884, 8.27439655,
    8.18172773, 8.37250101, 8.55928316, 8.85503389, 8.73348498,
    8.57087729, 8.69329829, 8.64948065, 8.6654904, 8.8717032,
    9.04465497, 9.05919717, 9.09013292, 9.26431323, 9.34897128,
    9.25719405, 9.19238699, 9.29047772, 9.44815699, 9.63362215,
    9.75744786, 9.81185688, 9.78490666, 9.84767836, 9.98264263,
    9.99049155, 10.09759631, 10.1189895, 10.1271409, 10.20729083,
    10.22023744, 10.28798183, 10.35491619, 10.26507241, 9.99242738};
const float fbank_stds[] = {
    3.71597166, 3.5104997, 3.58941071, 3.81598394, 3.93445797, 3.75909449,
    3.83470532, 3.96048596, 3.90193349, 3.74952077, 3.58299029, 3.44647646,
    3.30860122, 3.20787963, 3.12544712, 3.06684181, 3.02312342, 3.01678436,
    3.01764255, 2.97867196, 2.90333096, 2.84332356, 2.81676655, 2.83071253,
    2.87038226, 2.88538955, 2.85437223, 2.82267158, 2.80709582, 2.80129757,
    2.79815081, 2.78466517, 2.7462945, 2.70080385, 2.68012301, 2.67179063,
    2.68659198, 2.73527099, 2.77980284, 2.87816292};


#define QN 15
int _VspPrintfFFT(int *real_buffer, int *image_buffer, int shift_num)
{
    if (-1 == shift_num) {
        return -1;
    }

    for (int j = 0; j < sizeof(fft_buffer) / sizeof(int); j++) {
        int cpl_model_qn = QN - shift_num + QN -shift_num;
        long long cpl_model = (long long)real_buffer[j] * (long long)real_buffer[j] + (long long)image_buffer[j] * (long long)image_buffer[j];//Q((15-shift_num)*2)
        int qn = 0;
        // int bit_length = 0;
        // bit_length = BitLength(cpl_model);
        // qn = (bit_length - (cpl_model_qn - QN + 9))  > 32 ? (bit_length - (cpl_model_qn - QN + 9)) - 32 : 0;
        // optimization cycles
        if ( cpl_model < 281474976710656) { // 1 << 48
            qn = 0;
        }
        else if (cpl_model < 72057594037927936) { // 1 << 56
            qn = 8;
        }
        else {
            qn = QN;
        }
        fft_buffer[j] = cpl_model >> (9 + qn + cpl_model_qn - QN);
        if(j%10 == 0)printf("\n");
        printf("%5.5f ", UnsignQnToFloat(fft_buffer[j], QN - qn));
    }

    return 0;
}

int VspDoFFT(VSP_CONTEXT *context)
{
    VSP_CONTEXT_HEADER *ctx_header  = context->ctx_header;           // should be changed to Device Address
    int frame_length                = ctx_header->frame_length * ctx_header->sample_rate / 1000;
    int shift_num                   = 0;

    if (-1 == PreEmph(ctx_header->mic_buffer, preemph_buffer_tmp, ctx_header->frame_num_per_context * frame_length)) {
        return -1;
    }

#ifdef OPEN_PRINTF
    printf("\nfft_data:");
#endif

    if (context->frame_index == 0) {
        memcpy(preemph_buffer, preemph_buffer_tmp, sizeof(int) * FRAME_SIZE);
        shift_num = FFT(preemph_buffer, real_buffer, image_buffer, WIN_SIZE, FFT_SIZE);
#ifdef OPEN_DEBUG_PRINTF
        _VspPrintfFFT(real_buffer, image_buffer, shift_num);
#endif
        memcpy(preemph_buffer, &preemph_buffer[SHIFT_SIZE], sizeof(int) * (FRAME_SIZE - SHIFT_SIZE));
    }
    else {
        for (int i=0; i<ctx_header->frame_num_per_context; i++) {
            memcpy(&preemph_buffer[FRAME_SIZE - SHIFT_SIZE], &preemph_buffer_tmp[i * SHIFT_SIZE], sizeof(int) * SHIFT_SIZE);
            shift_num = FFT(preemph_buffer, real_buffer, image_buffer, WIN_SIZE, FFT_SIZE);
#ifdef OPEN_DEBUG_PRINTF
            _VspPrintfFFT(real_buffer, image_buffer, shift_num);
#endif
            memcpy(preemph_buffer, &preemph_buffer[SHIFT_SIZE], sizeof(int) * (FRAME_SIZE - SHIFT_SIZE));
        }
    }

    return 0;
}


int VspDoAec(VSP_CONTEXT *context)
{
#define DO_AEC_NUM  1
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

int VspDoDenoise(VSP_CONTEXT *context)
{
    VSP_CONTEXT_HEADER *ctx_header  = context->ctx_header;           // should be changed to Device Address
    int sample_rate                 = ctx_header->sample_rate;
    int frame_size                  = ctx_header->out_buffer_size/sizeof(short);
    static SpeexPreprocessState* st = NULL;

#ifdef OPEN_PRINTF
    printf(" | denoise");
#endif

    if (0 == context->frame_index) {
        if (st) speex_preprocess_state_destroy(st);
        st = speex_preprocess_state_init(frame_size, sample_rate);
        int value = 1;
        speex_preprocess_ctl(st, SPEEX_PREPROCESS_SET_DENOISE, &value); 
        value = -25;
        speex_preprocess_ctl(st, SPEEX_PREPROCESS_SET_NOISE_SUPPRESS, &value);//降噪强度  
    }
    speex_preprocess_run(st,  context->out_buffer);

    return 0;
}

int VspDoLogfbank(VSP_CONTEXT *context)
{
    VSP_CONTEXT_HEADER *ctx_header  = context->ctx_header;           // should be changed to Device Address
    int frame_num_per_context       = ctx_header->frame_num_per_context;
    int frame_num_per_channel       = ctx_header->frame_num_per_channel;
    int frame_length                = ctx_header->frame_length * ctx_header->sample_rate / 1000;
    int frame_length_per_channel    = frame_length * frame_num_per_channel;
    int current_frame_index         = context->frame_index % frame_num_per_channel;
    int valid_mic_index             = 0;
    int fb_order                    = ctx_header->logfbanks_dim;
    int fbank_shift_frame_num       = ctx_header->logfbanks_group_num - frame_num_per_context;
    short *valid_current_mic_buffer = ctx_header->mic_buffer + valid_mic_index * frame_length_per_channel + current_frame_index * frame_length;
    float fbank[fb_order];
    
    if (-1 == PreEmph(valid_current_mic_buffer, preemph_buffer_tmp, ctx_header->frame_num_per_context * frame_length)) {
        return -1;
    }

    if(context->frame_index == 0) {
        memcpy(preemph_buffer, &preemph_buffer_tmp[SHIFT_SIZE], sizeof(int) * (FRAME_SIZE - SHIFT_SIZE));
        return -1;
    }

    // fbank shift
    if (ctx_header->logfbanks_group_num > frame_num_per_context) {
        memcpy(tmp_buffer, &log_fbank_buffer[frame_num_per_context * ctx_header->logfbanks_dim]
                , fbank_shift_frame_num * ctx_header->logfbanks_dim * sizeof(float));
        memcpy(log_fbank_buffer, tmp_buffer
                , fbank_shift_frame_num * ctx_header->logfbanks_dim * sizeof(float));
        memset(&log_fbank_buffer[fbank_shift_frame_num* ctx_header->logfbanks_dim], 0
                , frame_num_per_context * ctx_header->logfbanks_dim * sizeof(float));
    }

    for (int j = 0; j < ctx_header->frame_num_per_context; j++) {
        memcpy(&preemph_buffer[FRAME_SIZE - SHIFT_SIZE], &preemph_buffer_tmp[j * SHIFT_SIZE], sizeof(int) * SHIFT_SIZE);
        LogFbank(preemph_buffer, fbank, ctx_header->sample_rate, WIN_SIZE, FFT_SIZE, ctx_header->logfbanks_dim);
        for (int i=0; i<fb_order; i++) {
            int index = (fbank_shift_frame_num + j) * ctx_header->logfbanks_dim + i;
            log_fbank_buffer[index] = (fbank[i] - fbank_means[i]) / fbank_stds[i]; // 2^25
        }
#ifdef OPEN_PRINTF
        for(int i = 0; i<40; i++) {
            if(i%10==0) printf("\n");
            printf("%16.5f", fbank[i]);
        }
#endif
        memcpy(preemph_buffer, &preemph_buffer[SHIFT_SIZE], sizeof(int) * (FRAME_SIZE - SHIFT_SIZE));
    }
    memcpy(context->logfbanks, log_fbank_buffer, ctx_header->logfbanks_group_num * ctx_header->logfbanks_dim * sizeof(float));

#ifdef OPEN_PRINTF
    for(int i = 0; i < ctx_header->logfbanks_group_num * ctx_header->logfbanks_dim; i++) {
        if(i%10==0) printf("\n");
        printf("%16.5f", context->logfbanks[i]);
    }
#endif

    return 0;
}

int VspDoResample48KhzTo16Khz(VSP_CONTEXT *context)
{
    VSP_CONTEXT_HEADER *ctx_header      = context->ctx_header;
    int sample_rate                     = ctx_header->sample_rate;
    int frame_num_per_context           = ctx_header->frame_num_per_context;
    int frame_length                    = ctx_header->frame_length * ctx_header->sample_rate / 1000;
    static void *state                  = NULL;
    static void *tmpmem                 = NULL;
    static short *out                   = NULL;

    if (context->frame_index == 0) {
        if (state) free(state);
        if (tmpmem) free(tmpmem);
        if (out) free(out);

        state = malloc(sizeof(WebRtcSpl_State48khzTo16khz));
        if (!state) return -1;
        tmpmem = (int*)malloc(496 * sizeof(int));
        if (!tmpmem) return -1;
        out = malloc(160 * sizeof(short));
        if (!out) return -1;

        WebRtcSpl_ResetResample48khzTo16khz((WebRtcSpl_State48khzTo16khz *)state);
    }

    short *mic_buffer = VspProcessGetMicFrame(context, 0, 0);
    short *mic_16k_buffer = VspProcessGetMicFrame16Khz(context, 0, 0);
    for (int i = 0; i < ctx_header->frame_length * frame_num_per_context; i++) {
        WebRtcSpl_Resample48khzTo16khz(mic_buffer + i*480, mic_16k_buffer + i*160, (WebRtcSpl_State48khzTo16khz *)state, (int *)tmpmem);
    }
    return 0;
}

float co_f[29] = {-0.0109406, 0.0539093, 0.0098877,-0.0158539,-0.0269928,
	-0.0099945, 0.0245056, 0.0406647, 0.0114136,-0.0461273,
	-0.0723267,-0.0121307, 0.1303864, 0.2811737, 0.3456879,
	 0.2811737, 0.1303864,-0.0121307,-0.0723267,-0.0461273,
	 0.0114136, 0.0406647, 0.0245056,-0.0099945,-0.0269928,
	-0.0158539, 0.0098877, 0.0539093,-0.0109406};
short co_i[29] = {-717,3533,648,-1039,-1769,-655,1606,2665,748,-3023,-4740,-795,8545,18427,22655,
    18427,8545,-795,-4740,-3023,748,2665,1606,-655,-1769,-1039,648,3533,-717};


void filter(float *co, short *x_48k, short *y_16k, int x_48k_len, int nfilt)
{
	float tmp = 0;
	for (int i = 0; i < x_48k_len; i++) {
		for (int j = 0; j < nfilt; j++) {
			tmp += x_48k[i*3 +j ] * co[j];
		}
		y_16k[i] = tmp;
        tmp = 0;
	}
}

#define RESAMPLE_SHIFT_STEP     3
int VspDoResample48KhzTo16Khz_gx(VSP_CONTEXT *context)
{
    VSP_CONTEXT_HEADER *ctx_header      = context->ctx_header;
    int sample_rate                     = ctx_header->sample_rate;
    int frame_num_per_context           = ctx_header->frame_num_per_context;
    int frame_num_per_channel           = ctx_header->frame_num_per_channel;
    int frame_length                    = ctx_header->frame_length * ctx_header->sample_rate / 1000;
    int frame_16k_length                = ctx_header->frame_length * 16000 / 1000;
    int context_length                  = frame_length * frame_num_per_context;
    int current_frame_index             = context->frame_index % frame_num_per_channel;
    int filter_length                   = 29;
    int shift_count                     = 0;
    static int untreated_length = 0;
    static int untreated_16k_length = 0;

    shift_count = (frame_length * frame_num_per_context + untreated_length - filter_length)/RESAMPLE_SHIFT_STEP;
   
    if (current_frame_index == 0) {
        for (int j = 0; j < filter_length - 1; j++) {
            short *mic_buffer = VspProcessGetMicFrame(context, 0, 0);
            mic_buffer [j] = 0;
        }
    }
//    printf ("%d\n", shift_count);
    if (current_frame_index == 0 & context->frame_index != 0) {
        short *mic_buffer = VspProcessGetMicFrame(context, 0, 0);
        if (!mic_buffer) return -1;
        mic_buffer += frame_length * frame_num_per_channel - untreated_length;
        for (int j = 0; j < untreated_length; j++) {
            tmp_buffer[j] = mic_buffer[j];
        }
        mic_buffer = VspProcessGetMicFrame(context, 0, 0);
        for (int j = untreated_length; j < shift_count * RESAMPLE_SHIFT_STEP + filter_length; j++) {
            tmp_buffer[j] = mic_buffer[j - untreated_length];
        }
    }
    else {
        short *mic_buffer = VspProcessGetMicFrame(context, 0, 0);
        if (!mic_buffer) return -1;
        mic_buffer -= untreated_length;
        for (int j = 0; j < shift_count * RESAMPLE_SHIFT_STEP + filter_length; j++) {
            tmp_buffer[j] = mic_buffer[j];
        }
    }

    int tmp = 0;
    float tmp_f = 0;
    for (int i = 0; i < shift_count; i++) {
#if 0
		for (int j = 0; j < filter_length; j++) {
			tmp_f += tmp_buffer[i * RESAMPLE_SHIFT_STEP + j] * co_f[j];
		}
//        printf ("%f -- ", tmp_f);
		e_buffer[i] = (int)(tmp_f+0.5);
        tmp_f = 0;
#else
        tmp = vec_dot16x16(&co_i[0], &tmp_buffer[i*3], filter_length);
        tmp = tmp>>17;
        //printf ("%d\n", (int)tmp);
		e_buffer[i] = tmp;
#endif
        tmp = 0;
    }
    if (current_frame_index == 0 & context->frame_index != 0) {
        short *mic_16k_buffer = VspProcessGetMicFrame16Khz(context, 0, 0);
        mic_16k_buffer += frame_16k_length * frame_num_per_channel - untreated_16k_length;
        for (int j = 0; j < untreated_16k_length; j++) {
            mic_16k_buffer[j] = e_buffer[j];
        }
        mic_16k_buffer = VspProcessGetMicFrame16Khz(context, 0, 0);
        for (int j = untreated_16k_length; j < shift_count; j++) {
            mic_16k_buffer[j-untreated_16k_length] = e_buffer[j];
        }
    }
    else {
        short *mic_16k_buffer = VspProcessGetMicFrame16Khz(context, 0, 0);
        mic_16k_buffer -= untreated_16k_length;
        for (int j = 0; j < shift_count; j++) {
            mic_16k_buffer[j] = e_buffer[j];
        }
    }
   
    untreated_16k_length = frame_16k_length * frame_num_per_context + untreated_16k_length - shift_count;
//    printf ("%d\n", untreated_16k_length);
    untreated_length = frame_length * frame_num_per_context + untreated_length - shift_count * 3;
    
    return 0;
}
static short untreated_buffer[28] = {0};
int VspDoResample48KhzTo16Khz_gx_1(VSP_CONTEXT *context)
{
    VSP_CONTEXT_HEADER *ctx_header      = context->ctx_header;
    int sample_rate                     = ctx_header->sample_rate;
    int frame_num_per_context           = ctx_header->frame_num_per_context;
    int frame_num_per_channel           = ctx_header->frame_num_per_channel;
    int frame_length                    = ctx_header->frame_length * ctx_header->sample_rate / 1000;
    int frame_16k_length                = ctx_header->frame_length * 16000 / 1000;
    int context_length                  = frame_length * frame_num_per_context;
    int current_frame_index             = context->frame_index % frame_num_per_channel;
    int filter_length                   = 29;
    int shift_count                     = 480;
    static int untreated_length = 0;
    static int untreated_16k_length = 0;

    
	short *mic_buffer = VspProcessGetMicFrame(context, 0, 0);
    for (int j = 0; j < shift_count * 3 + filter_length - 1; j++) {
		if (j<filter_length-1){
			tmp_buffer[j] = untreated_buffer[j];
		}
		else{
			tmp_buffer[j] = mic_buffer[j-filter_length+1];
		}
    }

	int32_t tmp = 0;
	float tmp_f = 0;
    for (int i = 0; i < shift_count-1; i++) {
#if 0
	for (int j = 0; j < filter_length; j++) {
		tmp_f += tmp_buffer[i*3 +j] * co_f[j];
    	printf ("%d --\n ", i*3+j);
	}
//        printf ("%f -- ", tmp_f);
		e_buffer[i] = (int)(tmp_f+0.5);
		tmp_f = 0;

	/*	for (int j = 0; j < filter_length; j++) {
		tmp += tmp_buffer[i*3 +j+1] * co_i[j];
	}	
   // printf ("%f -- ", tmp_f);
	e_buffer[i] = (int16_t)(tmp>>16);
	tmp = 0;
	*/
#else
		for (int j = 0; j < filter_length; j++) {
            printf ("%d ", tmp_buffer[i*3 +j]);
		}
        tmp = vec_dot16x16(&co_i[0], &tmp_buffer[i*3], filter_length);
        tmp = tmp>>17;
		e_buffer[i] = (int)tmp;
        printf ("\n%d\n==\n", tmp);
#endif
        tmp = 0;
    }

	short *mic_16k_buffer = VspProcessGetMicFrame16Khz(context, 0, 0);
    for (int j = 0; j < shift_count ; j++) {
		mic_16k_buffer[j] = e_buffer[j];
   }
   
	for(int i=0;i<filter_length-1;i++){
		untreated_buffer[i] = mic_buffer[shift_count*3-filter_length + 1 + i];
	}

    return 0;
}
