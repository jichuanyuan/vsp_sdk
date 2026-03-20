#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <base/base_printf.h>
#include <xtensa/config/core-isa.h>
#include "xa_type_def.h"
#include "xa_nnlib_api.h"
#include "xa_nnlib_gru_api.h"
#include "xa_nnlib_standards.h"
#include "xa_nnlib_kernels_api.h"
#include "olab_nnsnore_base.h"

int olab_nnsnore_transpose_16x16(TransposeConfig *cfg, coeff_t **p_in, coeff_t **p_out)
{
    // [batch, width, channel]
    int n = 0;
    int index = 0;
    for (int m = 0; m < BATCH; m++) {
        n = 0;
        for (int j = 0; j < cfg->width; j++) {
            for (int k = 0; k < cfg->channel; k++) {
                index = k * cfg->width + j;
                p_out[m][n] = p_in[m][index];
                n++;
            }
        }
    }
    return 0;
}

int olab_nnsnore_conv2d_std_16x16(Conv2dConfig *cfg, coeff_t **p_in, const coeff_t *kernel, const coeff_t *bias, coeff_t **p_out, void *p_scratch)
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

    int err = 0;
    for (int m = 0; m < BATCH; m++) {
        if (need_pad) {
            int n = 0;
            for (int i = 0; i < cfg->in_height * cfg->in_width; i++) {
            	memcpy(pad_in + i * pad_in_channels, p_in[m] + i * cfg->in_channels, cfg->in_channels * sizeof(coeff_t));
            }
        } else {
            pad_in = p_in[m];
        }

        err |= xa_nn_conv2d_std_16x16(p_out[m],
                                      pad_in,
                                      (coeff_t *)kernel,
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
    }

    free(cache_bias);
    if (need_pad)
        free(pad_in);
    return err;
}

int olab_nnsnore_conv2d_std_selu_16x16(Conv2dConfig *cfg, coeff_t **p_in, const coeff_t *kernel, const coeff_t *bias, coeff_t **p_out, void *p_scratch)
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
            int n = 0;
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

        if (err != 0){
        	printf("conv error\n");
        }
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

int olab_nnsnore_conv2d_depthwise_16x16(DWConv2dConfig *cfg, coeff_t **p_inp, const coeff_t *kernel, const coeff_t *bias,
                         coeff_t **p_out, void *p_scratch)
{
    int pad_kernel_width = (cfg->kernel_width + 3) & ~3;
    int pad_in_width;
    if (pad_kernel_width > cfg->in_width) {
    	pad_in_width = (cfg->out_width - 1) * cfg->x_stride + pad_kernel_width - 2 * cfg->x_padding;
    } else {
    	pad_in_width = cfg->in_width;
    }
    int need_pad = (pad_in_width == cfg->in_width) ? 0 : 1;
    coeff_t *pad_in;
    if (need_pad) {
    	pad_in = (coeff_t *)malloc(pad_in_width * cfg->in_height * cfg->in_channels * sizeof(coeff_t));
    	VALIDATE_PTR(pad_in);
    	memset(pad_in, 0, pad_in_width * cfg->in_height * cfg->in_channels * sizeof(coeff_t));
    }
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
    	if (need_pad) {
    		for (int c = 0; c < cfg->in_channels; c++) {
    			memcpy(pad_in + c * pad_in_width, p_inp[m] + c * cfg->in_width, cfg->in_width * sizeof(coeff_t));
    		}
    	} else {
    		pad_in = p_inp[m];
    	}
        err |= xa_nn_conv2d_depthwise_16x16(p_out[m],
                                            cache_kernel,
                                            pad_in,
                                            cache_bias,
                                            cfg->in_height,
                                            pad_in_width,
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
    }

    free(cache_kernel);
    free(cache_bias);
    if (need_pad)
        free(pad_in);
    return err;
}

int olab_nnsnore_conv2d_pointwise_selu_16x16(PWConv2dConfig *cfg, coeff_t **p_inp, const coeff_t *kernel, const coeff_t *bias, coeff_t **p_out)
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
            int n = 0;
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

void *setup_weights_and_biases(xa_nnlib_gru_weights_t *weights,
                              xa_nnlib_gru_biases_t *biases,
	                          const coeff_t *w_z,
	                          const coeff_t *u_z,
	                          const coeff_t *b_z,
	                          const coeff_t *w_r,
	                          const coeff_t *u_r,
	                          const coeff_t *b_r,
	                          const coeff_t *w_h,
	                          const coeff_t *u_h,
	                          const coeff_t *b_ih,
	                          const coeff_t *b_hh,
                              int in_feats,
                              int out_feats,
                              int pad_flag)
{
	int pad = XA_PAD_BYTES * pad_flag;
    CHECK_PTR_RETURN_NULL(weights, "Allocation for weights");
    CHECK_PTR_RETURN_NULL(biases, "Allocation for biases");

    FILL_SHAPE_VECTOR(biases->shape_b_z, out_feats);
    biases->b_z = (coeff_t *)b_z;

    FILL_SHAPE_VECTOR(biases->shape_b_r, out_feats);
    biases->b_r = (coeff_t *)b_r;

    FILL_SHAPE_VECTOR(biases->shape_b_ih, out_feats);
    biases->b_ih  = (coeff_t *)b_ih;

    FILL_SHAPE_VECTOR(biases->shape_b_hh, out_feats);
    biases->b_hh  = (coeff_t *)b_hh;

    FILL_SHAPE_MATRIX(weights->weights16.shape_w_z, out_feats, in_feats);
    weights->weights16.w_z = (coeff_t *)w_z;

    FILL_SHAPE_MATRIX(weights->weights16.shape_u_z, out_feats, out_feats);
    weights->weights16.u_z = (coeff_t *)u_z;

    FILL_SHAPE_MATRIX(weights->weights16.shape_w_r, out_feats, in_feats);
    weights->weights16.w_r = (coeff_t *)w_r;

    FILL_SHAPE_MATRIX(weights->weights16.shape_u_r, out_feats, out_feats);
    weights->weights16.u_r = (coeff_t *)u_r;

    FILL_SHAPE_MATRIX(weights->weights16.shape_w_h, out_feats, in_feats);
    weights->weights16.w_h = (coeff_t *)w_h;

    FILL_SHAPE_MATRIX(weights->weights16.shape_u_h, out_feats, out_feats);
    weights->weights16.u_h = (coeff_t *)u_h;
}

int olab_nnsnore_gru_16x16x16(GruConfig *cfg,
		               coeff_t **p_inp,
		               const coeff_t *w_z,
		               const coeff_t *u_z,
		               const coeff_t *b_z,
		               const coeff_t *w_r,
		               const coeff_t *u_r,
		               const coeff_t *b_r,
		               const coeff_t *w_h,
		               const coeff_t *u_h,
		               const coeff_t *b_ih,
		               const coeff_t *b_hh,
		               coeff_t **p_out,
		               void *p_scratch)
{
    xa_nnlib_shape_t input_shape;
    xa_nnlib_shape_t output_shape;
    xa_nnlib_gru_weights_t weights;
    xa_nnlib_gru_biases_t biases;
    int err;

    setup_weights_and_biases(&weights, &biases, w_z, u_z, b_z, w_r, u_r, b_r, w_h, u_h, b_ih, b_hh, cfg->in_feats, cfg->out_feats, cfg->pad);
    err = xa_nnlib_gru_set_config_pt(cfg->handle, XA_NNLIB_GRU_WEIGHT, &weights);
    if(XA_NNLIB_NO_ERROR != err) {
      printf("Invalid Config, failed with error code: 0x%x \n", err);
      return err;
    }

    err = xa_nnlib_gru_set_config_pt(cfg->handle, XA_NNLIB_GRU_BIAS, &biases);
    if(XA_NNLIB_NO_ERROR != err) {
      printf("Invalid Config, failed with error code: 0x%x \n", err);
      return err;
    }

    err = xa_nnlib_gru_get_config_pt(cfg->handle, XA_NNLIB_GRU_INPUT_SHAPE, &input_shape);
    if(XA_NNLIB_NO_ERROR != err) {
      printf("Invalid Config, failed with error code: 0x%x \n", err);
      return err;
    }

    err = xa_nnlib_gru_get_config_pt(cfg->handle, XA_NNLIB_GRU_OUTPUT_SHAPE, &output_shape);
    if(XA_NNLIB_NO_ERROR != err) {
      printf("Invalid Config, failed with error code: 0x%x \n", err);
      return err;
    }
    for (int m = 0; m < BATCH; m++) {
    	for (int i = 0; i < cfg->in_batch; i++) {
        	xa_nnlib_gru_set_config_pt(cfg->handle, XA_NNLIB_GRU_RESTORE_CONTEXT, cfg->in_state[m] + cfg->state_offset + i * cfg->out_feats);

            err = xa_nnlib_gru_process_pt(cfg->handle,
                      	  	  	  	  p_scratch,
                      	  	  	      p_inp[m] + i * cfg->in_feats,
                      	  	  	      p_out[m] + i * cfg->out_feats,
                      	  	  	  	  &input_shape,
                      	  	  	  	  &output_shape);
    	    xa_nnlib_gru_set_config_pt(cfg->handle, XA_NNLIB_GRU_RESTORE_CONTEXT, p_out[m] + i * cfg->out_feats);
            xa_nnlib_gru_get_config_pt(cfg->handle, XA_NNLIB_GRU_RESTORE_CONTEXT, cfg->out_state[m] + cfg->state_offset +  i * cfg->out_feats);
    	}
    }

    return err;
}

int olab_nnsnore_fully_connected_16x16x16(FcConfig *cfg, coeff_t **p_in, const coeff_t *kernel, const coeff_t *bias, coeff_t **p_out)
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

        err = xa_nn_fully_connected_16x16_16(p_out[m]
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

int olab_nnsnore_sigmoid_32_16(coeff_t **p_out, coeff_t **p_in, int len, int shift)
{
	int err;
	int *tmp_data = (int *)malloc(len * sizeof(int));
    printf("len = %d %p\n", len, tmp_data);
	for (int m = 0; m < BATCH; m++) {
		for (int i = 0; i < len; i++) {
			tmp_data[i] = p_in[m][i] * (1 << shift);
		}
		err = xa_nn_vec_sigmoid_32_16(p_out[m], tmp_data, len);
	}
    free(tmp_data);
	return err;
}
