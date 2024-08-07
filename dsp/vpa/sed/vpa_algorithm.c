/* Voice Signal Preprocess
 * Copyright (C) 2001-2024 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_process.c: TOP of VSP algorithm library.
 *
 */

#include <autoconf.h>

#include <stdlib.h>
#include <string.h>

#include <vsp_context.h>

#include <base/base_reg.h>
#include <base/base_printf.h>
#include <base/base_snpu.h>

#include <vsp/vsp_process.h>
#include <vsp/vsp_helper.h>

#include <xtensa/config/core.h>
#include "xtensa/tie/xt_hifi4.h"
#include "xtensa/tie/xt_FP.h"
#include <NatureDSP_types.h>
#include <NatureDSP_Signal.h>

#include "models/model.h"

#define WIN_LENGTH 400      //25ms
#define SHIFT_SIZE 160      //10ms

#define FFT_INPUT_LENGTH 512
#define FFT_OUTPUT_LENGTH (FFT_INPUT_LENGTH/2+1)

static float g_prob_out;

static float win_input[WIN_LENGTH];
static float fft_input[FFT_INPUT_LENGTH];
static float preemph_sample[SHIFT_SIZE];
static float amp_spec[FFT_OUTPUT_LENGTH];

static float twd512[768] = {
      1, 0, 1, 0, 1, 0, 0.99992, -0.012272, 0.9997, -0.024541, 0.99932, -0.036807, 0.9997, -0.024541, 0.9988,
     -0.049068, 0.99729, -0.073565, 0.99932, -0.036807, 0.99729, -0.073565, 0.99391, -0.11022, 0.9988,
     -0.049068, 0.99518, -0.098017, 0.98918, -0.14673, 0.99812, -0.061321, 0.99248, -0.12241, 0.98311,
     -0.18304, 0.99729, -0.073565, 0.98918, -0.14673, 0.9757, -0.2191, 0.99631, -0.085797, 0.98528,
     -0.17096, 0.96698, -0.25487, 0.99518, -0.098017, 0.98079, -0.19509, 0.95694, -0.29028, 0.99391,
     -0.11022, 0.9757, -0.2191, 0.94561, -0.32531, 0.99248, -0.12241, 0.97003, -0.24298, 0.93299, -0.3599,
     0.9909, -0.13458, 0.96378, -0.26671, 0.91911, -0.39399, 0.98918, -0.14673, 0.95694, -0.29028,
     0.90399, -0.42756, 0.9873, -0.15886, 0.94953, -0.31368, 0.88764, -0.46054, 0.98528, -0.17096,
     0.94154, -0.33689, 0.87009, -0.4929, 0.98311, -0.18304, 0.93299, -0.3599, 0.85136, -0.52459, 0.98079,
     -0.19509, 0.92388, -0.38268, 0.83147, -0.55557, 0.97832, -0.20711, 0.91421, -0.40524, 0.81046,
     -0.5858, 0.9757, -0.2191, 0.90399, -0.42756, 0.78835, -0.61523, 0.97294, -0.23106, 0.89322, -0.44961,
     0.76517, -0.64383, 0.97003, -0.24298, 0.88192, -0.4714, 0.74095, -0.67156, 0.96698, -0.25487,
     0.87009, -0.4929, 0.71573, -0.69838, 0.96378, -0.26671, 0.85773, -0.5141, 0.68954, -0.72425, 0.96043,
     -0.27852, 0.84485, -0.535, 0.66242, -0.74914, 0.95694, -0.29028, 0.83147, -0.55557, 0.63439,
     -0.77301, 0.95331, -0.30201, 0.81758, -0.57581, 0.60551, -0.79584, 0.94953, -0.31368, 0.80321,
     -0.5957, 0.57581, -0.81758, 0.94561, -0.32531, 0.78835, -0.61523, 0.54532, -0.83822, 0.94154,
     -0.33689, 0.77301, -0.63439, 0.5141, -0.85773, 0.93734, -0.34842, 0.75721, -0.65317, 0.48218,
     -0.87607, 0.93299, -0.3599, 0.74095, -0.67156, 0.44961, -0.89322, 0.92851, -0.37132, 0.72425,
     -0.68954, 0.41643, -0.90917, 0.92388, -0.38268, 0.70711, -0.70711, 0.38268, -0.92388, 0.91911,
     -0.39399, 0.68954, -0.72425, 0.34842, -0.93734, 0.91421, -0.40524, 0.67156, -0.74095, 0.31368,
     -0.94953, 0.90917, -0.41643, 0.65317, -0.75721, 0.27852, -0.96043, 0.90399, -0.42756, 0.63439,
     -0.77301, 0.24298, -0.97003, 0.89867, -0.43862, 0.61523, -0.78835, 0.20711, -0.97832, 0.89322,
     -0.44961, 0.5957, -0.80321, 0.17096, -0.98528, 0.88764, -0.46054, 0.57581, -0.81758, 0.13458,
     -0.9909, 0.88192, -0.4714, 0.55557, -0.83147, 0.098017, -0.99518, 0.87607, -0.48218, 0.535, -0.84485,
     0.061321, -0.99812, 0.87009, -0.4929, 0.5141, -0.85773, 0.024541, -0.9997, 0.86397, -0.50354, 0.4929,
     -0.87009, -0.012272, -0.99992, 0.85773, -0.5141, 0.4714, -0.88192, -0.049068, -0.9988, 0.85136,
     -0.52459, 0.44961, -0.89322, -0.085797, -0.99631, 0.84485, -0.535, 0.42756, -0.90399, -0.12241,
     -0.99248, 0.83822, -0.54532, 0.40524, -0.91421, -0.15886, -0.9873, 0.83147, -0.55557, 0.38268,
     -0.92388, -0.19509, -0.98079, 0.82459, -0.56573, 0.3599, -0.93299, -0.23106, -0.97294, 0.81758,
     -0.57581, 0.33689, -0.94154, -0.26671, -0.96378, 0.81046, -0.5858, 0.31368, -0.94953, -0.30201,
     -0.95331, 0.80321, -0.5957, 0.29028, -0.95694, -0.33689, -0.94154, 0.79584, -0.60551, 0.26671,
     -0.96378, -0.37132, -0.92851, 0.78835, -0.61523, 0.24298, -0.97003, -0.40524, -0.91421, 0.78074,
     -0.62486, 0.2191, -0.9757, -0.43862, -0.89867, 0.77301, -0.63439, 0.19509, -0.98079, -0.4714,
     -0.88192, 0.76517, -0.64383, 0.17096, -0.98528, -0.50354, -0.86397, 0.75721, -0.65317, 0.14673,
     -0.98918, -0.535, -0.84485, 0.74914, -0.66242, 0.12241, -0.99248, -0.56573, -0.82459, 0.74095,
     -0.67156, 0.098017, -0.99518, -0.5957, -0.80321, 0.73265, -0.6806, 0.073565, -0.99729, -0.62486,
     -0.78074, 0.72425, -0.68954, 0.049068, -0.9988, -0.65317, -0.75721, 0.71573, -0.69838, 0.024541,
     -0.9997, -0.6806, -0.73265, 0.70711, -0.70711, 6.1232e-17, -1, -0.70711, -0.70711, 0.69838,
     -0.71573, -0.024541, -0.9997, -0.73265, -0.6806, 0.68954, -0.72425, -0.049068, -0.9988, -0.75721,
     -0.65317, 0.6806, -0.73265, -0.073565, -0.99729, -0.78074, -0.62486, 0.67156, -0.74095, -0.098017,
     -0.99518, -0.80321, -0.5957, 0.66242, -0.74914, -0.12241, -0.99248, -0.82459, -0.56573, 0.65317,
     -0.75721, -0.14673, -0.98918, -0.84485, -0.535, 0.64383, -0.76517, -0.17096, -0.98528, -0.86397,
     -0.50354, 0.63439, -0.77301, -0.19509, -0.98079, -0.88192, -0.4714, 0.62486, -0.78074, -0.2191,
     -0.9757, -0.89867, -0.43862, 0.61523, -0.78835, -0.24298, -0.97003, -0.91421, -0.40524, 0.60551,
     -0.79584, -0.26671, -0.96378, -0.92851, -0.37132, 0.5957, -0.80321, -0.29028, -0.95694, -0.94154,
     -0.33689, 0.5858, -0.81046, -0.31368, -0.94953, -0.95331, -0.30201, 0.57581, -0.81758, -0.33689,
     -0.94154, -0.96378, -0.26671, 0.56573, -0.82459, -0.3599, -0.93299, -0.97294, -0.23106, 0.55557,
     -0.83147, -0.38268, -0.92388, -0.98079, -0.19509, 0.54532, -0.83822, -0.40524, -0.91421, -0.9873,
     -0.15886, 0.535, -0.84485, -0.42756, -0.90399, -0.99248, -0.12241, 0.52459, -0.85136, -0.44961,
     -0.89322, -0.99631, -0.085797, 0.5141, -0.85773, -0.4714, -0.88192, -0.9988, -0.049068, 0.50354,
     -0.86397, -0.4929, -0.87009, -0.99992, -0.012272, 0.4929, -0.87009, -0.5141, -0.85773, -0.9997,
     0.024541, 0.48218, -0.87607, -0.535, -0.84485, -0.99812, 0.061321, 0.4714, -0.88192, -0.55557,
     -0.83147, -0.99518, 0.098017, 0.46054, -0.88764, -0.57581, -0.81758, -0.9909, 0.13458, 0.44961,
     -0.89322, -0.5957, -0.80321, -0.98528, 0.17096, 0.43862, -0.89867, -0.61523, -0.78835, -0.97832,
     0.20711, 0.42756, -0.90399, -0.63439, -0.77301, -0.97003, 0.24298, 0.41643, -0.90917, -0.65317,
     -0.75721, -0.96043, 0.27852, 0.40524, -0.91421, -0.67156, -0.74095, -0.94953, 0.31368, 0.39399,
     -0.91911, -0.68954, -0.72425, -0.93734, 0.34842, 0.38268, -0.92388, -0.70711, -0.70711, -0.92388,
     0.38268, 0.37132, -0.92851, -0.72425, -0.68954, -0.90917, 0.41643, 0.3599, -0.93299, -0.74095,
     -0.67156, -0.89322, 0.44961, 0.34842, -0.93734, -0.75721, -0.65317, -0.87607, 0.48218, 0.33689,
     -0.94154, -0.77301, -0.63439, -0.85773, 0.5141, 0.32531, -0.94561, -0.78835, -0.61523, -0.83822,
     0.54532, 0.31368, -0.94953, -0.80321, -0.5957, -0.81758, 0.57581, 0.30201, -0.95331, -0.81758,
     -0.57581, -0.79584, 0.60551, 0.29028, -0.95694, -0.83147, -0.55557, -0.77301, 0.63439, 0.27852,
     -0.96043, -0.84485, -0.535, -0.74914, 0.66242, 0.26671, -0.96378, -0.85773, -0.5141, -0.72425,
     0.68954, 0.25487, -0.96698, -0.87009, -0.4929, -0.69838, 0.71573, 0.24298, -0.97003, -0.88192,
     -0.4714, -0.67156, 0.74095, 0.23106, -0.97294, -0.89322, -0.44961, -0.64383, 0.76517, 0.2191,
     -0.9757, -0.90399, -0.42756, -0.61523, 0.78835, 0.20711, -0.97832, -0.91421, -0.40524, -0.5858,
     0.81046, 0.19509, -0.98079, -0.92388, -0.38268, -0.55557, 0.83147, 0.18304, -0.98311, -0.93299,
     -0.3599, -0.52459, 0.85136, 0.17096, -0.98528, -0.94154, -0.33689, -0.4929, 0.87009, 0.15886,
     -0.9873, -0.94953, -0.31368, -0.46054, 0.88764, 0.14673, -0.98918, -0.95694, -0.29028, -0.42756,
     0.90399, 0.13458, -0.9909, -0.96378, -0.26671, -0.39399, 0.91911, 0.12241, -0.99248, -0.97003,
     -0.24298, -0.3599, 0.93299, 0.11022, -0.99391, -0.9757, -0.2191, -0.32531, 0.94561, 0.098017,
     -0.99518, -0.98079, -0.19509, -0.29028, 0.95694, 0.085797, -0.99631, -0.98528, -0.17096, -0.25487,
     0.96698, 0.073565, -0.99729, -0.98918, -0.14673, -0.2191, 0.9757, 0.061321, -0.99812, -0.99248,
     -0.12241, -0.18304, 0.98311, 0.049068, -0.9988, -0.99518, -0.098017, -0.14673, 0.98918, 0.036807,
     -0.99932, -0.99729, -0.073565, -0.11022, 0.99391, 0.024541, -0.9997, -0.9988, -0.049068, -0.073565,
     0.99729, 0.012272, -0.99992, -0.9997, -0.024541, -0.036807, 0.99932
};

#define M_2PI 6.2831853f
static int _Hanming(float *sample, float *out, int length)
{
    float *p = malloc(length * sizeof(float));
    if (p == NULL) return -1;

    float arg = M_2PI / (length - 1);
    for (int i = 0; i < length; i++) {
        p[i] = 0.54f - 0.46f * scl_cosinef(i * arg);
        out[i] = sample[i] * p[i];
    }

    free(p);

    return 0;
}

static int _ShiftWindow(float *in, float *out, int win_length, int shift_length)
{
    if (!in || !out || (win_length < shift_length)) {
        printf("[ERROR]unsupport input: %s ", __func__);
        return -1;
    }

    int history_length = win_length - shift_length;
    //移窗， 保留15MS历史数据
    memmove(out, out + shift_length, history_length * sizeof(float));

    //填入10MS新数据
    memcpy(out + history_length, in, shift_length * sizeof(float));

    return 0;
}

static int _AmpSpec(float *signal, float *amp_spec, int win_length, int nfft)
{
    int nfft_outnum = nfft/2+1;
    float *x = malloc (sizeof(float) * nfft);
    complex_float *fft_cpl_out = (complex_float *) malloc (sizeof(complex_float) * nfft_outnum);
    memset(fft_cpl_out, 0, nfft_outnum * sizeof(complex_float));

    if (!x || !fft_cpl_out) {
        return -1;
    }

    memcpy(x, signal, win_length * sizeof(float));
    for(int i = win_length; i < nfft; i++) {
        x[i] = 0;
    }

    fft_realf_ie(fft_cpl_out, x, (complex_float *)&twd512, 1, nfft);

    for(int i = 0; i < nfft_outnum; i++) {
        float real  = crealf(fft_cpl_out[i]);
        float image = cimagf(fft_cpl_out[i]);
        amp_spec[i] = XT_SQRT_S(real * real + image * image);
    }

#if 0
    for (int i = 0; i < 8 /*nfft/2*/; i++) {
        printf ("%f,", amp_spec[i]);
    }
    printf ("\n");
#endif

    free(fft_cpl_out);
    free(x);

    return 0;
}

//==========================================================================================================
int VpaSedInit(VSP_CONTEXT_HEADER *ctx_header)
{
    unsigned int ctx_size           = ctx_header->ctx_size;
    unsigned int ctx_num            = ctx_header->ctx_num;
    void *ctx_buffer                = ctx_header->ctx_buffer;

    memset(ctx_buffer, 0, ctx_size * ctx_num);
    return 0;
}

int VpaSedProcess(VSP_CONTEXT *context)
{
    if (context->ctx_index < 2) return 0;

    SNPU_TASK s_snpu_task;

    VSP_CONTEXT_HEADER *ctx_header = context->ctx_header;

    int frame_sample_num            = ctx_header->frame_length * ctx_header->sample_rate / 1000;
    int context_sample_num          = frame_sample_num * ctx_header->frame_num_per_context;
    int context_sample_length       = context_sample_num * sizeof(SAMPLE);

    VSP_CONTEXT *prev_context = VspProcessGetContext(context, context->ctx_index - 1);
    VSP_CONTEXT *curr_context = context;


    short *cur_mic_buffer = VspProcessGetMicFrame(context, 0, 0);
    xthal_dcache_region_invalidate(cur_mic_buffer, context_sample_length);

    memcpy(context->out_buffer, cur_mic_buffer, context_sample_length);

    for (int m = 0; m < SHIFT_SIZE; m++) {
        preemph_sample[m] =(float)cur_mic_buffer[m] / 32768.0f; // 数据归一化
    }

    _ShiftWindow(preemph_sample, win_input, WIN_LENGTH, SHIFT_SIZE); // 移窗

    _Hanming(win_input, fft_input, WIN_LENGTH); // 窗函数

    _AmpSpec(fft_input, amp_spec, WIN_LENGTH, FFT_INPUT_LENGTH); // 幅度谱

    int features_dim = SedGetSnpuFeatsDim();

    SNPU_FLOAT *snpu_features = SedGetSnpuFeatsBuffer(curr_context->snpu_buffer);
    xthal_dcache_region_invalidate(curr_context->snpu_buffer, ctx_header->snpu_buffer_size);
    for (int j = 0; j < features_dim; j++) {
        snpu_features[j] = VspFloat32ToFloat16(*(unsigned int *)&amp_spec[j]);
    }
    xthal_dcache_region_writeback(curr_context->snpu_buffer, ctx_header->snpu_buffer_size);

    SedInitSnpuTask(&s_snpu_task);

    s_snpu_task.input  = SedGetSnpuFeatsBuffer(prev_context->snpu_buffer);
    s_snpu_task.output = SedGetSnpuStateBuffer(curr_context->snpu_buffer);

    SnpuRunTask(&s_snpu_task, (void *)curr_context);

    return 0;
}

int VpaSedResultUpdate(VSP_CONTEXT *context)
{
    VSP_CONTEXT_HEADER *ctx_header = context->ctx_header;

    int frame_sample_num            = ctx_header->frame_length * ctx_header->sample_rate / 1000;
    int context_sample_num          = frame_sample_num * ctx_header->frame_num_per_context;

    short *out_dest = context->out_buffer + context_sample_num;

    context->kws = g_prob_out * 100 + 100;

    for (int i = 0; i < context_sample_num; i++) {
        out_dest[i] = (short)(32767 * g_prob_out);
    }
    printf("update: %f\n", context->ctx_index, g_prob_out);

    xthal_dcache_region_writeback(out_dest, context_sample_num * sizeof(short));

    return 0;
}

int VpaSedModelCallback(unsigned int module_id, unsigned int state, void *private_data)
{
    VSP_CONTEXT *context = (VSP_CONTEXT *)private_data;
    xthal_dcache_region_invalidate(context->snpu_buffer, context->ctx_header->snpu_buffer_size);

    unsigned short *proOut = SedGetSnpuOutBuffer(context->snpu_buffer);
    unsigned int proOut_int = VspFloat16toFloat32(proOut[0]);
    g_prob_out = *((float*)&proOut_int);

    // printf("%d | snpu: %f\n", context->ctx_index, g_prob_out);

    return 0;
}

