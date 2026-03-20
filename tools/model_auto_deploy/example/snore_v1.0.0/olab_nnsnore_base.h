#ifndef __OLAB_NN_BASE_H__
#define __OLAB_NN_BASE_H__

#include "xa_type_def.h"
#include "xa_nnlib_standards.h"
#include "xa_nnlib_kernels_api.h"
#include "xa_nnlib_gru_api.h"

#define BATCH (1)

#define XA_PAD_BYTES    8
#define VALIDATE_PTR(ptr) if(NULL == ptr) { printf("%s: allocation failed\n", #ptr); return -1;}
#define CHECK_PTR_RETURN_NULL(ptr, context) \
  if(NULL == ptr) {printf("%s: Failed\n", context); return NULL;}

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
    int input_precision;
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
    int input_precision;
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
    int weight_depth;
    int out_depth;
    int matmul_lsh;
    int bias_shift;
    int in_shift;
} MatmulActConfig;

typedef struct {
    int height;
    int in_width;
    int channel;
    int state_width;
    coeff_t *cnn_state[BATCH];
} ConcatStateConfig;

typedef struct {
    xa_nnlib_handle_t handle;
    coeff_t **in_state;
    coeff_t **out_state;
    Int32 state_offset;
    Int32 in_feats;
    Int32 out_feats;
    Int32 in_batch;
    Int32 in_shift;
    Int32 pad;
    Int32 mat_prec;
    Int32 vec_prec;
    xa_nnlib_gru_precision_t precision;
    Int16 coeff_Qformat;
    Int16 io_Qformat;
    Int16 bias_Qformat;
} GruConfig;

typedef struct {
    int batch;
    int in_channels;
    int out_channels;
    int bias_shift;
    int acc_shift;
    int act_in_shift;
    int act_out_shift;
} FcConfig;

int olab_nnsnore_transpose_16x16(TransposeConfig *cfg, coeff_t **p_in, coeff_t **p_out);
int olab_nnsnore_conv2d_std_selu_16x16(Conv2dConfig *cfg, coeff_t **p_in, const coeff_t *kernel, const coeff_t *bias, coeff_t **p_out, void *p_scratch);
int olab_nnsnore_conv2d_depthwise_16x16(DWConv2dConfig *cfg, coeff_t **p_inp, const coeff_t *kernel, const coeff_t *bias, coeff_t **p_out, void *p_scratch);
int olab_nnsnore_conv2d_pointwise_selu_16x16(PWConv2dConfig *cfg, coeff_t **p_inp, const coeff_t *kernel, const coeff_t *bias, coeff_t **p_out);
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
		               void *p_scratch);
int olab_nnsnore_fully_connected_16x16x16(FcConfig *cfg, coeff_t **p_in, const coeff_t *kernel, const coeff_t *bias, coeff_t **p_out);
int olab_nnsnore_sigmoid_32_16(coeff_t **p_out, coeff_t **p_in, int len, int shift);
#endif
