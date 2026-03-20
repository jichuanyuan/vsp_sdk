#include <base/base_printf.h>
// #include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "xa_nnlib_gru_api.h"
#include "olab_nnsnore_base.h"
#include "weights.h"


static unsigned int max_scratch_size = 0;
static void *p_scratch;
static xa_nnlib_handle_t gru0_handle, gru1_handle;

int OlabNNSnoreInit(void)
{
    unsigned int scratch_size;
    unsigned int persistent_size;
    int err;
    // StandadConv
    Conv2dConfig cfg1;
    cfg1.in_height = 7;
    cfg1.in_channels = 1;
    cfg1.kernel_height = 7;
    cfg1.kernel_width = 5;
    cfg1.y_stride = 1; //x_stride-->width, y_stride-->height
    cfg1.y_padding = 0;
    cfg1.out_height = 1;
    cfg1.input_precision = 16;
    scratch_size = xa_nn_conv2d_std_getsize(cfg1.in_height, cfg1.in_channels, cfg1.kernel_height, cfg1.kernel_width, cfg1.y_stride, cfg1.y_padding, cfg1.out_height, cfg1.input_precision);
    if (scratch_size > max_scratch_size)
        max_scratch_size = scratch_size;

    // DepthwiseConv 1
    DWConv2dConfig cfg2;
    cfg2.in_width = 32;
    cfg2.kernel_height = 1;
    cfg2.kernel_width = 5;
    cfg2.x_stride = 1;
    cfg2.y_stride = 1;
    cfg2.x_padding = 2;
    cfg2.out_width = 32;
    cfg2.input_precision = 16;
    scratch_size = xa_nn_conv2d_depthwise_getsize(cfg2.in_width, cfg2.kernel_height, cfg2.kernel_width, cfg2.x_stride, cfg2.y_stride, cfg2.x_padding, cfg2.out_width, cfg2.input_precision);
    if (scratch_size > max_scratch_size)
        max_scratch_size = scratch_size;

    // DepthwiseConv 2
    DWConv2dConfig cfg3;
    cfg3.in_width = 32;
    cfg3.kernel_height = 1;
    cfg3.kernel_width = 5;
    cfg3.x_stride = 1;
    cfg3.y_stride = 1;
    cfg3.x_padding = 2;
    cfg3.out_width = 32;
    cfg3.input_precision = 16;
    scratch_size = xa_nn_conv2d_depthwise_getsize(cfg3.in_width, cfg3.kernel_height, cfg3.kernel_width, cfg3.x_stride, cfg3.y_stride, cfg3.x_padding, cfg3.out_width, cfg3.input_precision);
    if (scratch_size > max_scratch_size)
        max_scratch_size = scratch_size;

    // DepthwiseConv 3
    DWConv2dConfig cfg4;
    cfg4.in_width = 32;
    cfg4.kernel_height = 1;
    cfg4.kernel_width = 5;
    cfg4.x_stride = 2;
    cfg4.y_stride = 1;
    cfg4.x_padding = 2;
    cfg4.out_width = 16;
    cfg4.input_precision = 16;
    scratch_size = xa_nn_conv2d_depthwise_getsize(cfg4.in_width, cfg4.kernel_height, cfg4.kernel_width, cfg4.x_stride, cfg4.y_stride, cfg4.x_padding, cfg4.out_width, cfg4.input_precision);
    if (scratch_size > max_scratch_size)
        max_scratch_size = scratch_size;

    // DepthwiseConv 4
    DWConv2dConfig cfg5;
    cfg5.in_width = 16;
    cfg5.kernel_height = 1;
    cfg5.kernel_width = 5;
    cfg5.x_stride = 2;
    cfg5.y_stride = 1;
    cfg5.x_padding = 2;
    cfg5.out_width = 8;
    cfg5.input_precision = 16;
    scratch_size = xa_nn_conv2d_depthwise_getsize(cfg5.in_width, cfg5.kernel_height, cfg5.kernel_width, cfg5.x_stride, cfg5.y_stride, cfg5.x_padding, cfg5.out_width, cfg5.input_precision);
    if (scratch_size > max_scratch_size)
        max_scratch_size = scratch_size;

    // DepthwiseConv 5
    DWConv2dConfig cfg6;
    cfg6.in_width = 8;
    cfg6.kernel_height = 1;
    cfg6.kernel_width = 5;
    cfg6.x_stride = 2;
    cfg6.y_stride = 1;
    cfg6.x_padding = 2;
    cfg6.out_width = 4;
    cfg6.input_precision = 16;
    scratch_size = xa_nn_conv2d_depthwise_getsize(cfg6.in_width, cfg6.kernel_height, cfg6.kernel_width, cfg6.x_stride, cfg6.y_stride, cfg6.x_padding, cfg6.out_width, cfg6.input_precision);
    if (scratch_size > max_scratch_size)
        max_scratch_size = scratch_size;

    // DepthwiseConv 6
    DWConv2dConfig cfg7;
    cfg7.in_width = 4;
    cfg7.kernel_height = 1;
    cfg7.kernel_width = 3;
    cfg7.x_stride = 2;
    cfg7.y_stride = 1;
    cfg7.x_padding = 1;
    cfg7.out_width = 2;
    cfg7.input_precision = 16;
    scratch_size = xa_nn_conv2d_depthwise_getsize(cfg7.in_width, cfg7.kernel_height, cfg7.kernel_width, cfg7.x_stride, cfg7.y_stride, cfg7.x_padding, cfg7.out_width, cfg7.input_precision);
    if (scratch_size > max_scratch_size)
        max_scratch_size = scratch_size;

    // DepthwiseConv 7
    DWConv2dConfig cfg8;
    cfg8.in_width = 2;
    cfg8.kernel_height = 1;
    cfg8.kernel_width = 2;
    cfg8.x_stride = 2;
    cfg8.y_stride = 1;
    cfg8.x_padding = 0;
    cfg8.out_width = 1;
    cfg8.input_precision = 16;
    scratch_size = xa_nn_conv2d_depthwise_getsize(cfg8.in_width, cfg8.kernel_height, cfg8.kernel_width, cfg8.x_stride, cfg8.y_stride, cfg8.x_padding, cfg8.out_width, cfg8.input_precision);
    if (scratch_size > max_scratch_size)
        max_scratch_size = scratch_size;

    xa_nnlib_gru_init_config_t gru0_config;
    gru0_config.in_feats = 64;
    gru0_config.out_feats = 64;
    gru0_config.coeff_Qformat = 15;
    gru0_config.io_Qformat = 12;
    gru0_config.bias_Qformat = 15;
    gru0_config.pad = 0;
    gru0_config.precision = XA_NNLIB_GRU_16bx16b;
    persistent_size = xa_nnlib_gru_get_persistent_fast_pt(&gru0_config);
    if(persistent_size < 0) {
        printf("Invalid Config, failed with error code: %d \n", persistent_size);
        return persistent_size;
    }
    gru0_handle = (xa_nnlib_handle_t)malloc(persistent_size);
    err = xa_nnlib_gru_init_pt(gru0_handle, &gru0_config);
    if(XA_NNLIB_NO_ERROR != err) {
    	printf("Invalid Config, failed with error code: 0x%x \n", err);
        return err;
    }

    scratch_size = xa_nnlib_gru_get_scratch_fast_pt(&gru0_config);
    if(scratch_size < 0) {
        printf("Invalid Config, failed with error code: %d \n", scratch_size);
        return scratch_size;
    }
    if (scratch_size > max_scratch_size)
        max_scratch_size = scratch_size;

    xa_nnlib_gru_init_config_t gru1_config;
    gru1_config.in_feats = 64;
    gru1_config.out_feats = 64;
    gru1_config.coeff_Qformat = 15;
    gru1_config.io_Qformat = 12;
    gru1_config.bias_Qformat = 15;
    gru1_config.pad = 0;
    gru1_config.precision = XA_NNLIB_GRU_16bx16b;
    persistent_size = xa_nnlib_gru_get_persistent_fast_pt(&gru1_config);
    if(persistent_size < 0) {
        printf("Invalid Config, failed with error code: %d \n", persistent_size);
        return persistent_size;
    }
    gru1_handle = (xa_nnlib_handle_t)malloc(persistent_size);
    err = xa_nnlib_gru_init_pt(gru1_handle, &gru1_config);
    if(XA_NNLIB_NO_ERROR != err) {
    	printf("Invalid Config, failed with error code: 0x%x \n", err);
        return err;
    }

    scratch_size = xa_nnlib_gru_get_scratch_fast_pt(&gru1_config);
    if(scratch_size < 0) {
        printf("Invalid Config, failed with error code: %d \n", scratch_size);
        return scratch_size;
    }
    if (scratch_size > max_scratch_size)
        max_scratch_size = scratch_size;

    p_scratch = malloc(max_scratch_size);
    return 0;
}

int OlabNNSnoreRun16Bit(short **feats, short **in_state, short **out_state, short **rnn_out, int batch_num)
{
	int err;
	int in_width = 40;
	int height = 7;
	int out_width = 32;
	coeff_t *p_out0[BATCH];
    for (int i = 0; i < BATCH; i++) {
    	p_out0[i] = (coeff_t *)malloc(7 * 32 * sizeof(coeff_t));    VALIDATE_PTR(p_out0[i]);
    	for (int h = 0; h < height; h++) {
    		memcpy(p_out0[i] + h * out_width, feats[i] + h * in_width, out_width * sizeof(coeff_t));
    	}
    }

    // StandardConv
    coeff_t **p_in1 = p_out0;
    coeff_t *p_out1[BATCH];
    for (int i = 0; i < BATCH; i++) {
        p_out1[i] = (coeff_t *)malloc(16 * 32 * sizeof(coeff_t));    VALIDATE_PTR(p_out1[i]);
    }

    Conv2dConfig cfg1;
    cfg1.in_height = 7;
    cfg1.in_width = 32;
    cfg1.in_channels = 1;
    cfg1.kernel_height = 7;
    cfg1.kernel_width = 5;
    cfg1.out_channels = 16;
    cfg1.x_stride = 1;
    cfg1.y_stride = 1;
    cfg1.x_padding = 2;
    cfg1.y_padding = 0;
    cfg1.out_height = 1;
    cfg1.out_width = 32;
    cfg1.bias_shift = 14;
    cfg1.acc_shift = -15;
    cfg1.out_data_format = 1;
    cfg1.act_in_shift = 12;
    cfg1.act_out_shift = 12;

    err |= olab_nnsnore_conv2d_std_selu_16x16(&cfg1, p_in1, conv1_conv_weight, conv1_conv_bias, p_out1, p_scratch);
    for (int i = 0; i < BATCH; i++) {
        free(p_out0[i]);
    }

    // DepthwiseConv 1
    coeff_t **p_in2 = p_out1;
    coeff_t *p_out2[BATCH];
    for (int i = 0; i < BATCH; i++) {
        p_out2[i] = malloc(16 * 32 * sizeof(coeff_t));    VALIDATE_PTR(p_out2[i]);
    }
    DWConv2dConfig cfg2;
    cfg2.in_height = 1;
    cfg2.in_width = 32;
    cfg2.in_channels = 16;
    cfg2.kernel_height = 1;
    cfg2.kernel_width = 5;
    cfg2.channels_multiplier = 1;
    cfg2.x_stride = 1;
    cfg2.y_stride = 1;
    cfg2.x_padding = 2;
    cfg2.y_padding = 0;
    cfg2.out_height = 1;
    cfg2.out_width = 32;
    cfg2.bias_shift = 11;
    cfg2.acc_shift = -14;
    cfg2.out_data_format = 0;
    olab_nnsnore_conv2d_depthwise_16x16(&cfg2, p_in2, conv2_depthwise_weight, conv2_depthwise_bias, p_out2, p_scratch);
    for (int i = 0; i < BATCH; i++) {
        free(p_out1[i]);
    }

    coeff_t **p_in3 = p_out2;
    coeff_t *p_out3[BATCH];
    for (int i = 0; i < BATCH; i++) {
        p_out3[i] = malloc(32 * 16 * sizeof(coeff_t));    VALIDATE_PTR(p_out3[i]);
    }
    PWConv2dConfig cfg3;
    cfg3.in_height = 1;
    cfg3.in_width = 32;
    cfg3.in_channels = 16;
    cfg3.out_channels = 16;
    cfg3.bias_shift = 12;
    cfg3.acc_shift = -15;
    cfg3.out_data_format = 1;
    cfg3.act_in_shift = 12;
    cfg3.act_out_shift = 12;
    olab_nnsnore_conv2d_pointwise_selu_16x16(&cfg3, p_in3, conv2_pointwise_weight, conv2_pointwise_bias, p_out3);
    for (int i = 0; i < BATCH; i++) {
        free(p_out2[i]);
    }

    // DepthwiseConv 2
    coeff_t **p_in4 = p_out3;
    coeff_t *p_out4[BATCH];
    for (int i = 0; i < BATCH; i++) {
        p_out4[i] = malloc(16 * 32 * sizeof(coeff_t));    VALIDATE_PTR(p_out4[i]);
    }
    DWConv2dConfig cfg4;
    cfg4.in_height = 1;
    cfg4.in_width = 32;
    cfg4.in_channels = 16;
    cfg4.kernel_height = 1;
    cfg4.kernel_width = 5;
    cfg4.channels_multiplier = 1;
    cfg4.x_stride = 1;
    cfg4.y_stride = 1;
    cfg4.x_padding = 2;
    cfg4.y_padding = 0;
    cfg4.out_height = 1;
    cfg4.out_width = 32;
    cfg4.bias_shift = 10;
    cfg4.acc_shift = -14;
    cfg4.out_data_format = 0;
    olab_nnsnore_conv2d_depthwise_16x16(&cfg4, p_in4, conv3_depthwise_weight, conv3_depthwise_bias, p_out4, p_scratch);
    for (int i = 0; i < BATCH; i++) {
        free(p_out3[i]);
    }

    coeff_t **p_in5 = p_out4;
    coeff_t *p_out5[BATCH];
    for (int i = 0; i < BATCH; i++) {
        p_out5[i] = malloc(32 * 16 * sizeof(coeff_t));    VALIDATE_PTR(p_out5[i]);
    }
    PWConv2dConfig cfg5;
    cfg5.in_height = 1;
    cfg5.in_width = 32;
    cfg5.in_channels = 16;
    cfg5.out_channels = 16;
    cfg5.bias_shift = 12;
    cfg5.acc_shift = -15;
    cfg5.out_data_format = 1;
    cfg5.act_in_shift = 12;
    cfg5.act_out_shift = 12;
    olab_nnsnore_conv2d_pointwise_selu_16x16(&cfg5, p_in5, conv3_pointwise_weight, conv3_pointwise_bias, p_out5);
    for (int i = 0; i < BATCH; i++) {
        free(p_out4[i]);
    }

    // DepthwiseConv 3
    coeff_t **p_in6 = p_out5;
    coeff_t *p_out6[BATCH];
    for (int i = 0; i < BATCH; i++) {
        p_out6[i] = malloc(16 * 16 * sizeof(coeff_t));    VALIDATE_PTR(p_out6[i]);
    }
    DWConv2dConfig cfg6;
    cfg6.in_height = 1;
    cfg6.in_width = 32;
    cfg6.in_channels = 16;
    cfg6.kernel_height = 1;
    cfg6.kernel_width = 5;
    cfg6.channels_multiplier = 1;
    cfg6.x_stride = 2;
    cfg6.y_stride = 1;
    cfg6.x_padding = 2;
    cfg6.y_padding = 0;
    cfg6.out_height = 1;
    cfg6.out_width = 16;
    cfg6.bias_shift = 12;
    cfg6.acc_shift = -16;
    cfg6.out_data_format = 0;
    olab_nnsnore_conv2d_depthwise_16x16(&cfg6, p_in6, conv4_depthwise_weight, conv4_depthwise_bias, p_out6, p_scratch);
    for (int i = 0; i < BATCH; i++) {
        free(p_out5[i]);
    }

    coeff_t **p_in7 = p_out6;
    coeff_t *p_out7[BATCH];
    for (int i = 0; i < BATCH; i++) {
        p_out7[i] = malloc(32 * 16 * sizeof(coeff_t));    VALIDATE_PTR(p_out7[i]);
    }
    PWConv2dConfig cfg7;
    cfg7.in_height = 1;
    cfg7.in_width = 16;
    cfg7.in_channels = 16;
    cfg7.out_channels = 32;
    cfg7.bias_shift = 11;
    cfg7.acc_shift = -15;
    cfg7.out_data_format = 1;
    cfg7.act_in_shift = 11;
    cfg7.act_out_shift = 12;
    olab_nnsnore_conv2d_pointwise_selu_16x16(&cfg7, p_in7, conv4_pointwise_weight, conv4_pointwise_bias, p_out7);
    for (int i = 0; i < BATCH; i++) {
        free(p_out6[i]);
    }

    // DepthwiseConv 4
    coeff_t **p_in8 = p_out7;
    coeff_t *p_out8[BATCH];
    for (int i = 0; i < BATCH; i++) {
        p_out8[i] = malloc(32 * 8 * sizeof(coeff_t));    VALIDATE_PTR(p_out8[i]);
    }
    DWConv2dConfig cfg8;
    cfg8.in_height = 1;
    cfg8.in_width = 16;
    cfg8.in_channels = 32;
    cfg8.kernel_height = 1;
    cfg8.kernel_width = 5;
    cfg8.channels_multiplier = 1;
    cfg8.x_stride = 2;
    cfg8.y_stride = 1;
    cfg8.x_padding = 2;
    cfg8.y_padding = 0;
    cfg8.out_height = 1;
    cfg8.out_width = 8;
    cfg8.bias_shift = 12;
    cfg8.acc_shift = -14;
    cfg8.out_data_format = 0;
    olab_nnsnore_conv2d_depthwise_16x16(&cfg8, p_in8, conv5_depthwise_weight, conv5_depthwise_bias, p_out8, p_scratch);
    for (int i = 0; i < BATCH; i++) {
        free(p_out7[i]);
    }

    coeff_t **p_in9 = p_out8;
    coeff_t *p_out9[BATCH];
    for (int i = 0; i < BATCH; i++) {
        p_out9[i] = malloc(64 * 8 * sizeof(coeff_t));    VALIDATE_PTR(p_out9[i]);
    }
    PWConv2dConfig cfg9;
    cfg9.in_height = 1;
    cfg9.in_width = 8;
    cfg9.in_channels = 32;
    cfg9.out_channels = 64;
    cfg9.bias_shift = 12;
    cfg9.acc_shift = -15;
    cfg9.out_data_format = 1;
    cfg9.act_in_shift = 12;
    cfg9.act_out_shift = 12;
    olab_nnsnore_conv2d_pointwise_selu_16x16(&cfg9, p_in9, conv5_pointwise_weight, conv5_pointwise_bias, p_out9);
    for (int i = 0; i < BATCH; i++) {
        free(p_out8[i]);
    }

    // DepthwiseConv 5
    coeff_t **p_in10 = p_out9;
    coeff_t *p_out10[BATCH];
    for (int i = 0; i < BATCH; i++) {
        p_out10[i] = malloc(64 * 4 * sizeof(coeff_t));    VALIDATE_PTR(p_out10[i]);
    }
    DWConv2dConfig cfg10;
    cfg10.in_height = 1;
    cfg10.in_width = 8;
    cfg10.in_channels = 64;
    cfg10.kernel_height = 1;
    cfg10.kernel_width = 5;
    cfg10.channels_multiplier = 1;
    cfg10.x_stride = 2;
    cfg10.y_stride = 1;
    cfg10.x_padding = 2;
    cfg10.y_padding = 0;
    cfg10.out_height = 1;
    cfg10.out_width = 4;
    cfg10.bias_shift = 11;
    cfg10.acc_shift = -14;
    cfg10.out_data_format = 0;
    olab_nnsnore_conv2d_depthwise_16x16(&cfg10, p_in10, conv6_depthwise_weight, conv6_depthwise_bias, p_out10, p_scratch);
    for (int i = 0; i < BATCH; i++) {
        free(p_out9[i]);
    }

    coeff_t **p_in11 = p_out10;
    coeff_t *p_out11[BATCH];
    for (int i = 0; i < BATCH; i++) {
        p_out11[i] = malloc(64 * 4 * sizeof(coeff_t));    VALIDATE_PTR(p_out11[i]);
    }
    PWConv2dConfig cfg11;
    cfg11.in_height = 1;
    cfg11.in_width = 4;
    cfg11.in_channels = 64;
    cfg11.out_channels = 64;
    cfg11.bias_shift = 12;
    cfg11.acc_shift = -16;
    cfg11.out_data_format = 1;
    cfg11.act_in_shift = 12;
    cfg11.act_out_shift = 12;
    olab_nnsnore_conv2d_pointwise_selu_16x16(&cfg11, p_in11, conv6_pointwise_weight, conv6_pointwise_bias, p_out11);
    for (int i = 0; i < BATCH; i++) {
        free(p_out10[i]);
    }

    // DepthwiseConv 6
    coeff_t **p_in12 = p_out11;
    coeff_t *p_out12[BATCH];
    for (int i = 0; i < BATCH; i++) {
        p_out12[i] = malloc(64 * 2 * sizeof(coeff_t));    VALIDATE_PTR(p_out12[i]);
    }
    DWConv2dConfig cfg12;
    cfg12.in_height = 1;
    cfg12.in_width = 4;
    cfg12.in_channels = 64;
    cfg12.kernel_height = 1;
    cfg12.kernel_width = 3;
    cfg12.channels_multiplier = 1;
    cfg12.x_stride = 2;
    cfg12.y_stride = 1;
    cfg12.x_padding = 1;
    cfg12.y_padding = 0;
    cfg12.out_height = 1;
    cfg12.out_width = 2;
    cfg12.bias_shift = 12;
    cfg12.acc_shift = -13;
    cfg12.out_data_format = 0;
    olab_nnsnore_conv2d_depthwise_16x16(&cfg12, p_in12, conv7_depthwise_weight, conv7_depthwise_bias, p_out12, p_scratch);
    for (int i = 0; i < BATCH; i++) {
        free(p_out11[i]);
    }

    coeff_t **p_in13 = p_out12;
    coeff_t *p_out13[BATCH];
    for (int i = 0; i < BATCH; i++) {
        p_out13[i] = malloc(64 * 2 * sizeof(coeff_t));    VALIDATE_PTR(p_out13[i]);
    }
    PWConv2dConfig cfg13;
    cfg13.in_height = 1;
    cfg13.in_width = 2;
    cfg13.in_channels = 64;
    cfg13.out_channels = 64;
    cfg13.bias_shift = 12;
    cfg13.acc_shift = -16;
    cfg13.out_data_format = 1;
    cfg13.act_in_shift = 12;
    cfg13.act_out_shift = 12;
    olab_nnsnore_conv2d_pointwise_selu_16x16(&cfg13, p_in13, conv7_pointwise_weight, conv7_pointwise_bias, p_out13);
    for (int i = 0; i < BATCH; i++) {
        free(p_out12[i]);
    }

    // DepthwiseConv 7
    coeff_t **p_in14 = p_out13;
    coeff_t *p_out14[BATCH];
    for (int i = 0; i < BATCH; i++) {
        p_out14[i] = malloc(64 * sizeof(coeff_t));    VALIDATE_PTR(p_out14[i]);
    }
    DWConv2dConfig cfg14;
    cfg14.in_height = 1;
    cfg14.in_width = 2;
    cfg14.in_channels = 64;
    cfg14.kernel_height = 1;
    cfg14.kernel_width = 1;
    cfg14.channels_multiplier = 1;
    cfg14.x_stride = 2;
    cfg14.y_stride = 1;
    cfg14.x_padding = 0;
    cfg14.y_padding = 0;
    cfg14.out_height = 1;
    cfg14.out_width = 1;
    cfg14.bias_shift = 13;
    cfg14.acc_shift = -13;
    cfg14.out_data_format = 0;
    olab_nnsnore_conv2d_depthwise_16x16(&cfg14, p_in14, conv8_depthwise_weight, conv8_depthwise_bias, p_out14, p_scratch);
    for (int i = 0; i < BATCH; i++) {
        free(p_out13[i]);
    }

    coeff_t **p_in15 = p_out14;
    coeff_t *p_out15[BATCH];
    for (int i = 0; i < BATCH; i++) {
        p_out15[i] = malloc(64 * sizeof(coeff_t));    VALIDATE_PTR(p_out15[i]);
    }
    PWConv2dConfig cfg15;
    cfg15.in_height = 1;
    cfg15.in_width = 1;
    cfg15.in_channels = 64;
    cfg15.out_channels = 64;
    cfg15.bias_shift = 12;
    cfg15.acc_shift = -17;
    cfg15.out_data_format = 1;
    cfg15.act_in_shift = 12;
    cfg15.act_out_shift = 12;
    olab_nnsnore_conv2d_pointwise_selu_16x16(&cfg15, p_in15, conv8_pointwise_weight, conv8_pointwise_bias, p_out15);
    for (int i = 0; i < BATCH; i++) {
        free(p_out14[i]);
    }

    // GRU
    coeff_t **p_in16 = p_out15;
    coeff_t *p_out16[BATCH];
    for (int i = 0; i < BATCH; i++) {
        p_out16[i] = malloc(64 * sizeof(coeff_t));    VALIDATE_PTR(p_out16[i]);
    }
    GruConfig gru0_cfg;
    gru0_cfg.handle = gru0_handle;
    gru0_cfg.in_state = in_state;
    gru0_cfg.out_state = out_state;
    gru0_cfg.state_offset = 0;
    gru0_cfg.in_feats = 64;
    gru0_cfg.in_batch = 1;
    gru0_cfg.out_feats = 64;
    gru0_cfg.pad = 0;

    olab_nnsnore_gru_16x16x16(&gru0_cfg,
    					p_in16,
    					rnn1_l0_wz,
    					rnn1_l0_uz,
    					rnn1_l0_bz,
    					rnn1_l0_wr,
    					rnn1_l0_ur,
    					rnn1_l0_br,
    					rnn1_l0_wh,
    					rnn1_l0_uh,
    					rnn1_l0_b_ih,
    					rnn1_l0_b_hh,
    					p_out16,
    		            p_scratch);
    for (int i = 0; i < BATCH; i++) {
    	free(p_out15[i]);
    }

    // GRU
    coeff_t **p_in17 = p_out16;
    coeff_t *p_out17[BATCH];
    for (int i = 0; i < BATCH; i++) {
        p_out17[i] = malloc(64 * sizeof(coeff_t));    VALIDATE_PTR(p_out17[i]);
    }
    GruConfig gru1_cfg;
    gru1_cfg.handle = gru1_handle;
    gru1_cfg.in_state = in_state;
    gru1_cfg.out_state = out_state;
    gru1_cfg.state_offset = 64;
    gru1_cfg.in_feats = 64;
    gru1_cfg.in_batch = 1;
    gru1_cfg.out_feats = 64;
    gru1_cfg.pad = 0;


    olab_nnsnore_gru_16x16x16(&gru1_cfg,
    					p_in17,
    					rnn1_l1_wz,
    					rnn1_l1_uz,
    					rnn1_l1_bz,
    					rnn1_l1_wr,
    					rnn1_l1_ur,
    					rnn1_l1_br,
    					rnn1_l1_wh,
    					rnn1_l1_uh,
    					rnn1_l1_b_ih,
    					rnn1_l1_b_hh,
    					p_out17,
    		            p_scratch);

    for (int i = 0; i < BATCH; i++) {
    	free(p_out16[i]);
    }

    // fc
    coeff_t **p_in18 = p_out17;
    coeff_t *p_out18[BATCH];
    for (int i = 0; i < BATCH; i++) {
        p_out18[i] = malloc(1 * sizeof(coeff_t));       VALIDATE_PTR(p_out18[i]);
    }

    FcConfig fc_cfg;
    fc_cfg.in_channels = 64;
    fc_cfg.out_channels = 1;
    fc_cfg.bias_shift = 10;
    fc_cfg.acc_shift = -15;
    olab_nnsnore_fully_connected_16x16x16(&fc_cfg, p_in18, fc1_weight, fc1_bias, p_out18);
    for (int i = 0; i < BATCH; i++) {
        free(p_out17[i]);
    }

	//sigmoid
	coeff_t **p_in19 = p_out18;
	coeff_t **p_out19 = rnn_out;
	int len = 1;
	int shift = 25 - 13;
	olab_nnsnore_sigmoid_32_16(p_out19, p_in19, len, shift);
	for (int m = 0; m < BATCH; m++) {
	    free(p_out18[m]);
	}

    return 0;
}

int OlabNNSnoreDone(void)
{
    free(gru0_handle);
    free(gru1_handle);
    free(p_scratch);
    return 0;
}

const char *OlabNNSnoreGetKwsVersion(void)
{
    return "[16bit]hansheng_0730";
}

int OlabNNSnoreSetNnState(short *nn_state)
{
    return 0;
}

int OlabNNSnoreGetNnState(short *nn_state)
{
    return 0;
}

unsigned int OlabNNSnoreGetModelFeatsDim(void)
{
    return 7 * 40;
}

unsigned int OlabNNSnoreGetModelStateDim(void)
{
    return 64;
}

unsigned int OlabNNSnoreGetModelOutDim(void)
{
    return (64 + 1 + 7) / 8 * 8;
}

unsigned int OlabNNSnoreGetFeatsQValue(void)
{
    return 10;
}

unsigned int OlabNNSnoreGetRnnOutQValue(void)
{
    return 15;
}

