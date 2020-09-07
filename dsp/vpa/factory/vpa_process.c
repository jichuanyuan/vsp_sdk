/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_process.c: TOP of VSP algorithm library.
 *
 */

#include <autoconf.h>

#include <xtensa/config/core.h>
#include "xtensa/tie/xt_hifi4.h"
#include "xtensa/tie/xt_FP.h"
#include "NatureDSP_types.h"
#include "NatureDSP_Signal.h"

#include <stdlib.h>
#include <string.h>

#include <vsp_context.h>

#include <base/base_reg.h>
#include <base/base_printf.h>

#include <vsp/vsp_process.h>
#include <vsp/vsp_helper.h>

//=================================================================================================

#define M_2PI 6.2831853f
int hanming(float *sample, int length)
{
    float *p = malloc(length * sizeof(float));
    if (p == NULL) return -1;

    float arg = M_2PI / (length - 1);
    for (int i = 0; i < length; i++) {
        p[i] = 0.54f - 0.46f * scl_cosinef(i * arg);
        sample[i] = sample[i] * p[i];
    }

    free(p);

    return 0;
}

extern float twd512[768];
static int _MicCalcAmplitudeAndFrequency(VSP_CONTEXT *context)
{
    VSP_CONTEXT_HEADER *ctx_header  = context->ctx_header;
    int shift_num             = 0;
    int fft_size              = 512;
    int frame_length          = ctx_header->frame_length;
    int frame_num_per_context = ctx_header->frame_num_per_context;
    int sample_rate           = ctx_header->sample_rate;
    int sample_number         = frame_length * frame_num_per_context * sample_rate / 1000;
    float *features           = context->features;

    float *x                   = (float *)malloc(sizeof(float) * fft_size);
    complex_float *fft_cpl_out = (complex_float *)malloc(sizeof(complex_float) * (fft_size + 2));
    float *sample              = malloc(sample_number * sizeof(float));

    if (x == NULL || fft_cpl_out == NULL || sample == NULL) {
        printf ("Malloc failed\n");
        return -1;
    }

    for (int k = 0; k < ctx_header->mic_num; k++) {
        short *mic_buffer = VspProcessGetMicFrame(context, k, 0);
        for(int i=0; i<sample_number; i++) {
            sample[i] = mic_buffer[i]/32768.f;
        }
        //hanming(sample, sample_number);

        memcpy(x, sample, sample_number*sizeof(float));
        for(int i=sample_number; i<fft_size; i++) {
            x[i] = 0;
        }
        fft_realf_ie(fft_cpl_out, x, (complex_float *)&twd512, 1, fft_size);

        float energy_max = 0;
        int fre_max_index = 0;
        for(int i=0; i<fft_size/2+1; i++) {
            float real  = crealf(fft_cpl_out[i]);
            float image = cimagf(fft_cpl_out[i]);
            float mag   = real * real + image * image;
            if (mag > energy_max) {
                energy_max    = mag;
                fre_max_index = i;
            }
        }
        float amplitude = XT_SQRT_S(energy_max) * 2 / fft_size;
        float level     = 20 * scl_log10f(amplitude);
        float frequency = fre_max_index * sample_rate / fft_size;
        features[k*4 + 0] = level;
        features[k*4 + 1] = amplitude;
        features[k*4 + 2] = frequency;
        printf ("Mic%d: [Level:%f dB, Amplitude:%f, Frequency:%f Hz]\n", k, level, amplitude, frequency);
    }

    free(x);
    free(fft_cpl_out);
    free(sample);

    return shift_num;
}

static int _RefCalcAmplitudeAndFrequency(VSP_CONTEXT *context)
{
    VSP_CONTEXT_HEADER *ctx_header  = context->ctx_header;
    int shift_num             = 0;
    int fft_size              = 512;
    int frame_length          = ctx_header->frame_length;
    int frame_num_per_context = ctx_header->frame_num_per_context;
    int sample_rate           = ctx_header->sample_rate;
    int sample_number         = frame_length * frame_num_per_context * sample_rate / 1000;
    float *features           = context->features;
    unsigned int mic_num      = ctx_header->mic_num;

    float *x                   = (float *)malloc(sizeof(float) * fft_size);
    complex_float *fft_cpl_out = (complex_float *)malloc(sizeof(complex_float) * (fft_size + 2));
    float *sample              = malloc(sample_number * sizeof(float));

    if (x == NULL || fft_cpl_out == NULL || sample == NULL) {
        printf ("Malloc failed\n");
        return -1;
    }

    for (int k = 0; k < ctx_header->ref_num; k++) {
        short *ref_buffer = VspProcessGetRefFrame(context, k, 0);
        for(int i=0; i<sample_number; i++) {
            sample[i] = ref_buffer[i]/32768.f;
        }
        //hanming(sample, sample_number);

        memcpy(x, sample, sample_number*sizeof(float));
        for(int i=sample_number; i<fft_size; i++) {
            x[i] = 0;
        }
        fft_realf_ie(fft_cpl_out, x, (complex_float *)&twd512, 1, fft_size);

        float energy_max = 0;
        int fre_max_index = 0;
        for(int i=0; i<fft_size/2+1; i++) {
            float real  = crealf(fft_cpl_out[i]);
            float image = cimagf(fft_cpl_out[i]);
            float mag   = real * real + image * image;
            if (mag > energy_max) {
                energy_max    = mag;
                fre_max_index = i;
            }
        }
        float amplitude = XT_SQRT_S(energy_max) * 2 / fft_size;
        float level     = 20 * scl_log10f(amplitude);
        float frequency = fre_max_index * sample_rate / fft_size;
        features[mic_num*4 + k*4 + 0] = level;
        features[mic_num*4 + k*4 + 1] = amplitude;
        features[mic_num*4 + k*4 + 2] = frequency;
        printf ("Ref%d: [Level:%f dB, Amplitude:%f, Frequency:%f Hz]\n", k, level, amplitude, frequency);
    }

    free(x);
    free(fft_cpl_out);
    free(sample);

    return shift_num;
}

#ifdef CONFIG_VSP_VPA_FACTORY_ENABLE_MIC_CALC_SNR
static float g_noise_mag[CONFIG_MIC_ARRAY_MIC_NUM][10] = {{0.f}};
static float g_signal_mag[CONFIG_MIC_ARRAY_MIC_NUM][10] = {{0.f}};
static int _MicCalcSnr(VSP_CONTEXT *context)
{
    VSP_CONTEXT_HEADER *ctx_header  = context->ctx_header;
    int shift_num             = 0;
    int fft_size              = 512;
    int frame_length          = ctx_header->frame_length;
    int frame_num_per_context = ctx_header->frame_num_per_context;
    int sample_rate           = ctx_header->sample_rate;
    int sample_number         = frame_length * frame_num_per_context * sample_rate / 1000;
    float *features           = context->features;

    if (context->ctx_index < CONFIG_VSP_VPA_FACTORY_SNR_NOISE_SHIFT_TIME) {
        memset (g_noise_mag, 0, sizeof(g_noise_mag));
        memset (g_signal_mag, 0, sizeof(g_signal_mag));
        return 0;
    }

    float *x                   = (float *)malloc(sizeof(float) * fft_size);
    complex_float *fft_cpl_out = (complex_float *)malloc(sizeof(complex_float) * (fft_size + 2));
    float *sample              = malloc(sample_number * sizeof(float));

    if (x == NULL || fft_cpl_out == NULL || sample == NULL) {
        printf ("Malloc failed\n");
        return -1;
    }

    for (int k = 0; k < ctx_header->mic_num; k++) {
        short *mic_buffer = VspProcessGetMicFrame(context, k, 0);
        for(int i=0; i<sample_number; i++) {
            sample[i] = mic_buffer[i]/32768.f;
        }

        memcpy(x, sample, sample_number*sizeof(float));
        for(int i=sample_number; i<fft_size; i++) {
            x[i] = 0;
        }
        fft_realf_ie(fft_cpl_out, x, (complex_float *)&twd512, 1, fft_size);

        for(int i=0; i<fft_size/2+1; i++) {
            float real  = crealf(fft_cpl_out[i]);
            float image = cimagf(fft_cpl_out[i]);
            if (context->ctx_index < CONFIG_VSP_VPA_FACTORY_SNR_NOISE_SHIFT_TIME + 10 && context->ctx_index >= CONFIG_VSP_VPA_FACTORY_SNR_NOISE_SHIFT_TIME) {
                g_noise_mag[k][context->ctx_index - CONFIG_VSP_VPA_FACTORY_SNR_NOISE_SHIFT_TIME] += real * real + image * image;
//                printf ("Mic:%d, noise:%f, idx:%d\n", k, g_noise_mag[k][context->ctx_index - CONFIG_VSP_VPA_FACTORY_SNR_NOISE_SHIFT_TIME], context->ctx_index - CONFIG_VSP_VPA_FACTORY_SNR_NOISE_SHIFT_TIME);
            } else if (context->ctx_index < CONFIG_VSP_VPA_FACTORY_SNR_SIGNAL_SHIFT_TIME + 10 && context->ctx_index >= CONFIG_VSP_VPA_FACTORY_SNR_SIGNAL_SHIFT_TIME) {
                g_signal_mag[k][context->ctx_index - CONFIG_VSP_VPA_FACTORY_SNR_SIGNAL_SHIFT_TIME] += real * real + image * image;
//                printf ("Mic:%d, signal:%f, idx:%d\n", k, g_signal_mag[k][context->ctx_index - CONFIG_VSP_VPA_FACTORY_SNR_SIGNAL_SHIFT_TIME], context->ctx_index - CONFIG_VSP_VPA_FACTORY_SNR_SIGNAL_SHIFT_TIME);
            }
        }
        if (context->ctx_index < CONFIG_VSP_VPA_FACTORY_SNR_SIGNAL_SHIFT_TIME + 10 && context->ctx_index >= CONFIG_VSP_VPA_FACTORY_SNR_SIGNAL_SHIFT_TIME) {
            float ratio = g_signal_mag[k][context->ctx_index - CONFIG_VSP_VPA_FACTORY_SNR_SIGNAL_SHIFT_TIME] / g_noise_mag[k][context->ctx_index - CONFIG_VSP_VPA_FACTORY_SNR_SIGNAL_SHIFT_TIME];
            float snr   = 10 * scl_log10f(ratio);
            features[k*4 + 3] = snr;
            printf ("Mic%d: [SNR:%f]\n", k, snr);
        }
    }

    free(x);
    free(fft_cpl_out);
    free(sample);

    return shift_num;
}
#endif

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
    int result = 0;
    result |= VspProcessInvalidateMicBuffer(context);
    result |= VspProcessInvalidateRefBuffer(context);

#ifdef CONFIG_VSP_VPA_FACTORY_ENABLE_MIC_CALC_AF
    result |= _MicCalcAmplitudeAndFrequency(context);
#endif
#ifdef CONFIG_VSP_VPA_FACTORY_ENABLE_REF_CALC_AF
    result |= _RefCalcAmplitudeAndFrequency(context);
#endif
#ifdef CONFIG_VSP_VPA_FACTORY_ENABLE_MIC_CALC_SNR
    result |= _MicCalcSnr(context);
#endif
    result |= VspProcessWritebackMicBuffer(context);

    return result;
}

//=================================================================================================

int VspProcessStandby(VSP_CONTEXT *context)
{
    int result = 0;
    result |= VspProcessInvalidateMicBuffer(context);
    result |= VspProcessInvalidateRefBuffer(context);

#ifdef CONFIG_VSP_VPA_FACTORY_ENABLE_CALC_AF
    result |= _CalcAmplitudeAndFrequency(context);
#endif
#ifdef CONFIG_VSP_VPA_FACTORY_ENABLE_CALC_SNR
    result |= _CalcSnr(context);
#endif
    result |= VspProcessWritebackMicBuffer(context);

    return result;
}

//=================================================================================================

int VspProcessTalking(VSP_CONTEXT *context)
{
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

