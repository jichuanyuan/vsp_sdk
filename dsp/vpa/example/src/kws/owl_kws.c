/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_kws.c: KWS related process
 *
 */

#include <autoconf.h>

#include <stdlib.h>
#include <string.h>

#include <vsp_context.h>
#include <vsp_param.h>

#include <base/base_printf.h>

#include <vsp/vsp_process.h>
#include <vsp/vsp_helper.h>

#include "owl_kws_score.h"
#include "owl_kws_model.h"
#include <math.h>

#ifndef CONFIG_VSP_KWS_MODEL_OUTPUT_DIM
#define CONFIG_VSP_KWS_MODEL_OUTPUT_DIM 56
#endif

#ifndef CONFIG_VSP_KWS_MODEL_INPUT_DIM
#define CONFIG_VSP_KWS_MODEL_INPUT_DIM 984
#endif

#define ATTRIBUTE_ALIGNED       __attribute__((aligned(4)))
#define ATTRIBUTE_IRAM0_TEXT    __attribute__((section(".iram0.text")))
#define ATTRIBUTE_DRAM0_BSS     __attribute__((section(".dram0.bss")))
#define ATTRIBUTE_DRAM0_DATA    __attribute__((section(".dram0.data")))

#define WIN_LENGTH       40
#define WIN_SHIFT        1
#define SMOOTH_NUMBER    1

static float s_probability[CONFIG_VSP_KWS_MODEL_OUTPUT_DIM] ATTRIBUTE_DRAM0_BSS ATTRIBUTE_ALIGNED;
static float s_probabilities[WIN_LENGTH * CONFIG_VSP_KWS_MODEL_OUTPUT_DIM] ATTRIBUTE_ALIGNED;
VSP_KWS_LIST s_keyword_list_demo;
VSP_KWS_LIST s_keyword_list_user;

unsigned char luo_bo_tou[6]       = {8, 28, 1, 27, 6, 39};
unsigned char ou_yang_feng[6]     = {27, 39, 20, 44, 4, 45};

ATTRIBUTE_IRAM0_TEXT void VspInitCtcDemoKwsLabel()
{
    s_keyword_list_demo.count     = 2;
    s_keyword_list_demo.kws_label = (VSP_KWS_LABEL *) malloc (sizeof (VSP_KWS_LABEL) * s_keyword_list_demo.count);

    s_keyword_list_demo.kws_label[0].label_index = 1;
    s_keyword_list_demo.kws_label[0].label_len   = sizeof(luo_bo_tou);
    s_keyword_list_demo.kws_label[0].score_threshold = 94.5;
    s_keyword_list_demo.kws_label[0].labels      = luo_bo_tou;

    s_keyword_list_demo.kws_label[1].label_index = 2;
    s_keyword_list_demo.kws_label[1].label_len   = sizeof(ou_yang_feng);
    s_keyword_list_demo.kws_label[1].score_threshold = 90.5;
    s_keyword_list_demo.kws_label[1].labels      = ou_yang_feng;
}

ATTRIBUTE_IRAM0_TEXT int VspInitCtcUserKwsLabel(void *param_addr, unsigned int param_size)
{
    char *param = (char *)param_addr;

    // count
    int count = ((int)param[0] << 24) + ((int)param[1] << 16) + ((int)param[2] << 8) + (int)param[3];
    s_keyword_list_user.count = count;
    s_keyword_list_user.kws_label = (VSP_KWS_LABEL *) malloc (count * sizeof(VSP_KWS_LABEL));
    VSP_KWS_LABEL *kws_label = s_keyword_list_user.kws_label;
   
    param += 4;
    for (int i = 0; i < count; i++) {
        // header: label_index | label_len
        unsigned short label_index = ((unsigned short)param[0] << 8) + param[1];
        unsigned short label_len   = ((unsigned short)param[2] << 8) + param[3];
        param += 4;
        // score_threshold
        unsigned int score_i = ((int)param[0] << 24) + ((int)param[1] << 16) + ((int)param[2] << 8) + (int)param[3];
        float score_threshold = *(float *)&score_i;
        param += 4;
        // labels
        unsigned char *labels = (unsigned char *)malloc(label_len);
        for (int j = 0; j < label_len; j++) {
            labels[j] = param[j];
        }
        param += label_len;
        // padding
        unsigned int padding_num = 4 - label_len%4;
        param += padding_num;
        kws_label[i].label_index     = label_index;
        kws_label[i].label_len       = label_len;
        kws_label[i].score_threshold = score_threshold;
        kws_label[i].labels          = labels;
    }

    printf ("User Kws List [Total:%d]:\n", s_keyword_list_user.count);
    for (int i = 0; i < s_keyword_list_user.count; i++) {
        VSP_KWS_LABEL *kws_label = s_keyword_list_user.kws_label;
        printf("Label_index: %d | ", kws_label[i].label_index);
        printf("Label_len: %d | ", kws_label[i].label_len);
        printf("Score_threshold: %f | ", kws_label[i].score_threshold);
        printf("Labels: [");
        for (int j = 0; j < kws_label[i].label_len; j++) {
            printf("%d ", kws_label[i].labels[j]);
        }
        printf("]\n");
    }
    return 0;
}

ATTRIBUTE_IRAM0_TEXT int VspFreeCtcUserKwsLabel()
{
    int count = s_keyword_list_user.count;
   
    VSP_KWS_LABEL *kws_label = s_keyword_list_user.kws_label;
    for (int i = 0; i < count; i++) {
        if (kws_label[i].labels)free (kws_label[i].labels);
    }
    if (s_keyword_list_user.kws_label) free (s_keyword_list_user.kws_label);

    return 0;
}

ATTRIBUTE_IRAM0_TEXT int VspDoCtcScorePrepare()
{
    // initialize s_probabilities
    printf("KWS Ver:   %s\n", OwlKwsGetKwsVersion());
    VspInitCtcDemoKwsLabel();
    for (int j = CONFIG_VSP_KWS_MODEL_OUTPUT_DIM; j < WIN_LENGTH * CONFIG_VSP_KWS_MODEL_OUTPUT_DIM; j++) {
        s_probabilities[j] = 0.0000001;
    }

    return 0;
}

ATTRIBUTE_IRAM0_TEXT int VspDoCtcScore(VSP_CONTEXT *context, unsigned char *kws_index)
{
    if (!context->snpu_buffer)
        return -1;

    *kws_index = 0x0;
    unsigned short *rnn_out = (unsigned short*)OwlKwsGetSnpuOutBuffer(context->snpu_buffer);
    VspFloat16ArrayToFloat32Array(rnn_out, (unsigned int *)s_probability, CONFIG_VSP_KWS_MODEL_INPUT_DIM);
    float total_prob = 0.f;

    // calc softmax
    for (int i = 0; i < CONFIG_VSP_KWS_MODEL_OUTPUT_DIM; i++) {
        s_probability[i] = expf(s_probability[i]);
        total_prob += s_probability[i];
    }
    for (int i = 0; i < CONFIG_VSP_KWS_MODEL_OUTPUT_DIM; i++) {
        s_probability[i] = s_probability[i] / total_prob;
    }

    if (s_probability[0] > 0.9) return 0;
    for (int i = 0; i < WIN_LENGTH - 1; i++) {
        for (int j = 0; j < CONFIG_VSP_KWS_MODEL_OUTPUT_DIM; j++) {
            s_probabilities[i * CONFIG_VSP_KWS_MODEL_OUTPUT_DIM + j] = s_probabilities[(i + 1) * CONFIG_VSP_KWS_MODEL_OUTPUT_DIM + j];
        }
    }
    for (int j = 0; j < CONFIG_VSP_KWS_MODEL_OUTPUT_DIM; j++) {
        s_probabilities[(WIN_LENGTH - 1) * CONFIG_VSP_KWS_MODEL_OUTPUT_DIM + j] = s_probability[j];
    }
   
    // score
    VSP_KWS_LIST *keyword_list;
    if (s_keyword_list_user.count > 0) {
        keyword_list = &s_keyword_list_user;
    }
    else {
        keyword_list = &s_keyword_list_demo;
    }
    for (int i = 0; i < keyword_list->count; i++) {
        float score = OwlKwsScoreKws(s_probabilities
                , WIN_LENGTH
                , CONFIG_VSP_KWS_MODEL_OUTPUT_DIM
                , 55
                , keyword_list->kws_label[i].labels
                , keyword_list->kws_label[i].label_len);
        if (score > keyword_list->kws_label[i].score_threshold && score <= 100) {
            printf ("############ Label_index:[%d] Score:%f Activation\n", keyword_list->kws_label[i].label_index, score);
            *kws_index = keyword_list->kws_label[i].label_index;
            for (int j = CONFIG_VSP_KWS_MODEL_OUTPUT_DIM; j < WIN_LENGTH * CONFIG_VSP_KWS_MODEL_OUTPUT_DIM; j++) {
                s_probabilities[j] = 0.0000001;
            }
        }
    }

    return 0;
}

