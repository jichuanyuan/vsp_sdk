#ifndef __OLAB_NN_BASE_H__
#define __OLAB_NN_BASE_H__

#include "xa_type_def.h"
#include "xa_nnlib_standards.h"
#include "xa_nnlib_kernels_api.h"
#include "xa_nnlib_gru_api.h"
#include <olab_op_config.h>

#ifdef VPA_KWS_BATCH_NUMBER
#define BATCH (VPA_KWS_BATCH_NUMBER)
#else
#define BATCH (1)
#endif

#define XA_PAD_BYTES    8
//#define VALIDATE_PTR(ptr) if(NULL == ptr) { printf("%s: allocation failed\n", #ptr); return -1;}
#define CHECK_PTR_RETURN_NULL(ptr, context) \
  if(NULL == ptr) {printf("%s: Failed\n", context); return NULL;}

#define VALIDATE_PTR(ptr) if(NULL == ptr) { printf("%s: allocation failed\n", #ptr); return -1;}

#define FILL_SHAPE_MATRIX(shape, rows_shape, cols_shape)  \
{                                                         \
  shape.shape_type = SHAPE_MATRIX_T;                      \
  shape.dim.matrix.rows = rows_shape;                     \
  shape.dim.matrix.cols = cols_shape;                     \
  shape.dim.matrix.row_offset = cols_shape;               \
  shape.n_shapes = 1;                                     \
  shape.shape_offset = -1;                                \
}

#define FILL_SHAPE_VECTOR(shape, length_shape)  \
{                                               \
  shape.shape_type = SHAPE_VECTOR_T;            \
  shape.dim.vector.length = length_shape;       \
  shape.n_shapes = 1;                           \
  shape.shape_offset = -1;                      \
}

typedef struct {
    int width;
    int channel;
} TransposeConfig;

typedef struct {
    int in_height;
    int in_width;
    int in_channels;
    int kernel_height;
    int kernel_width;
    int out_channels;
    int x_stride;
    int y_stride;
    int x_padding;
    int y_padding;
    int out_height;
    int out_width;
    int bias_shift;
    int acc_shift;
    int out_data_format;
    int inp_precision;
    int act_in_shift;
    int act_out_shift;
} Conv2dConfig;

typedef struct {
    int in_height;
    int in_width;
    int in_channels;
    int channels_multiplier;
    int kernel_height;
    int kernel_width;
    int out_channels;
    int x_stride;
    int y_stride;
    int x_padding;
    int y_padding;
    int out_height;
    int out_width;
    int bias_shift;
    int acc_shift;
    int out_data_format;
    int inp_precision;
    int act_in_shift;
    int act_out_shift;
    int circ_buf_bytewidth;
} DWConv2dConfig;

typedef struct {
    int in_height;
    int in_width;
    int in_channels;
    int out_channels;
    int bias_shift;
    int acc_shift;
    int out_data_format;
    int act_in_shift;
    int act_out_shift;
} PWConv2dConfig;

typedef struct {
    xa_nnlib_handle_t handle;
    void *scratch;
    coeff_t **in_state;
    coeff_t **out_state;
    coeff_t *pp[BATCH];
    int state_offset;
    int in_channels; // 第1个fc的in_channels
    int mid_channels; // 第1个fc的out_channels，即第2个fc的in_channels
    int out_channels; // 第2个fc的out_channels
    int memory_weights_width;
    int with_add; // strided_slice是否需要和前一层的add相加
    int add_next; // add是否需要和下一层的strided_slice相加
    int act_in_shift;
    int act_out_shift;
} CfsmnConfig;

typedef struct {
    int batch;
    int in_channels;
    int out_channels;
    int bias_shift;
    int acc_shift;
    int act_in_shift;
    int act_out_shift;
} FcConfig;

int olab_nn_transpose_16x16(TransposeConfig *cfg, coeff_t **p_in, coeff_t **p_out);
int olab_nn_conv2d_std_selu_16x16(Conv2dConfig *cfg, coeff_t **p_in, const coeff_t *kernel, const coeff_t *bias, coeff_t **p_out, void *p_scratch);
int olab_nn_conv2d_depthwise_selu_16x16(DWConv2dConfig *cfg, coeff_t **p_inp, const coeff_t *kernel, const coeff_t *bias, coeff_t **p_out, void *p_scratch);
int olab_nn_conv2d_pointwise_selu_16x16(PWConv2dConfig *cfg, coeff_t **p_inp, const coeff_t *kernel, const coeff_t *bias, coeff_t **p_out);
int olab_nn_cfsmn_selu_16x16x16(CfsmnConfig *cfg, coeff_t **p_in, const coeff_t *kernel0, const coeff_t *bias0, const coeff_t *kernel1,
               const coeff_t *bias1, const coeff_t *memory_weights, coeff_t **p_out, void *p_scratch);
int olab_nn_fully_connected_16x16x16(FcConfig *cfg, coeff_t **p_in, const coeff_t *kernel, const coeff_t *bias, coeff_t **p_out);
int olab_nn_fully_connected_sigmoid_16x16x16(FcConfig *cfg, coeff_t **p_in, const coeff_t *kernel, const coeff_t *bias, coeff_t **p_out);
#endif
