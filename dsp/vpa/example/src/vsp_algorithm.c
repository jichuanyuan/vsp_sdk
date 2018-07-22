/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_algorithm.c: Algorithm Link Code
 *
 */

#include <stdlib.h>
#include <string.h>

#include <xtensa/config/core.h>

#include <vsp_context.h>
#include <vsp/vsp_helper.h>

//#include <base/base_reg.h>
#include <base/base_printf.h>
#include "cvector.h"

#include "algorithm_common.h"
#include "algorithm_logfbank.h"
#include "owl_kws_model.h"
#include "owl_kws.h"
#include "speex/speex_echo.h"
#include "speex/speex_preprocess.h"

#include "webrtc/common_audio/vad/include/webrtc_vad.h"
#include "webrtc/common_audio/vad/vad_core.h"

//#define OPEN_PRINTF
//#define OPEN_DEBUG_PRINTF
#define OPEN_ERROR_PRINTF

#define MAX_MIC_NUM         2   // support the max mic number is 8
#define FRAME_SIZE          480 // 30ms
#define WIN_SIZE            400 // 25ms
#define SHIFT_SIZE          160 // 10ms
#define FFT_SIZE            512 // used for logfbank
#define TMP_BUFFER_SIZE     160*10 // >=160*10 don't modify the value, used 256*6 for aec
#define LOGFBANK_DIM        40

#ifndef CONFIG_VSP_KWS_INPUT_GROUP_NUM_PER_CONTEXT
#define CONFIG_VSP_KWS_INPUT_GROUP_NUM_PER_CONTEXT 8
#endif

#ifndef CONFIG_VSP_KWS_INPUT_DIM
#define CONFIG_VSP_KWS_INPUT_DIM 123
#endif

#ifndef CONFIG_VSP_VPA_EXAMPLE_VAD_LATENCY
#define CONFIG_VSP_VPA_EXAMPLE_VAD_LATENCY 5
#endif

#ifndef CONFIG_VSP_VPA_EXAMPLE_VAD_TIMEOUT
#define CONFIG_VSP_VPA_EXAMPLE_VAD_TIMEOUT 10
#endif

#define FEATURE_GROUP_NUM   (8)

#define ATTRIBUTE_IRAM0_TEXT    __attribute__((section(".iram0.text")))
#define ATTRIBUTE_DRAM0_DATA    __attribute__((section(".dram0.data")))
#define ATTRIBUTE_DRAM0_BSS     __attribute__((section(".dram0.bss")))
#define ATTRIBUTE_ALIGNED       __attribute__((aligned(4)))
static float preemph_buffer_tmp[FRAME_SIZE] ATTRIBUTE_ALIGNED ATTRIBUTE_DRAM0_BSS;    // 480 samples
static float preemph_buffer[FRAME_SIZE] ATTRIBUTE_ALIGNED ATTRIBUTE_DRAM0_BSS;        // 480 samples
static short tmp_buffer[TMP_BUFFER_SIZE] ATTRIBUTE_ALIGNED ATTRIBUTE_DRAM0_BSS;       // used for calc aec and beamforming and logfbank
static short e_buffer[TMP_BUFFER_SIZE] ATTRIBUTE_ALIGNED ATTRIBUTE_DRAM0_BSS;   // used for calc aec
static short r_buffer[FFT_SIZE] ATTRIBUTE_ALIGNED ATTRIBUTE_DRAM0_BSS;   // used for calc aec
static short s_features[CONFIG_VSP_KWS_INPUT_GROUP_NUM_PER_CONTEXT * CONFIG_VSP_KWS_INPUT_DIM] ATTRIBUTE_ALIGNED ATTRIBUTE_DRAM0_BSS;

// logfbank123
const float fbank_means_123[] ATTRIBUTE_ALIGNED ATTRIBUTE_DRAM0_DATA = {
    7.44698811e-01, 2.11295431e+00, 3.53651564e+00, 4.75483520e+00,
    5.24041599e+00,  5.10969467e+00,  5.26231429e+00,  5.52503175e+00,
    5.87782134e+00,  5.74658570e+00,  5.58578795e+00,  5.74109573e+00,
    5.68654778e+00,  5.68246161e+00,  5.88699146e+00,  6.04592959e+00,
    6.03853370e+00,  6.06044660e+00,  6.23615778e+00,  6.32668367e+00,
    6.23880377e+00,  6.18425939e+00,  6.28563381e+00,  6.43617835e+00,
    6.60321438e+00,  6.71287305e+00,  6.76349117e+00,  6.72714741e+00,
    6.77319518e+00,  6.89087406e+00,  6.88174933e+00,  6.97356279e+00,
    6.97450719e+00,  6.95460330e+00,  7.00388598e+00,  6.99422436e+00,
    7.04918817e+00,  7.10872136e+00,  7.02185604e+00,  6.73848348e+00,
    1.11905296e+01,  5.28412377e-05,  1.68844392e-04,  6.75331901e-05,
    -5.98757743e-06, -6.10866922e-05, -9.06367393e-05, -1.04594334e-04,
    -1.20830723e-04, -1.73815594e-04, -2.01343784e-04, -2.08006555e-04,
    -2.11433019e-04, -2.27085815e-04, -2.45908721e-04, -2.62907625e-04,
    -2.75048648e-04, -2.92479932e-04, -3.06635640e-04, -3.03039523e-04,
    -2.97165239e-04, -2.80675141e-04, -2.67952016e-04, -2.44154929e-04,
    -2.17417991e-04, -2.02230621e-04, -1.98172888e-04, -2.03246271e-04,
    -2.03111926e-04, -1.87706027e-04, -1.80145463e-04, -1.76201684e-04,
    -1.74932027e-04, -1.83187140e-04, -1.87874171e-04, -1.87529203e-04,
    -1.78321415e-04, -1.82253722e-04, -1.85929093e-04, -1.77689735e-04,
    -1.66712418e-04, -2.34153390e-04,  2.06366143e-04,  1.09552901e-04,
    5.52091374e-05,  1.62718734e-05,  4.86001975e-06,  3.18327516e-06,
    -6.01629342e-06, -7.14318705e-06, -1.07768189e-05, -9.24680806e-06,
    -9.47921692e-06, -1.21007599e-05, -1.17707915e-05, -1.57108608e-05,
    -2.01905640e-05, -1.71207063e-05, -1.68413692e-05, -1.85260526e-05,
    -1.83248291e-05, -1.63077283e-05, -1.82284767e-05, -1.85184462e-05,
    -1.64931992e-05, -1.87509035e-05, -1.87814389e-05, -1.86891957e-05,
    -1.82890777e-05, -1.89062558e-05, -1.81856966e-05, -1.78911983e-05,
    -1.79920714e-05, -1.92887096e-05, -1.84843979e-05, -1.68429387e-05,
    -1.61871991e-05, -1.78699885e-05, -1.84746553e-05, -1.75930847e-05,
    -1.67945388e-05, -1.30753119e-05, -2.68077931e-05};
const float fbank_stds_123[] ATTRIBUTE_ALIGNED ATTRIBUTE_DRAM0_DATA = {
    3.83193621, 3.67631438, 3.70788375, 3.96711708, 4.05891226, 3.91584995,
    3.97378532, 4.08448874, 4.0383465 , 3.93483852, 3.84533837, 3.76853736,
    3.69270916, 3.63983617, 3.59618498, 3.56427094, 3.54446993, 3.54625999,
    3.5463668 , 3.52650905, 3.49199007, 3.46321019, 3.44614687, 3.44964461,
    3.47107642, 3.4856348 , 3.47873255, 3.4643448 , 3.4477323 , 3.43801912,
    3.44229371, 3.44361835, 3.43324764, 3.41513522, 3.40098377, 3.39873891,
    3.40327226, 3.42099364, 3.43533627, 3.46546831, 3.50174675, 0.43491458,
    0.36427983, 0.37717788, 0.42625825, 0.44984289, 0.45602538, 0.46926584,
    0.49099831, 0.48901861, 0.48745924, 0.47700359, 0.45297566, 0.44218356,
    0.43604397, 0.4236069 , 0.41664363, 0.41846204, 0.42160397, 0.41753808,
    0.4097046 , 0.40289682, 0.39631995, 0.38708053, 0.38306969, 0.38599662,
    0.39124726, 0.39390829, 0.39660331, 0.39759109, 0.39793505, 0.40409581,
    0.40781048, 0.40912089, 0.41097906, 0.41456954, 0.41792592, 0.41863519,
    0.41965566, 0.41947937, 0.41772252, 0.35710214, 0.19134861, 0.15759266,
    0.1575559 , 0.17384059, 0.18345361, 0.18830362, 0.19288422, 0.20058781,
    0.19857309, 0.19799124, 0.19265096, 0.18078442, 0.17695807, 0.17539225,
    0.16999695, 0.16751152, 0.16982872, 0.17197192, 0.16991413, 0.16668609,
    0.16475711, 0.16277608, 0.15893518, 0.15718847, 0.15837092, 0.16056272,
    0.16161706, 0.16303837, 0.1631831 , 0.16298893, 0.16597171, 0.16791672,
    0.16873668, 0.16918465, 0.16989077, 0.17077819, 0.17110469, 0.17195461,
    0.17229007, 0.17191628, 0.14534816};
// logfbank40
const float fbank_means_40[] ATTRIBUTE_ALIGNED ATTRIBUTE_DRAM0_DATA = {
    4.71739399, 5.65092761, 6.76021255, 7.77460884, 8.27439655,
    8.18172773, 8.37250101, 8.55928316, 8.85503389, 8.73348498,
    8.57087729, 8.69329829, 8.64948065, 8.6654904, 8.8717032,
    9.04465497, 9.05919717, 9.09013292, 9.26431323, 9.34897128,
    9.25719405, 9.19238699, 9.29047772, 9.44815699, 9.63362215,
    9.75744786, 9.81185688, 9.78490666, 9.84767836, 9.98264263,
    9.99049155, 10.09759631, 10.1189895, 10.1271409, 10.20729083,
    10.22023744, 10.28798183, 10.35491619, 10.26507241, 9.99242738};
const float fbank_stds_40[] ATTRIBUTE_ALIGNED ATTRIBUTE_DRAM0_DATA = {
    3.71597166, 3.5104997, 3.58941071, 3.81598394, 3.93445797, 3.75909449,
    3.83470532, 3.96048596, 3.90193349, 3.74952077, 3.58299029, 3.44647646,
    3.30860122, 3.20787963, 3.12544712, 3.06684181, 3.02312342, 3.01678436,
    3.01764255, 2.97867196, 2.90333096, 2.84332356, 2.81676655, 2.83071253,
    2.87038226, 2.88538955, 2.85437223, 2.82267158, 2.80709582, 2.80129757,
    2.79815081, 2.78466517, 2.7462945, 2.70080385, 2.68012301, 2.67179063,
    2.68659198, 2.73527099, 2.77980284, 2.87816292};

int VspPrintContexInfo(VSP_CONTEXT *context)
{
#ifdef OPEN_PRINTF
    VSP_CONTEXT_HEADER *ctx_header  = context->ctx_header;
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
    printf("\tmic_num:                  %d\n", ctx_header->mic_num);
    printf("\tref_num:                  %d\n", ctx_header->ref_num);
    printf("\tout_buffer_size:          %d\n", ctx_header->out_buffer_size);
    printf("\tframe_length:             %d\n", frame_length);
    printf("\tframe_num_per_context:    %d\n", frame_num_per_context);
    printf("\tframe_num_per_channel:    %d\n", frame_num_per_channel);
    printf("\tframe_length_per_channel: %d\n", frame_length_per_channel);
    printf("\tcurrent_frame_index:      %d\n", current_frame_index);
    printf("\tframe_index:              %d\n", frame_index);
    printf("\tout_buffer:               %d\n", context->out_buffer);
    printf("======================== VSP_CONTEXT ========================\n");
#endif

    return 0;
}

//=================================================================================================

ATTRIBUTE_IRAM0_TEXT int VspDoAec(VSP_CONTEXT *context)
{
    VSP_CONTEXT_HEADER *ctx_header      = context->ctx_header;
    int sample_rate                     = ctx_header->sample_rate;
    int frame_num_per_context           = ctx_header->frame_num_per_context;
    int frame_num_per_channel           = ctx_header->frame_num_per_channel;
    int frame_length                    = ctx_header->frame_length * ctx_header->sample_rate / 1000;
    int frame_length_per_channel        = frame_length * frame_num_per_channel;
    int current_frame_index             = context->frame_index % frame_num_per_channel;
    int max_ctx_index_per_channel       = frame_length_per_channel / (frame_num_per_context * frame_length) - 1;
    int speaker_num                     = ctx_header->ref_num;
    int frame_size                      = 256; // if modify this value, need confirm mdf.c
    int filter_length                   = 256; // if modify this value, need confirm mdf.c
    int mic_num                         = ctx_header->mic_num;
    int echo_count                      = 0;
    static int offset                   = 0;
    static SpeexEchoState *st           = NULL;

#ifdef OPEN_PRINTF
    printf(" | aec");
#endif

    if (mic_num > MAX_MIC_NUM) mic_num = MAX_MIC_NUM;
    if (speaker_num * frame_size * sizeof(short) > sizeof(r_buffer)) return -1;
    if (mic_num * frame_size * sizeof(short) > sizeof(tmp_buffer)) return -1;
    
    if (!st || (0 == context->frame_index)) {
        if (st) speex_echo_state_destroy(st);
        st = speex_echo_state_init_mc(frame_size, filter_length, mic_num, speaker_num);
        if (!st) return -1;
        speex_echo_ctl(st, SPEEX_ECHO_SET_SAMPLING_RATE, &sample_rate);
    }
   
    echo_count = (frame_num_per_context * frame_length - offset) / frame_size; 
    if (0 != (frame_num_per_context * frame_length - offset) % frame_size) echo_count += 1;
    for (int k = 0; k < echo_count; k++) {
        // collect mic
        for (int i = 0; i < mic_num; i++) {
            if (current_frame_index == frame_num_per_context * max_ctx_index_per_channel) {
                short *mic_buffer = VspProcessGetMicFrame(context, i, 0);
                if (mic_buffer == NULL) return -1;
                mic_buffer += offset + k * frame_size;
                if (frame_num_per_context * frame_length - k * frame_size - offset >= frame_size) {
                    for (int j = 0; j < frame_size; j++) {
                        tmp_buffer[j*mic_num + i] = mic_buffer[j];
                    }
                }
                else {
                    for (int j = 0; j < frame_num_per_context * frame_length - k * frame_size - offset; j++) {
                        tmp_buffer[j*mic_num + i] = mic_buffer[j];
                    }
                    mic_buffer = VspProcessGetMicFrame(context, i, -current_frame_index);
                    if (mic_buffer == NULL) return -1;
                    for (int j = frame_num_per_context * frame_length - k * frame_size - offset; j < frame_size; j++) {
                        tmp_buffer[j*mic_num + i] = mic_buffer[j - (frame_num_per_context * frame_length - k * frame_size - offset)];
                    }
                }
            }
            else {
                short *mic_buffer = VspProcessGetMicFrame(context, i, 0);
                if (mic_buffer == NULL) return -1;
                mic_buffer += offset + k * frame_size;
                for (int j = 0; j < frame_size; j++) {
                    tmp_buffer[j*mic_num + i] = mic_buffer[j];
                }
            }
        }
        
        // collect ref
        for (int i = 0; i < speaker_num; i++) {
            if (current_frame_index == frame_num_per_context * max_ctx_index_per_channel) {
                short *ref_buffer = VspProcessGetRefFrame(context, i, 0);
                if (ref_buffer == NULL) return -1;
                ref_buffer += offset + k * frame_size;
                if (frame_num_per_context * frame_length - k * frame_size - offset >= frame_size) {
                    for (int j = 0; j < frame_size; j++) {
                        r_buffer[j*speaker_num + i] = ref_buffer[j];
                    }
                }
                else {
                    for (int j = 0; j < frame_num_per_context * frame_length - k * frame_size - offset; j++) {
                        r_buffer[j*speaker_num + i] = ref_buffer[j];
                    }
                    ref_buffer = VspProcessGetRefFrame(context, i, -current_frame_index);
                    if (ref_buffer == NULL) return -1;
                    for (int j = frame_num_per_context * frame_length - k * frame_size - offset; j < frame_size; j++) {
                        r_buffer[j*speaker_num + i] = ref_buffer[j - (frame_num_per_context * frame_length - k * frame_size - offset)];
                    }
                }
            }
            else {
                short *ref_buffer = VspProcessGetRefFrame(context, i, 0);
                if (ref_buffer == NULL) return -1;
                ref_buffer += offset + k * frame_size;
                for (int j = 0; j < frame_size; j++) {
                    r_buffer[j*speaker_num + i] = ref_buffer[j];
                }
            }
        }
 
        speex_echo_cancellation(st, tmp_buffer, r_buffer, e_buffer);
        
        for (int i = 0; i < mic_num; i++) {
            if (current_frame_index == frame_num_per_context * max_ctx_index_per_channel) {
                short *mic_buffer = VspProcessGetMicFrame(context, i, 0);
                if (mic_buffer == NULL) return -1;
                mic_buffer += offset + k * frame_size;
                if (frame_num_per_context * frame_length - k * frame_size - offset >= frame_size) {
                    xthal_dcache_region_invalidate(mic_buffer, frame_size * sizeof(short));
                    for (int j = 0; j < frame_size; j++) {
                        mic_buffer[j] = e_buffer[j*mic_num + i];
                    }
                    xthal_dcache_region_writeback(mic_buffer, frame_size * sizeof(short));
                }
                else {
                    int header_length = frame_num_per_context * frame_length - k * frame_size - offset;
                    xthal_dcache_region_invalidate(mic_buffer, header_length * sizeof(short));
                    for (int j = 0; j < header_length; j++) {
                        mic_buffer[j] = e_buffer[j*mic_num + i];
                    }
                    xthal_dcache_region_writeback(mic_buffer, header_length * sizeof(short));
                    mic_buffer = VspProcessGetMicFrame(context, i, -current_frame_index);
                    if (mic_buffer == NULL) return -1;
                    xthal_dcache_region_invalidate(mic_buffer, (frame_size - header_length) * sizeof(short));
                    for (int j = header_length; j < frame_size; j++) {
                        mic_buffer[j - header_length] = e_buffer[j*mic_num + i];
                    }
                    xthal_dcache_region_writeback(mic_buffer, (frame_size - header_length) * sizeof(short));
                }            
            }
            else {
                short *mic_buffer = VspProcessGetMicFrame(context, i, 0);
                if (mic_buffer == NULL) return -1;
                mic_buffer += offset + k * frame_size;
                xthal_dcache_region_invalidate(mic_buffer, frame_size * sizeof(short));
                for (int j = 0; j < frame_size; j++) {
                    mic_buffer[j] = e_buffer[j*mic_num + i];
                }
                xthal_dcache_region_writeback(mic_buffer, frame_size * sizeof(short));
            }
        }
    }
    offset = echo_count * frame_size - (frame_num_per_context * frame_length - offset); 
    return 0;
}


ATTRIBUTE_IRAM0_TEXT int VspDoVad(VSP_CONTEXT *context)
{
    VSP_CONTEXT_HEADER *ctx_header  = context->ctx_header;
    int frame_num_per_channel       = ctx_header->frame_num_per_channel;
    int frame_num_per_context       = ctx_header->frame_num_per_context;
    int frame_length                = ctx_header->frame_length * ctx_header->sample_rate / 1000;
    int channel_length              = frame_length * frame_num_per_channel;
    int context_length              = frame_length * frame_num_per_context;
    int current_frame_index         = context->frame_index % frame_num_per_channel;
    int valid_mic_index             = 0;
    short *valid_mic_buffer         = ctx_header->mic_buffer + valid_mic_index * channel_length + current_frame_index * frame_length;
    static int vad_invalid_cnt      = CONFIG_VSP_VPA_EXAMPLE_VAD_TIMEOUT;
    static int last_vad             = 0;

#ifdef OPEN_PRINTF
    printf(" | vad");
#endif

    static VadInst *st;
    if (!st || (0 == context->frame_index)) {
        if (st) WebRtcVad_Free(st);
        st = WebRtcVad_Create();
        if (!st) return -1;
        WebRtcVad_Init(st);
        WebRtcVad_set_mode(st, 1);
    }
	
    if (context_length % 160 != 0) {
        printf ("\n\t[error] webrtc ns only support 10, 20 or 30 ms frames\n");
        return -1;
    }
	
    if (context_length >= 480) {
        context_length = 480;
    }
	
    int vad = WebRtcVad_Process(st, ctx_header->sample_rate, valid_mic_buffer, context_length);
    
    if (vad == 0) {
        vad_invalid_cnt --;
        if (vad_invalid_cnt == 0) {
            context->vad = 0;
            last_vad = context->vad;
        } else {
            context->vad = last_vad;
        }
    } else {
        context->vad = 1;
        last_vad = context->vad;
        vad_invalid_cnt = CONFIG_VSP_VPA_EXAMPLE_VAD_TIMEOUT;
    } 

    return 0;
}

//=================================================================================================

int VspDoDoa(VSP_CONTEXT *context)
{
    // No Implement!
    return -1;
}

//=================================================================================================

int VspDoBeamforming(VSP_CONTEXT *context)
{
    VSP_CONTEXT_HEADER *ctx_header  = context->ctx_header;
    int frame_length                = ctx_header->frame_length * ctx_header->sample_rate / 1000;
    int frame_num_per_context       = ctx_header->frame_num_per_context;
    int frame_num_per_channel       = ctx_header->frame_num_per_channel;
    int current_frame_index         = context->frame_index % frame_num_per_channel;
    
    short *mic_buffer_0 = ctx_header->mic_buffer + current_frame_index * frame_length;
    memcpy(context->out_buffer, mic_buffer_0, frame_num_per_context * frame_length * sizeof(short));
    return 0;
}

//=================================================================================================

ATTRIBUTE_IRAM0_TEXT int VspDoLogFbank40(VSP_CONTEXT *context)
{
    VSP_CONTEXT_HEADER *ctx_header  = context->ctx_header;
    int frame_length                = ctx_header->frame_length * ctx_header->sample_rate / 1000;
    float energy                    = 0.0f;
    short *out_buffer               = context->out_buffer;
    float *features                 = context->features;
    float fbank[LOGFBANK_DIM];

#ifdef OPEN_PRINTF
    printf(" | logfbank40");
#endif
    
    if (-1 == PreEmph(out_buffer, (void *)preemph_buffer_tmp, ctx_header->frame_num_per_context * frame_length, context->vad)) {
        return -1;
    }
    if (!context->vad) return 0;

    if(context->frame_index == 0) {
        memcpy(preemph_buffer, &preemph_buffer_tmp[SHIFT_SIZE], sizeof(int) * (FRAME_SIZE - SHIFT_SIZE));
        return -1;
    }

    for (int j = 0; j < ctx_header->frame_num_per_context; j++) {
        memcpy(&preemph_buffer[FRAME_SIZE - SHIFT_SIZE], &preemph_buffer_tmp[j * SHIFT_SIZE], sizeof(int) * SHIFT_SIZE);
        LogFbank((void *)preemph_buffer, &energy, fbank, ctx_header->sample_rate, WIN_SIZE, FFT_SIZE, ctx_header->features_dim_per_frame);
        for (int i=0; i<ctx_header->features_dim_per_frame; i++) {
            int index = j * ctx_header->features_dim_per_frame + i;
            features[index] = fbank[i]; // 2^25
        }
#ifdef OPEN_DEBUG_PRINTF
        for(int i = 0; i<40; i++) {
            if(i%10==0) printf("\n");
            printf("%16.5f", fbank[i]);
        }
#endif
        memcpy(preemph_buffer, &preemph_buffer[SHIFT_SIZE], sizeof(int) * (FRAME_SIZE - SHIFT_SIZE));
    }

    return 0;
}

//=================================================================================================

static cvector s_logfbank_stream = NULL;
static cvector s_delta_stream    = NULL;
ATTRIBUTE_IRAM0_TEXT static int _VspDoLogFbank123(VSP_CONTEXT *context)
{
    VSP_CONTEXT_HEADER *ctx_header  = context->ctx_header;
    int frame_num_per_context       = ctx_header->frame_num_per_context;
    int frame_length                = ctx_header->frame_length * ctx_header->sample_rate / 1000;
    int fb_order                    = LOGFBANK_DIM + 1;//ctx_header->kws_input_dim;
    float *features                 = context->features;
    short *out_buffer               = context->out_buffer; 
    float energy                    = 0.0f;
    float *logfbank                 = (float *)&e_buffer[0]; 
    float *temp                     = (float *)&r_buffer[0] ;

#ifdef OPEN_PRINTF
    printf(" | logfbank123");
#endif
   
    memset(features, 0, frame_num_per_context * ctx_header->features_dim_per_frame * sizeof(float));
    if (-1 == PreEmph(out_buffer, (void *)preemph_buffer_tmp, ctx_header->frame_num_per_context * frame_length, context->vad)) {
        return -1;
    }
    
    if(context->vad == 0) {
        memcpy(preemph_buffer, &preemph_buffer_tmp[SHIFT_SIZE], sizeof(int) * (FRAME_SIZE - SHIFT_SIZE));
#ifdef OPEN_DEBUG_PRINTF
        float *_samples = &preemph_buffer[0];
        printf ("\n==samples: %.7f  %.7f\n", _samples[0], _samples[1]);
        printf ("samples: %.7f  %.7f\n", _samples[160+0], _samples[160+1]);
        printf ("samples: %.7f  %.7f\n", _samples[160*2+0], _samples[160*2+1]);
#endif
        return -1;
    }
    
    for (int j = 0; j < ctx_header->frame_num_per_context; j++) {
        memcpy(&preemph_buffer[FRAME_SIZE - SHIFT_SIZE], &preemph_buffer_tmp[j * SHIFT_SIZE], sizeof(int) * SHIFT_SIZE);
#ifdef OPEN_DEBUG_PRINTF
        float *_samples = &preemph_buffer[0];
        printf ("\nsamples: %.7f  %.7f\n", _samples[0], _samples[1]);
        printf ("samples: %.7f  %.7f\n", _samples[160+0], _samples[160+1]);
        printf ("samples: %.7f  %.7f\n", _samples[160*2+0], _samples[160*2+1]);
#endif
        LogFbank((void *)preemph_buffer, &energy, logfbank, ctx_header->sample_rate, WIN_SIZE, FFT_SIZE, LOGFBANK_DIM);
        logfbank[fb_order - 1] = lognf(energy);
#ifdef OPEN_DEBUG_PRINTF
        printf ("\nfbank:");
        for(int i = 0; i<fb_order; i++) {
            if(i%10==0) printf("\n");
            printf("%10.7  f", logfbank[i]);
        }
#endif
        cvector_pushback(s_logfbank_stream, (void *)&logfbank[0]);

        // padding
        if (cvector_length(s_logfbank_stream) == 1) {
            cvector_pushback(s_logfbank_stream, (void *)&logfbank[0]);
            cvector_pushback(s_logfbank_stream, (void *)&logfbank[0]);
        }
        
        if (cvector_length(s_logfbank_stream) == 5) {
            float *_logfbank0 = cvector_begin(s_logfbank_stream);
            float *_logfbank1 = _logfbank0 + 1 * fb_order;
            //float *_logfbank2 = _logfbank0 + 2 * fb_order;
            float *_logfbank3 = _logfbank0 + 3 * fb_order;
            float *_logfbank4 = _logfbank0 + 4 * fb_order;
            for (int k = 0; k < fb_order; k++) {
                temp[k] = (-2 * _logfbank0[k] - _logfbank1[k] + _logfbank3[k] + 2 * _logfbank4[k]) / 10;
            }
#ifdef OPEN_DEBUG_PRINTF
            printf ("\ndelta:");
            for(int i = 0; i<fb_order; i++) {
                if(i%10==0) printf("\n");
                printf("%10.7f  ", temp[i]);
            }
#endif    
            cvector_pushback(s_delta_stream, (void *)&temp[0]);
        
            // padding
            if (cvector_length(s_delta_stream) == 1) {
                cvector_pushback(s_delta_stream, (void *)&temp[0]);
                cvector_pushback(s_delta_stream, (void *)&temp[0]);
            }
        }

        if (cvector_length(s_delta_stream) == 5) {
            float *_s_delta_stream0 = cvector_begin(s_delta_stream);
            float *_s_delta_stream1 = _s_delta_stream0 + 1 * fb_order;
            //float *_s_delta_stream2 = _s_delta_stream0 + 2 * fb_order;
            float *_s_delta_stream3 = _s_delta_stream0 + 3 * fb_order;
            float *_s_delta_stream4 = _s_delta_stream0 + 4 * fb_order;
            for (int k = 0; k < fb_order; k++) {
                temp[k] = (-2 * _s_delta_stream0[k] - _s_delta_stream1[k] + _s_delta_stream3[k] + 2 * _s_delta_stream4[k]) / 10;
            }
#ifdef OPEN_DEBUG_PRINTF
            printf ("\ndouble_delta:");
            for(int i = 0; i<fb_order; i++) {
                if(i%10==0) printf("\n");
                printf("%.7f\t", temp[i]);
            }
#endif    
            int index = j * ctx_header->features_dim_per_frame;
            cvector_val_at(s_logfbank_stream, 0, &features[index]);
            cvector_val_at(s_delta_stream, 2, &features[index + fb_order]);
            memcpy(&features[index + 2 * fb_order], &temp[0], sizeof(float)*fb_order);

#ifdef OPEN_DEBUG_PRINTF
            for(int i = 0; i<123; i++) {
                if(i%5==0) printf("\n");
                printf("%16.5f", features[index + i]);
            }
#endif    
        }
        
        if (cvector_length(s_logfbank_stream) == 5) cvector_rm_at(s_logfbank_stream, 0);
        if (cvector_length(s_delta_stream) == 5) cvector_rm_at(s_delta_stream, 0);
        memcpy(preemph_buffer, &preemph_buffer[SHIFT_SIZE], sizeof(int) * (FRAME_SIZE - SHIFT_SIZE));
    }

    return 0;
}

ATTRIBUTE_IRAM0_TEXT static int _VspDoLogFbankM2N(VSP_CONTEXT *context)
{
    VSP_CONTEXT_HEADER *ctx_header  = context->ctx_header;
    int frame_num_per_context       = ctx_header->frame_num_per_context;
    int fbank_shift_frame_num       = FEATURE_GROUP_NUM - frame_num_per_context;
    float *features                 = context->features;

#ifdef OPEN_PRINTF
    printf(" | m2n");
#endif
    // logfbank shift
    if (FEATURE_GROUP_NUM > frame_num_per_context) {
        memcpy(tmp_buffer, &s_features[frame_num_per_context * ctx_header->features_dim_per_frame]
                , fbank_shift_frame_num * ctx_header->features_dim_per_frame * sizeof(short));
        memcpy(s_features, tmp_buffer
                ,  fbank_shift_frame_num * ctx_header->features_dim_per_frame * sizeof(short));
        memset(&s_features[fbank_shift_frame_num* ctx_header->features_dim_per_frame], 0
                , frame_num_per_context * ctx_header->features_dim_per_frame * sizeof(short));
    }

    for (int j = 0; j < frame_num_per_context; j++) {
        for (int i = 0; i < ctx_header->features_dim_per_frame; i++) {
            int index = (j + fbank_shift_frame_num) * ctx_header->features_dim_per_frame + i;
            float float_32 = 0.f;
            if (ctx_header->features_dim_per_frame == 123) {
                float_32 = (features[j * ctx_header->features_dim_per_frame + i] - fbank_means_123[i]) / fbank_stds_123[i];
            } else if (ctx_header->features_dim_per_frame == 40) {
                float_32 = (features[j * ctx_header->features_dim_per_frame + i] - fbank_means_40[i]) / fbank_stds_40[i];
            } else {
#ifdef OPEN_ERROR_PRINTF
                printf("\n\t[error] the features_dim_per_frame dim[%d] is invalid!!\n", ctx_header->features_dim_per_frame);
#endif
            }
            s_features[index] = VspFloat32ToFloat16(*(unsigned int *)&float_32);
        }
    }
    
    int features_dim = OwlKwsGetSnpuFeatsDim();
    void *snpu_features = OwlKwsGetSnpuFeatsBuffer(context->snpu_buffer);
    xthal_dcache_region_invalidate(context->snpu_buffer, context->ctx_header->snpu_buffer_size * sizeof(SNPU_FLOAT));
    memcpy(snpu_features, s_features, features_dim * sizeof(SNPU_FLOAT));
    xthal_dcache_region_writeback(context->snpu_buffer, context->ctx_header->snpu_buffer_size * sizeof(SNPU_FLOAT));

#ifdef OPEN_PRINTF
    printf(" | finish\n");
#endif

    return 0;
}

ATTRIBUTE_IRAM0_TEXT static int _CalcRollbackCtxIndex(VSP_CONTEXT *context)
{
    VSP_CONTEXT    *prev_context = NULL;
    unsigned int roolback_ctx_index = context->ctx_index > CONFIG_VSP_VPA_EXAMPLE_VAD_LATENCY ? context->ctx_index - CONFIG_VSP_VPA_EXAMPLE_VAD_LATENCY : 0;
   
    // rollback the context when the vad is invalid
    for (int i = roolback_ctx_index; i <= context->ctx_index; i++) {
        prev_context = VspProcessGetContext(context, i);
        if (prev_context->vad == 0) {
            return i;
        }
    }

    return 0;
}

//=================================================================================================

ATTRIBUTE_IRAM0_TEXT int VspDoLogFbank(VSP_CONTEXT *context)
{
    int                  fb_order     = LOGFBANK_DIM + 1;//ctx_header->kws_input_dim;
    VSP_CONTEXT         *prev_context = NULL;
    static unsigned char last_vad     = 0;
    
#ifdef OPEN_PRINTF
    printf(" | logfbank");
#endif
    // vad is low
    if (!context->vad) {
        last_vad = context->vad;
        return 0;
    }

    if (context->ctx_index <= 1)return 0;
    
    if (!last_vad) { // the vad is just pulled up 
        // initialize cvector
        if (s_logfbank_stream) cvector_destroy(s_logfbank_stream);
        if (s_delta_stream) cvector_destroy(s_delta_stream);
        s_logfbank_stream = cvector_create(sizeof(float) * fb_order);
        s_delta_stream = cvector_create(sizeof(float) * fb_order);
        memset (s_features, 0 , sizeof(s_features));
       
        // Rollback several frames to calc logfbank
        unsigned int start_ctx_index = context->ctx_index > CONFIG_VSP_VPA_EXAMPLE_VAD_LATENCY ? context->ctx_index - CONFIG_VSP_VPA_EXAMPLE_VAD_LATENCY : 0;
        unsigned int roolback_ctx_index = _CalcRollbackCtxIndex(context);
        if (start_ctx_index != roolback_ctx_index) start_ctx_index = roolback_ctx_index;
        
        prev_context = VspProcessGetContext(context, start_ctx_index);
#ifdef OPEN_DEBUG_PRINTF
        printf ("vad:%d, ctx:%d, cur_ctx:%d\n", prev_context->vad, start_ctx_index, context->ctx_index);
#endif
        prev_context->vad = 0; // tell preEmph need reset last_sample
        _VspDoLogFbank123(prev_context);
        _VspDoLogFbankM2N(prev_context);
        for (int i = start_ctx_index + 1; i <= context->ctx_index; i++) {
            prev_context = VspProcessGetContext(context, i);
            prev_context->vad = 1;
            _VspDoLogFbank123(prev_context);
            _VspDoLogFbankM2N(prev_context);
        }
        last_vad = context->vad;
    }
    else {
        if (!s_logfbank_stream) s_logfbank_stream = cvector_create(sizeof(float) * fb_order);
        if (!s_delta_stream) s_delta_stream = cvector_create(sizeof(float) * fb_order);
        
        _VspDoLogFbank123(context);
        _VspDoLogFbankM2N(context);
    }

    return 0;
}


//=================================================================================================

int VspDoSnpuTask(VSP_CONTEXT *context)
{
    static unsigned char last_vad = 0;
    SNPU_TASK s_snpu_task;
    
    // vad
    if (!context->vad) last_vad = context->vad;
    if (!context->vad || context->ctx_index < 5) {
        return 0;
    }
    
    VSP_CONTEXT *prev_context;
    VSP_CONTEXT *curr_context;

    if (!last_vad) { // The vad is just pulled up 
        // Rollback several frames to run snpu
        unsigned int start_ctx_index = context->ctx_index > CONFIG_VSP_VPA_EXAMPLE_VAD_LATENCY ? context->ctx_index - CONFIG_VSP_VPA_EXAMPLE_VAD_LATENCY : 0;
        unsigned int roolback_ctx_index = _CalcRollbackCtxIndex(context);
        if (start_ctx_index != roolback_ctx_index) start_ctx_index = (context->ctx_index - roolback_ctx_index) < 4 ? context->ctx_index : roolback_ctx_index + 4;
        else start_ctx_index = context->ctx_index > (start_ctx_index + 4) ? start_ctx_index + 4 : context->ctx_index;
#ifdef OPEN_DEBUG_PRINTF
        printf ("       ctx:%d, cur_ctx:%d\n", start_ctx_index - 1, context->ctx_index);
#endif
        prev_context = VspProcessGetContext(context, start_ctx_index - 1);

        // Cleanup the LSTM State of the first context
        void * kws_state = OwlKwsGetSnpuStateBuffer(prev_context->snpu_buffer);
        unsigned int kws_state_dim = OwlKwsGetSnpuStateDim();
        xthal_dcache_region_invalidate(kws_state, kws_state_dim * sizeof(SNPU_FLOAT));
        memset(kws_state, 0, sizeof(SNPU_FLOAT) * kws_state_dim);
        xthal_dcache_region_writeback(kws_state, kws_state_dim * sizeof(SNPU_FLOAT));

        for (int i = start_ctx_index; i <= context->ctx_index; i++) {
            curr_context = VspProcessGetContext(context, i);
            OwlKwsInitSnpuTask(&s_snpu_task);
            s_snpu_task.input  = OwlKwsGetSnpuFeatsBuffer(prev_context->snpu_buffer);
            s_snpu_task.output = OwlKwsGetSnpuStateBuffer(curr_context->snpu_buffer);
            SnpuRunTask(&s_snpu_task, (void *)curr_context);
            prev_context = curr_context;
        }
        last_vad = context->vad;
    } else {
        prev_context = VspProcessGetContext(context, context->ctx_index - 1);
        curr_context = context;
        OwlKwsInitSnpuTask(&s_snpu_task);
        s_snpu_task.input  = OwlKwsGetSnpuFeatsBuffer(prev_context->snpu_buffer);
        s_snpu_task.output = OwlKwsGetSnpuStateBuffer(curr_context->snpu_buffer);
        SnpuRunTask(&s_snpu_task, (void *)curr_context);
    }
    
    return 0;
}

//=================================================================================================

unsigned char g_kws_index = 0;
int VspUpdateKws(VSP_CONTEXT *context)
{
    context->kws = g_kws_index;
    return 0;
}

int VspSetKws(unsigned char kws_index)
{
    g_kws_index = kws_index;
    return 0;
}

