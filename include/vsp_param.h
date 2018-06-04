/* Voice Signal Preprocess
 * Copyright (C) 1991-2017 Nationalchip Co., Ltd
 *
 * vsp_param.h: Parameter definition template
 *
 */

#ifndef __VSP_PARAM_H__
#define __VSP_PARAM_H__

#define VSP_PARAM_VERSION 0x20180428

typedef enum {
    // TODO: Put your param type here
    VSP_PARAM_TYPE_KWS,
    VSP_PARAM_TYPE_MIC_ARRAY,
    VSP_PARAM_TYPE_AEC,
} VSP_PARAM_TYPE;

typedef struct {
    // TODO: Put your KWS parameters here
    // ...
} VSP_PARAM_KWS;

typedef struct {
    // TODO: Put your MIC ARRAY parameters here
    // ...
} VSP_PARAM_MIC_ARRAY;

typedef struct {
    // TODO: Put your AEC parameters here
    // ...
} VSP_PARAM_AEC;

typedef struct {
    unsigned int    version;
    VSP_PARAM_TYPE  type;
    union {
        VSP_PARAM_KWS       kws;
        VSP_PARAM_MIC_ARRAY mic_array;
        VSP_PARAM_AEC       aec;
    } param;
} VSP_PARAM;

typedef struct {
    unsigned short label_index;
    unsigned short label_len;
    float          score_threshold;
    unsigned char *labels;
} VSP_KWS_LABEL;

typedef struct {
    unsigned int   count;
    VSP_KWS_LABEL *kws_label;
} VSP_KWS_LIST;

#endif /* __VSP_PARAM_H__ */
