//#include <basie/base_printf.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "xa_nnlib_cfsmn_api.h"
#include "olab_nn_base.h"
#include "weights.h"

static unsigned int max_scratch_size = 0;
static void *p_scratch;
static xa_nnlib_handle_t cfsmn_handle8;
static xa_nnlib_handle_t cfsmn_handle9;
static xa_nnlib_handle_t cfsmn_handle10;
static xa_nnlib_handle_t cfsmn_handle12;
static xa_nnlib_handle_t cfsmn_handle13;
static coeff_t pp8[BATCH][64];
static coeff_t pp10[BATCH][64];
static coeff_t pp12[BATCH][64];

int OlabNNInit(void)
{
    xa_nnlib_cfsmn_init_config_t init_config;
	unsigned int scratch_size;
	 unsigned int persistent_size;
	Conv2dConfig cfg1;
    cfg1.in_height = 13;
    cfg1.in_channels = 1;
    cfg1.kernel_height = 5;
    cfg1.kernel_width = 5;
    cfg1.y_stride = 2;
    cfg1.y_padding = 0;
    cfg1.out_height = 5;
    cfg1.inp_precision = 16;
	scratch_size = xa_nn_conv2d_std_getsize(cfg1.in_height, cfg1.in_channels, cfg1.kernel_height, cfg1.kernel_width, cfg1.y_stride, cfg1.y_padding, cfg1.out_height, cfg1.inp_precision);
    if (scratch_size > max_scratch_size) {
    	max_scratch_size = scratch_size;
    }

    init_config.in_feats = 192;
    init_config.input_size = 64;
    init_config.out_feats = 128;
    init_config.mem_size[0] = 7;
    init_config.mem_size[1] = 0;
    init_config.acc_shift1 = -17;
    init_config.acc_shift2 = -15;
    init_config.bias_shift1 = 15;
    init_config.bias_shift2 = 13;
    init_config.matmul_lsh = -15;
    init_config.pad = 0;
    init_config.precision = XA_NNLIB_CFSMN_16bx16b;
    strcpy(init_config.name, "cFSMN");
    persistent_size = xa_nnlib_cfsmn_get_persistent_fast(&init_config);
    cfsmn_handle8 = (xa_nnlib_handle_t)malloc(persistent_size);
    VALIDATE_PTR(cfsmn_handle8);
    xa_nnlib_cfsmn_init(cfsmn_handle8, &init_config);
    scratch_size = xa_nnlib_cfsmn_get_scratch_fast(&init_config);
    if (scratch_size > max_scratch_size);
        max_scratch_size = scratch_size;

    init_config.in_feats = 128;
    init_config.input_size = 64;
    init_config.out_feats = 128;
    init_config.mem_size[0] = 8;
    init_config.mem_size[1] = 0;
    init_config.acc_shift1 = -17;
    init_config.acc_shift2 = -16;
    init_config.bias_shift1 = 16;
    init_config.bias_shift2 = 14;
    init_config.matmul_lsh = -14;
    init_config.pad = 0;
    init_config.precision = XA_NNLIB_CFSMN_16bx16b;
    strcpy(init_config.name, "DFSMN");
    persistent_size = xa_nnlib_cfsmn_get_persistent_fast(&init_config);
    cfsmn_handle9 = (xa_nnlib_handle_t)malloc(persistent_size);
    VALIDATE_PTR(cfsmn_handle9);
    xa_nnlib_cfsmn_init(cfsmn_handle9, &init_config);
    scratch_size = xa_nnlib_cfsmn_get_scratch_fast(&init_config);
    if (scratch_size > max_scratch_size)
        max_scratch_size = scratch_size;

    init_config.in_feats = 128;
    init_config.input_size = 64;
    init_config.out_feats = 128;
    init_config.mem_size[0] = 9;
    init_config.mem_size[1] = 0;
    init_config.acc_shift1 = -17;
    init_config.acc_shift2 = -15;
    init_config.bias_shift1 = 16;
    init_config.bias_shift2 = 15;
    init_config.matmul_lsh = -16;
    init_config.pad = 0;
    init_config.precision = XA_NNLIB_CFSMN_16bx16b;
    strcpy(init_config.name, "cFSMN");
    persistent_size = xa_nnlib_cfsmn_get_persistent_fast(&init_config);
    cfsmn_handle10 = (xa_nnlib_handle_t)malloc(persistent_size);
    VALIDATE_PTR(cfsmn_handle10);
    xa_nnlib_cfsmn_init(cfsmn_handle10, &init_config);
    scratch_size = xa_nnlib_cfsmn_get_scratch_fast(&init_config);
    if (scratch_size > max_scratch_size)
        max_scratch_size = scratch_size;

    init_config.in_feats = 68;
    init_config.input_size = 64;
    init_config.out_feats = 256;
    init_config.mem_size[0] = 5;
    init_config.mem_size[1] = 0;
    init_config.acc_shift1 = -17;
    init_config.acc_shift2 = -16;
    init_config.bias_shift1 = 11;
    init_config.bias_shift2 = 14;
    init_config.matmul_lsh = -17;
    init_config.pad = 0;
    init_config.precision = XA_NNLIB_CFSMN_16bx16b;
    strcpy(init_config.name, "cFSMN");
    persistent_size = xa_nnlib_cfsmn_get_persistent_fast(&init_config);
    cfsmn_handle12 = (xa_nnlib_handle_t)malloc(persistent_size);
    VALIDATE_PTR(cfsmn_handle12);
    xa_nnlib_cfsmn_init(cfsmn_handle12, &init_config);
    scratch_size = xa_nnlib_cfsmn_get_scratch_fast(&init_config);
    if (scratch_size > max_scratch_size)
        max_scratch_size = scratch_size;

    init_config.in_feats = 256;
    init_config.input_size = 64;
    init_config.out_feats = 256;
    init_config.mem_size[0] = 5;
    init_config.mem_size[1] = 0;
    init_config.acc_shift1 = -23;
    init_config.acc_shift2 = -17;
    init_config.bias_shift1 = 18;
    init_config.bias_shift2 = 13;
    init_config.matmul_lsh = -17;
    init_config.pad = 0;
    init_config.precision = XA_NNLIB_CFSMN_16bx16b;
    strcpy(init_config.name, "DFSMN");
    persistent_size = xa_nnlib_cfsmn_get_persistent_fast(&init_config);
    cfsmn_handle13 = (xa_nnlib_handle_t)malloc(persistent_size);
    VALIDATE_PTR(cfsmn_handle13);
    xa_nnlib_cfsmn_init(cfsmn_handle13, &init_config);
    scratch_size = xa_nnlib_cfsmn_get_scratch_fast(&init_config);
    if (scratch_size > max_scratch_size)
        max_scratch_size = scratch_size;

    p_scratch = malloc(max_scratch_size);
    VALIDATE_PTR(p_scratch);
	return 0;
}
int OlabNNRun16Bit(coeff_t **feats, coeff_t **in_state, coeff_t **out_state, coeff_t **rnn_out, int batch_num)
{

	int len;
	//preprocessing
	//Conv2d
	coeff_t **p_in0 = feats;
	coeff_t *p_out0[BATCH];
	len = 2880;
	for (int i = 0; i < BATCH; i++) {
		p_out0[i] = malloc(len * sizeof(coeff_t));        VALIDATE_PTR(p_out0[i]);
	}
	Conv2dConfig cfg0;
    cfg0.in_height = 13;
    cfg0.in_width = 40;
    cfg0.in_channels = 1;
    cfg0.kernel_height = 5;
    cfg0.kernel_width = 5;
    cfg0.out_channels = 32;
    cfg0.x_stride = 2;
    cfg0.y_stride = 2;
    cfg0.x_padding = 0;
    cfg0.y_padding = 0;
    cfg0.out_height = 5;
    cfg0.out_width = 18;
    cfg0.out_data_format = 1;
    cfg0.bias_shift = 12;
    cfg0.acc_shift = -15;
    cfg0.act_in_shift = 8;
    cfg0.act_out_shift = 9;
    olab_nn_conv2d_std_selu_16x16(&cfg0, p_in0, preprocessing_network_0_cnn_0_weight, preprocessing_network_0_cnn_0_bias, p_out0, p_scratch);

	// DWConv2d
    coeff_t **p_in1 = p_out0;
    coeff_t *p_out1[BATCH];
    for (int i = 0; i < BATCH; i++) {
        p_out1[i] = malloc(224 * sizeof(coeff_t));
        VALIDATE_PTR(p_out1[i]);
    }
    DWConv2dConfig cfg1;
    cfg1.in_height = 5;
    cfg1.in_width = 18;
    cfg1.in_channels = 32;
    cfg1.kernel_height = 5;
    cfg1.kernel_width = 5;
    cfg1.channels_multiplier = 1;
    cfg1.x_stride = 2;
    cfg1.y_stride = 2;
    cfg1.x_padding = 0;
    cfg1.y_padding = 0;
    cfg1.out_height = 1;
    cfg1.out_width = 7;
    cfg1.bias_shift = 12;
    cfg1.acc_shift = -9;
    cfg1.out_data_format = 0;
    cfg1.act_in_shift = 11;
    cfg1.act_out_shift = 10;
    olab_nn_conv2d_depthwise_selu_16x16(&cfg1, p_in1, preprocessing_network_1_cnn_0_weight, preprocessing_network_1_cnn_0_bias, p_out1, p_scratch);
    for (int i = 0; i < BATCH; i++) {
        free(p_out0[i]);
    }

    // PWConv2d
    coeff_t **p_in2 = p_out1;
    coeff_t *p_out2[BATCH];
    for (int i = 0; i < BATCH; i++) {
        p_out2[i] = malloc(224 * sizeof(coeff_t));
        VALIDATE_PTR(p_out2[i]);
    }
    PWConv2dConfig cfg2;
    cfg2.in_height = 1;
    cfg2.in_width = 7;
    cfg2.in_channels = 32;
    cfg2.out_channels = 32;
    cfg2.bias_shift = 14;
    cfg2.acc_shift = -12;
    cfg2.out_data_format = 1;
    cfg2.act_in_shift = 9;
    cfg2.act_out_shift = 9;
    olab_nn_conv2d_pointwise_selu_16x16(&cfg2, p_in2, preprocessing_network_1_cnn_2_weight, preprocessing_network_1_cnn_2_bias, p_out2);
    for (int i = 0; i < BATCH; i++) {
        free(p_out1[i]);
    }

	// DWConv2d
    coeff_t **p_in3 = p_out2;
    coeff_t *p_out3[BATCH];
    for (int i = 0; i < BATCH; i++) {
        p_out3[i] = malloc(160 * sizeof(coeff_t));
        VALIDATE_PTR(p_out3[i]);
    }
    DWConv2dConfig cfg3;
    cfg3.in_height = 1;
    cfg3.in_width = 7;
    cfg3.in_channels = 32;
    cfg3.kernel_height = 1;
    cfg3.kernel_width = 3;
    cfg3.channels_multiplier = 1;
    cfg3.x_stride = 1;
    cfg3.y_stride = 1;
    cfg3.x_padding = 0;
    cfg3.y_padding = 0;
    cfg3.out_height = 1;
    cfg3.out_width = 5;
    cfg3.bias_shift = 15;
    cfg3.acc_shift = -11;
    cfg3.out_data_format = 0;
    cfg3.act_in_shift = 9;
    cfg3.act_out_shift = 9;
    olab_nn_conv2d_depthwise_selu_16x16(&cfg3, p_in3, preprocessing_network_2_cnn_0_weight, preprocessing_network_2_cnn_0_bias, p_out3, p_scratch);
    for (int i = 0; i < BATCH; i++) {
        free(p_out2[i]);
    }

    // PWConv2d
    coeff_t **p_in4 = p_out3;
    coeff_t *p_out4[BATCH];
    for (int i = 0; i < BATCH; i++) {
        p_out4[i] = malloc(320 * sizeof(coeff_t));
        VALIDATE_PTR(p_out4[i]);
    }
    PWConv2dConfig cfg4;
    cfg4.in_height = 1;
    cfg4.in_width = 5;
    cfg4.in_channels = 32;
    cfg4.out_channels = 64;
    cfg4.bias_shift = 14;
    cfg4.acc_shift = -12;
    cfg4.out_data_format = 1;
    cfg4.act_in_shift = 8;
    cfg4.act_out_shift = 9;
    olab_nn_conv2d_pointwise_selu_16x16(&cfg4, p_in4, preprocessing_network_2_cnn_2_weight, preprocessing_network_2_cnn_2_bias, p_out4);
    for (int i = 0; i < BATCH; i++) {
        free(p_out3[i]);
    }

	// DWConv2d
    coeff_t **p_in5 = p_out4;
    coeff_t *p_out5[BATCH];
    for (int i = 0; i < BATCH; i++) {
        p_out5[i] = malloc(192 * sizeof(coeff_t));
        VALIDATE_PTR(p_out5[i]);
    }
    DWConv2dConfig cfg5;
    cfg5.in_height = 1;
    cfg5.in_width = 5;
    cfg5.in_channels = 64;
    cfg5.kernel_height = 1;
    cfg5.kernel_width = 3;
    cfg5.channels_multiplier = 1;
    cfg5.x_stride = 1;
    cfg5.y_stride = 1;
    cfg5.x_padding = 0;
    cfg5.y_padding = 0;
    cfg5.out_height = 1;
    cfg5.out_width = 3;
    cfg5.bias_shift = 12;
    cfg5.acc_shift = -8;
    cfg5.out_data_format = 0;
    cfg5.act_in_shift = 9;
    cfg5.act_out_shift = 9;
    olab_nn_conv2d_depthwise_selu_16x16(&cfg5, p_in5, preprocessing_network_3_cnn_0_weight, preprocessing_network_3_cnn_0_bias, p_out5, p_scratch);
    for (int i = 0; i < BATCH; i++) {
        free(p_out4[i]);
    }

    // PWConv2d
    coeff_t **p_in6 = p_out5;
    coeff_t *p_out6[BATCH];
    for (int i = 0; i < BATCH; i++) {
        p_out6[i] = malloc(192 * sizeof(coeff_t));
        VALIDATE_PTR(p_out6[i]);
    }
    PWConv2dConfig cfg6;
    cfg6.in_height = 1;
    cfg6.in_width = 3;
    cfg6.in_channels = 64;
    cfg6.out_channels = 64;
    cfg6.bias_shift = 13;
    cfg6.acc_shift = -12;
    cfg6.out_data_format = 1;
    cfg6.act_in_shift = 7;
    cfg6.act_out_shift = 7;
    olab_nn_conv2d_pointwise_selu_16x16(&cfg6, p_in6, preprocessing_network_3_cnn_2_weight, preprocessing_network_3_cnn_2_bias, p_out6);
    for (int i = 0; i < BATCH; i++) {
        free(p_out5[i]);
    }

    // transpose
    coeff_t **p_in7 = p_out6;
    coeff_t *p_out7[BATCH];
    for (int i = 0; i < BATCH; i++) {
        p_out7[i] = malloc(192 * sizeof(coeff_t));
        VALIDATE_PTR(p_out7[i]);
    }
    TransposeConfig cfg7;
    cfg7.width = 64;
    cfg7.channel = 3;
    olab_nn_transpose_16x16(&cfg7, p_in7, p_out7);
    for (int i = 0; i < BATCH; i++) {
        free(p_out6[i]);
    }

    // cfsmn_0
    coeff_t **p_in8 = p_out7;
    coeff_t *p_out8[BATCH];
    for (int i = 0; i < BATCH; i++) {
        p_out8[i] = malloc(128 * sizeof(coeff_t));
        VALIDATE_PTR(p_out8[i]);
    }
    CfsmnConfig cfg8;
    cfg8.handle = cfsmn_handle8;
    cfg8.scratch = p_scratch;
    for (int i = 0; i < BATCH; i++) {
        cfg8.pp[i] = pp8[i];
    }
    cfg8.in_state = in_state;
    cfg8.out_state = out_state;
    cfg8.state_offset = 0;
    cfg8.in_channels = 192;
    cfg8.mid_channels = 64;
    cfg8.out_channels = 128;
    cfg8.memory_weights_width = 8;
    cfg8.with_add = 0;
    cfg8.add_next = 1;
    cfg8.act_in_shift = 8;
    cfg8.act_out_shift = 9;
    olab_nn_cfsmn_selu_16x16x16(&cfg8, p_in8, backbone_dfsmn_0_project_layer_weight, backbone_dfsmn_0_project_layer_bias, backbone_dfsmn_0_output_layer_weight, backbone_dfsmn_0_output_layer_bias, backbone_dfsmn_0_memory_block_memory_weights, p_out8, p_scratch);
    for (int i = 0; i < BATCH; i++) {
        free(p_out7[i]);
    }

    // cfsmn_1
    coeff_t **p_in9 = p_out8;
    coeff_t *p_out9[BATCH];
    for (int i = 0; i < BATCH; i++) {
        p_out9[i] = malloc(128 * sizeof(coeff_t));
        VALIDATE_PTR(p_out9[i]);
    }
    CfsmnConfig cfg9;
    cfg9.handle = cfsmn_handle9;
    cfg9.scratch = p_scratch;
    for (int i = 0; i < BATCH; i++) {
        cfg9.pp[i] = pp8[i];
    }
    cfg9.in_state = in_state;
    cfg9.out_state = out_state;
    cfg9.state_offset = 448;
    cfg9.in_channels = 128;
    cfg9.mid_channels = 64;
    cfg9.out_channels = 128;
    cfg9.memory_weights_width = 9;
    cfg9.with_add = 1;
    cfg9.add_next = 0;
    cfg9.act_in_shift = 7;
    cfg9.act_out_shift = 9;
    olab_nn_cfsmn_selu_16x16x16(&cfg9, p_in9, backbone_dfsmn_1_project_layer_weight, backbone_dfsmn_1_project_layer_bias, backbone_dfsmn_1_output_layer_weight, backbone_dfsmn_1_output_layer_bias, backbone_dfsmn_1_memory_block_memory_weights, p_out9, p_scratch);
    for (int i = 0; i < BATCH; i++) {
        free(p_out8[i]);
    }

    // cfsmn_2
    coeff_t **p_in10 = p_out9;
    coeff_t *p_out10[BATCH];
    for (int i = 0; i < BATCH; i++) {
        p_out10[i] = malloc(128 * sizeof(coeff_t));
        VALIDATE_PTR(p_out10[i]);
    }
    CfsmnConfig cfg10;
    cfg10.handle = cfsmn_handle10;
    cfg10.scratch = p_scratch;
    for (int i = 0; i < BATCH; i++) {
        cfg10.pp[i] = pp10[i];
    }
    cfg10.in_state = in_state;
    cfg10.out_state = out_state;
    cfg10.state_offset = 960;
    cfg10.in_channels = 128;
    cfg10.mid_channels = 64;
    cfg10.out_channels = 128;
    cfg10.memory_weights_width = 10;
    cfg10.with_add = 0;
    cfg10.add_next = 1;
    cfg10.act_in_shift = 11;
    cfg10.act_out_shift = 11;
    olab_nn_cfsmn_selu_16x16x16(&cfg10, p_in10, backbone_dfsmn_2_project_layer_weight, backbone_dfsmn_2_project_layer_bias, backbone_dfsmn_2_output_layer_weight, backbone_dfsmn_2_output_layer_bias, backbone_dfsmn_2_memory_block_memory_weights, p_out10, p_scratch);
    for (int i = 0; i < BATCH; i++) {
        free(p_out9[i]);
    }

    // fc
    coeff_t **p_in11 = p_out10;
    coeff_t *p_out11[BATCH];
    for (int i = 0; i < BATCH; i++) {
        p_out11[i] = malloc(65 * sizeof(coeff_t));
        VALIDATE_PTR(p_out11[i]);
    }

    FcConfig cfg11;
    cfg11.in_channels = 128;
    cfg11.out_channels = 65;
    cfg11.bias_shift = 19;
    cfg11.acc_shift = -19;
    olab_nn_fully_connected_16x16x16(&cfg11, p_in11, classifier_linear_weight, classifier_linear_bias, p_out11);
    for (int i = 0; i < BATCH; i++) {
        free(p_out10[i]);
    }

    // cfsmn_3
    coeff_t **p_in12 = p_out11;
    coeff_t *p_out12[BATCH];
    for (int i = 0; i < BATCH; i++) {
        p_out12[i] = malloc(256 * sizeof(coeff_t));
        VALIDATE_PTR(p_out12[i]);
    }
    CfsmnConfig cfg12;
    cfg12.handle = cfsmn_handle12;
    cfg12.scratch = p_scratch;
    for (int i = 0; i < BATCH; i++) {
        cfg12.pp[i] = pp12[i];
    }
    cfg12.in_state = in_state;
    cfg12.out_state = out_state;
    cfg12.state_offset = 1536;
    cfg12.in_channels = 65;
    cfg12.mid_channels = 64;
    cfg12.out_channels = 256;
    cfg12.memory_weights_width = 6;
    cfg12.with_add = 0;
    cfg12.add_next = 1;
    cfg12.act_in_shift = 15;
    cfg12.act_out_shift = 15;
    olab_nn_cfsmn_selu_16x16x16(&cfg12, p_in12, classifier_dfsmn_dfsmn_0_project_layer_weight, classifier_dfsmn_dfsmn_0_project_layer_bias, classifier_dfsmn_dfsmn_0_output_layer_weight, classifier_dfsmn_dfsmn_0_output_layer_bias, classifier_dfsmn_dfsmn_0_memory_block_memory_weights, p_out12, p_scratch);
    for (int i = 0; i < BATCH; i++) {
        free(p_out11[i]);
    }

    // cfsmn_4
    coeff_t **p_in13 = p_out12;
    coeff_t *p_out13[BATCH];
    for (int i = 0; i < BATCH; i++) {
        p_out13[i] = malloc(256 * sizeof(coeff_t));
        VALIDATE_PTR(p_out13[i]);
    }
    CfsmnConfig cfg13;
    cfg13.handle = cfsmn_handle13;
    cfg13.scratch = p_scratch;
    for (int i = 0; i < BATCH; i++) {
        cfg13.pp[i] = pp12[i];
    }
    cfg13.in_state = in_state;
    cfg13.out_state = out_state;
    cfg13.state_offset = 1856;
    cfg13.in_channels = 256;
    cfg13.mid_channels = 64;
    cfg13.out_channels = 256;
    cfg13.memory_weights_width = 6;
    cfg13.with_add = 1;
    cfg13.add_next = 0;
    cfg13.act_in_shift = 13;
    cfg13.act_out_shift = 13;
    olab_nn_cfsmn_selu_16x16x16(&cfg13, p_in13, classifier_dfsmn_dfsmn_1_project_layer_weight, classifier_dfsmn_dfsmn_1_project_layer_bias, classifier_dfsmn_dfsmn_1_output_layer_weight, classifier_dfsmn_dfsmn_1_output_layer_bias, classifier_dfsmn_dfsmn_1_memory_block_memory_weights, p_out13, p_scratch);
    for (int i = 0; i < BATCH; i++) {
        free(p_out12[i]);
    }

    // fc
    coeff_t **p_in14 = p_out13;
    coeff_t **p_out14 = rnn_out;

    FcConfig cfg14;
    cfg14.in_channels = 256;
    cfg14.out_channels = 2;
    cfg14.bias_shift = 12;
    cfg14.acc_shift = -20;
    cfg14.act_in_shift = 10;
    olab_nn_fully_connected_sigmoid_16x16x16(&cfg14, p_in14, classifier_mp_linear_weight, classifier_mp_linear_bias, p_out14);
    for (int i = 0; i < BATCH; i++) {
        free(p_out13[i]);
    }

    return 0;
}

int OlabNNDone(void)
{
	free(p_scratch);
	free(cfsmn_handle8);
	free(cfsmn_handle9);
	free(cfsmn_handle10);
	free(cfsmn_handle12);
	free(cfsmn_handle13);
    return 0;
}

const char *OlabNNGetKwsVersion(void)
{
    return "[16bit]xiaobao_v012";
}

int OlabNNSetNnState(float *nn_state)
{
    int err = 0;

    return err;
}

int OlabNNGetNnState(float *nn_state)
{
    int err = 0;

    return err;
}

unsigned int OlabNNGetModelFeatsDim(void)
{
    return 13 * 40;
}

unsigned int OlabNNGetModelStateDim(void)
{
    return (7 + 8 + 9 + 5 + 5) * 64;
}

unsigned int OlabNNGetModelOutDim(void)
{
    return ((7 + 8 + 9 + 5 + 5) * 64 + 2+7) / 8 * 8;
}

unsigned int OlabNNGetFeatsQValue(void)
{
    return 12;
}

unsigned int OlabNNGetRnnOutQValue(void)
{
    return 15;
}

