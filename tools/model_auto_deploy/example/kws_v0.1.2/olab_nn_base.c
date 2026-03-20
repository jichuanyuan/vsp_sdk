#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <xtensa/config/core-isa.h>
#include "xa_type_def.h"
#include "xa_nnlib_api.h"
#include "xa_nnlib_cfsmn_api.h"
#include <xa_nnlib_standards.h>
#include <xa_nnlib_kernels_api.h>
#include "olab_nn_base.h"

int olab_nn_transpose_16x16(TransposeConfig *cfg, coeff_t **p_in, coeff_t **p_out)
{
    // [batch, width, channel]
    int n = 0;
    int index = 0;
    for (int m = 0; m < BATCH; m++) {
        n = 0;
        for (int j = 0; j < cfg->channel; j++) {
            for (int k = 0; k < cfg->width; k++) {
                index = k * cfg->channel + j;
                p_out[m][n] = p_in[m][index];
                n++;
            }
        }
    }
    return 0;
}

int olab_nn_conv2d_std_selu_16x16(Conv2dConfig *cfg, coeff_t **p_in, const coeff_t *kernel, const coeff_t *bias, coeff_t **p_out, void *p_scratch)
{
    // IN: [batch, height, width, channel]
    int one_batch_out_num = cfg->out_height * cfg->out_width * cfg->out_channels;
    coeff_t *cache_bias = (coeff_t *)malloc(one_batch_out_num * sizeof(coeff_t));
    VALIDATE_PTR(cache_bias);
    for (int i = 0; i < cfg->out_height * cfg->out_width; i++) {
        memcpy(cache_bias + i * cfg->out_channels, bias, cfg->out_channels * sizeof(coeff_t));
    }

    int pad_in_channels = (cfg->in_channels + 3) & ~3;
    int need_pad = (pad_in_channels == cfg->in_channels) ? 0 : 1;
    int one_batch_in_num = cfg->in_height * cfg->in_width * pad_in_channels;
    coeff_t *pad_in;
    if (need_pad) {
        pad_in = (coeff_t *)malloc(one_batch_in_num * sizeof(coeff_t));
        VALIDATE_PTR(pad_in);
        memset(pad_in, 0, one_batch_in_num * sizeof(coeff_t));
    }

    int kernel_size = cfg->kernel_height * cfg->kernel_width * pad_in_channels * cfg->out_channels * sizeof(coeff_t);
    coeff_t *cache_kernel = (coeff_t *)malloc(kernel_size);
    VALIDATE_PTR(cache_kernel);
    memcpy(cache_kernel, kernel, kernel_size);

    coeff_t *tmp_data = (coeff_t *)malloc(one_batch_out_num * sizeof(coeff_t));
    VALIDATE_PTR(tmp_data);

    int err = 0;
    for (int m = 0; m < BATCH; m++) {
        if (need_pad) {
            for (int i = 0; i < cfg->in_height * cfg->in_width; i++) {
                memcpy(pad_in + i * pad_in_channels, p_in[m] + i * cfg->in_channels, cfg->in_channels * sizeof(coeff_t));
            }
        } else {
            pad_in = p_in[m];
        }

        err |= xa_nn_conv2d_std_16x16(tmp_data,
                                      pad_in,
                                      cache_kernel,
                                      cache_bias,
                                      cfg->in_height,
                                      cfg->in_width,
                                      pad_in_channels,
                                      cfg->kernel_height,
                                      cfg->kernel_width,
                                      cfg->out_channels,
                                      cfg->x_stride,
                                      cfg->y_stride,
                                      cfg->x_padding,
                                      cfg->y_padding,
                                      cfg->out_height,
                                      cfg->out_width,
                                      cfg->bias_shift,
                                      cfg->acc_shift,
                                      cfg->out_data_format,
                                      p_scratch);
        err |= xa_nn_vec_selu_16_16_v2(p_out[m], tmp_data, one_batch_out_num,
                                       cfg->act_in_shift, cfg->act_out_shift);
    }

    free(cache_kernel);
    free(cache_bias);
    free(tmp_data);
    if (need_pad)
        free(pad_in);
    return err;
}

int olab_nn_conv2d_depthwise_selu_16x16(DWConv2dConfig *cfg, coeff_t **p_inp, const coeff_t *kernel, const coeff_t *bias,
                         coeff_t **p_out, void *p_scratch)
{
    int one_batch_out_num = cfg->out_height * cfg->out_width * cfg->in_channels * cfg->channels_multiplier;

    coeff_t *tmp_data = (coeff_t *)malloc(one_batch_out_num * sizeof(coeff_t));
    VALIDATE_PTR(tmp_data);

    int pad_kernel_width = (cfg->kernel_width + 3) & ~3;
    int kernel_size = cfg->kernel_height * pad_kernel_width * cfg->in_channels * cfg->channels_multiplier * sizeof(coeff_t);
    coeff_t *cache_kernel = (coeff_t *)malloc(kernel_size);
    VALIDATE_PTR(cache_kernel);
    memcpy(cache_kernel, kernel, kernel_size);

    int bias_size = cfg->in_channels * cfg->channels_multiplier * sizeof(coeff_t);
    coeff_t *cache_bias = (coeff_t *)malloc(bias_size);
    VALIDATE_PTR(cache_bias);
    memcpy(cache_bias, bias, bias_size);

    int err = 0;
    for (int m = 0; m < BATCH; m++) {
        err |= xa_nn_conv2d_depthwise_16x16(tmp_data,
                                            cache_kernel,
                                            p_inp[m],
                                            cache_bias,
                                            cfg->in_height,
                                            cfg->in_width,
                                            cfg->in_channels,
                                            cfg->kernel_height,
                                            pad_kernel_width,
                                            cfg->channels_multiplier,
                                            cfg->x_stride,
                                            cfg->y_stride,
                                            cfg->x_padding,
                                            cfg->y_padding,
                                            cfg->out_height,
                                            cfg->out_width,
                                            cfg->acc_shift,
                                            cfg->bias_shift,
                                            cfg->out_data_format,
                                            p_scratch);
        err |= xa_nn_vec_selu_16_16_v2(p_out[m], tmp_data, one_batch_out_num,
                                       cfg->act_in_shift, cfg->act_out_shift);
    }

    free(cache_kernel);
    free(cache_bias);
    free(tmp_data);
    return err;
}

int olab_nn_conv2d_pointwise_selu_16x16(PWConv2dConfig *cfg, coeff_t **p_inp, const coeff_t *kernel, const coeff_t *bias, coeff_t **p_out)
{
    int one_batch_out_num = cfg->in_height * cfg->in_width * cfg->out_channels;

    coeff_t *tmp_data = (coeff_t *)malloc(one_batch_out_num * sizeof(coeff_t));
    VALIDATE_PTR(tmp_data);

    int pad_in_channels = (cfg->in_channels + 3) & ~3;
    int need_pad = (pad_in_channels == cfg->in_channels) ? 0 : 1;
    int one_batch_in_num = cfg->in_height * cfg->in_width * pad_in_channels;
    coeff_t *pad_in;
    if (need_pad) {
        pad_in = (coeff_t *)malloc(one_batch_in_num * sizeof(coeff_t));
        VALIDATE_PTR(pad_in);
        memset(pad_in, 0, one_batch_in_num * sizeof(coeff_t));
    }

    int kernel_size = pad_in_channels * cfg->out_channels * sizeof(coeff_t);
    coeff_t *cache_kernel = (coeff_t *)malloc(kernel_size);
    VALIDATE_PTR(cache_kernel);
    memcpy(cache_kernel, kernel, kernel_size);

    int bias_size = cfg->out_channels * sizeof(coeff_t);
    coeff_t *cache_bias = (coeff_t *)malloc(bias_size);
    VALIDATE_PTR(cache_bias);
    memcpy(cache_bias, bias, bias_size);

    int err = 0;
    for (int m = 0; m < BATCH; m++) {
        if (need_pad) {
            for (int i = 0; i < cfg->in_height * cfg->in_width; i++) {
                memcpy(pad_in + i * pad_in_channels, p_inp[m] + i * cfg->in_channels, cfg->in_channels * sizeof(coeff_t));
            }
        } else {
            pad_in = p_inp[m];
        }
        err |= xa_nn_conv2d_pointwise_16x16(tmp_data,
                                            cache_kernel,
                                            pad_in,
                                            cache_bias,
                                            cfg->in_height,
                                            cfg->in_width,
                                            pad_in_channels,
                                            cfg->out_channels,
                                            cfg->acc_shift,
                                            cfg->bias_shift,
                                            cfg->out_data_format);
        err |= xa_nn_vec_selu_16_16_v2(p_out[m], tmp_data, one_batch_out_num,
                                       cfg->act_in_shift, cfg->act_out_shift);

    }

    free(cache_kernel);
    free(cache_bias);
    free(tmp_data);
    if (need_pad)
        free(pad_in);
    return err;
}

int olab_nn_cfsmn_selu_16x16x16(CfsmnConfig *cfg, coeff_t **p_in, const coeff_t *kernel0, const coeff_t *bias0, const coeff_t *kernel1,
               const coeff_t *bias1, const coeff_t *memory_weights, coeff_t **p_out, void *p_scratch)
{
    xa_nnlib_shape_t input_shape;
    xa_nnlib_shape_t output_shape;

    int err;
    err = xa_nnlib_cfsmn_get_config(cfg->handle, XA_NNLIB_CFSMN_INPUT_SHAPE, &input_shape);
    if (XA_NNLIB_NO_ERROR != err) {
        printf("Error, %d\n", __LINE__);
        return err;
    }

    err = xa_nnlib_cfsmn_get_config(cfg->handle, XA_NNLIB_CFSMN_OUTPUT_SHAPE, &output_shape);
    if (XA_NNLIB_NO_ERROR != err) {
        printf("Error, %d\n", __LINE__);
        return err;
    }

    int pad_in_channels = (cfg->in_channels + 3) & ~3;
    int need_pad = (pad_in_channels == cfg->in_channels) ? 0 : 1;
    coeff_t *pad_in;
    if (need_pad) {
        pad_in = (coeff_t *)malloc(pad_in_channels * sizeof(coeff_t));
        VALIDATE_PTR(pad_in);
        memset(pad_in, 0, pad_in_channels * sizeof(coeff_t));
    }

    int kernel0_size = pad_in_channels * cfg->mid_channels * sizeof(coeff_t);
    coeff_t *cache_kernel0 = (coeff_t *)malloc(kernel0_size);
    VALIDATE_PTR(cache_kernel0);
    memcpy(cache_kernel0, kernel0, kernel0_size);

    int bias0_size = cfg->mid_channels * sizeof(coeff_t);
    coeff_t *cache_bias0 = (coeff_t *)malloc(bias0_size);
    VALIDATE_PTR(cache_bias0);
    memcpy(cache_bias0, bias0, bias0_size);

    int kernel1_size = cfg->mid_channels * cfg->out_channels * sizeof(coeff_t);
    coeff_t *cache_kernel1 = (coeff_t *)malloc(kernel1_size);
    VALIDATE_PTR(cache_kernel1);
    memcpy(cache_kernel1, kernel1, kernel1_size);

    int bias1_size = cfg->out_channels * sizeof(coeff_t);
    coeff_t *cache_bias1 = (coeff_t *)malloc(bias1_size);
    VALIDATE_PTR(cache_bias1);
    memcpy(cache_bias1, bias1, bias1_size);

    int memory_weights_size = cfg->mid_channels * cfg->memory_weights_width * sizeof(coeff_t);
    coeff_t *cache_memory_weights = (coeff_t *)malloc(memory_weights_size);
    VALIDATE_PTR(cache_memory_weights);
    memcpy(cache_memory_weights, memory_weights, memory_weights_size);

    int one_batch_out_num = cfg->out_channels;
    int one_batch_out_size = one_batch_out_num * sizeof(coeff_t);
    coeff_t *tmp_data = malloc(one_batch_out_size);
    VALIDATE_PTR(tmp_data);

    char *cfsmn_name;
    if (cfg->with_add)
        cfsmn_name = "DFSMN";
    else
        cfsmn_name = "cFSMN";

    for (int m = 0; m < BATCH; m++) {
        xa_nnlib_cfsmn_set_config(cfg->handle, XA_NNLIB_CFSMN_RESTORE_CONTEXT, cfg->in_state[m] + cfg->state_offset);
        if (cfg->with_add)
            xa_nnlib_cfsmn_set_config(cfg->handle, XA_NNLIB_CFSMN_RESTORE_INTERIM_OUTPUT, cfg->pp[m]);
        if (need_pad)
            memcpy(pad_in, p_in[m], cfg->in_channels * sizeof(coeff_t));
        else
            pad_in = p_in[m];

        err |= xa_nnlib_cfsmn_process(cfg->handle,
                                      cfg->scratch,
                                      pad_in,
                                      tmp_data,
                                      cache_memory_weights,
                                      cache_kernel0,
                                      cache_kernel1,
                                      cache_bias0,
                                      cache_bias1,
                                      &input_shape,
                                      &output_shape,
                                      cfsmn_name);
        xa_nnlib_cfsmn_get_config(cfg->handle, XA_NNLIB_CFSMN_RESTORE_CONTEXT, cfg->out_state[m] + cfg->state_offset);
        if (cfg->add_next) {
            xa_nnlib_cfsmn_get_config(cfg->handle, XA_NNLIB_CFSMN_RESTORE_INTERIM_OUTPUT, cfg->pp[m]);
        }
        err |= xa_nn_vec_selu_16_16_v2(p_out[m], tmp_data, cfg->out_channels, cfg->act_in_shift, cfg->act_out_shift);
    }

    free(cache_kernel0);
    free(cache_bias0);
    free(cache_kernel1);
    free(cache_bias1);
    free(cache_memory_weights);
    free(tmp_data);
    if (need_pad)
       free(pad_in);

    return err;
}

int olab_nn_fully_connected_16x16x16(FcConfig *cfg, coeff_t **p_in, const coeff_t *kernel, const coeff_t *bias, coeff_t **p_out)
{
    int pad_in_channels = (cfg->in_channels + 3) & ~3;
    int need_pad = (pad_in_channels == cfg->in_channels) ? 0 : 1;
    coeff_t *pad_in;
    if (need_pad) {
        pad_in = (coeff_t *)malloc(pad_in_channels * sizeof(coeff_t));
        VALIDATE_PTR(pad_in);
        memset(pad_in, 0, pad_in_channels * sizeof(coeff_t));
    }

    int kernel_size = pad_in_channels * cfg->out_channels * sizeof(coeff_t);
    coeff_t *cache_kernel = (coeff_t *)malloc(kernel_size);
    VALIDATE_PTR(cache_kernel);
    memcpy(cache_kernel, kernel, kernel_size);

    int bias_size = cfg->out_channels * sizeof(coeff_t);
    coeff_t *cache_bias = (coeff_t *)malloc(bias_size);
    VALIDATE_PTR(cache_bias);
    memcpy(cache_bias, bias, bias_size);

    int err = 0;
    for (int m = 0; m < BATCH; m++) {
        if (need_pad)
            memcpy(pad_in, p_in[m], cfg->in_channels * sizeof(coeff_t));
        else
            pad_in = p_in[m];

        err |= xa_nn_fully_connected_16x16_16(p_out[m]
                                        , cache_kernel
                                        , pad_in
                                        , cache_bias
                                        , pad_in_channels
                                        , cfg->out_channels
                                        , cfg->acc_shift
                                        , cfg->bias_shift);
    }
    free(cache_kernel);
    free(cache_bias);
    if (need_pad)
        free(pad_in);
    return err;
}

int olab_nn_sigmoid_16_16(coeff_t *p_out, coeff_t *p_inp, int len, int shift)
{
	int err;
	float *float_data = (float *)malloc(len * sizeof(float));  VALIDATE_PTR(float_data);
	float *float_out = (float *)malloc(len * sizeof(float));   VALIDATE_PTR(float_out);
	for (int i = 0; i < len; i++) {
		float_data[i] = (float)(p_inp[i] * 1.f / (1 << shift));
	}
	err = xa_nn_vec_sigmoid_f32_f32(float_out, float_data, len);
	for (int i = 0; i < len; i++) {
		p_out[i] = float_out[i] * (1 << 15);
	}
    free(float_data);
    free(float_out);
	return err;
}

int olab_nn_fully_connected_sigmoid_16x16x16(FcConfig *cfg, coeff_t **p_in, const coeff_t *kernel, const coeff_t *bias, coeff_t **p_out)
{
    int pad_in_channels = (cfg->in_channels + 3) & ~3;
    int need_pad = (pad_in_channels == cfg->in_channels) ? 0 : 1;
    coeff_t *pad_in;
    if (need_pad) {
        pad_in = (coeff_t *)malloc(pad_in_channels * sizeof(coeff_t));
        VALIDATE_PTR(pad_in);
        memset(pad_in, 0, pad_in_channels * sizeof(coeff_t));
    }

    int kernel_size = pad_in_channels * cfg->out_channels * sizeof(coeff_t);
    coeff_t *cache_kernel = (coeff_t *)malloc(kernel_size);
    VALIDATE_PTR(cache_kernel);
    memcpy(cache_kernel, kernel, kernel_size);

    int bias_size = cfg->out_channels * sizeof(coeff_t);
    coeff_t *cache_bias = (coeff_t *)malloc(bias_size);
    VALIDATE_PTR(cache_bias);
    memcpy(cache_bias, bias, bias_size);

    coeff_t *fc_out = (coeff_t *)malloc(cfg->out_channels * sizeof(coeff_t));
    VALIDATE_PTR(fc_out);

    int err = 0;
    for (int m = 0; m < BATCH; m++) {
        if (need_pad)
            memcpy(pad_in, p_in[m], cfg->in_channels * sizeof(coeff_t));
        else
            pad_in = p_in[m];

        err |= xa_nn_fully_connected_16x16_16(fc_out
                                        , cache_kernel
                                        , pad_in
                                        , cache_bias
                                        , pad_in_channels
                                        , cfg->out_channels
                                        , cfg->acc_shift
                                        , cfg->bias_shift);
        err |= olab_nn_sigmoid_16_16(p_out[m], fc_out, cfg->out_channels, cfg->act_in_shift);
    }
    free(cache_kernel);
    free(cache_bias);
    free(fc_out);
    if (need_pad)
        free(pad_in);
    return err;
}
