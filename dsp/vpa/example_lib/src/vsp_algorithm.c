/* Voice Signal Preprocess
 * Copyright (C) 2001-2023 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_algorithm.c: Algorithm Link Code
 *
 */

#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
#include <autoconf.h>

#include <xtensa/config/core.h>

#include <vsp_context.h>
#include <vsp_ext.h>
#include <vsp/vsp_helper.h>
#include <vsp/vsp_attr.h>

#include <base/base_printf.h>

#include <usr_alg.h>
#include <vsp_algorithm.h>

#define FRAME_LEN           512

static short all_data[6*FRAME_LEN] DRAM0_DATA_ATTR;

//==============================================================================================

IRAM0_TEXT_ATTR int VspDoExampleInit(VSP_CONTEXT_HEADER *context_header)
{
    /* 算法初始化代码 */
    return 0;
}

IRAM0_TEXT_ATTR int VspDoTxExampleProc(VSP_CONTEXT *context, int *output_index)
{
    VSP_CONTEXT_HEADER *ctx_header  = context->ctx_header;
    int frame_length               = ctx_header->frame_length * ctx_header->sample_rate / 1000;
    int context_sample_num          = frame_length * ctx_header->frame_num_per_context;

    int ref_num                    = ctx_header->ref_num;
    int mic_num                    = ctx_header->mic_num;
    int channel_num                = mic_num + ref_num;

    short *mic_buffer[ref_num];
    short *ref_buffer[mic_num];

    short out[context_sample_num];

    int i, j;

    for (i = 0; i < mic_num; i++) {
        mic_buffer[i] = VspProcessGetMicFrame(context,i,0); //获取到N个mic数据
    }
    for (i = 0; i < ref_num; i++) {
        ref_buffer[i] = VspProcessGetRefFrame(context,i,0); //获取到N个ref数据
    }

    for (j = 0; j < context_sample_num; j++) { // 把mic和ref按照算法api需要的格式组织
        for (i = 0; i < mic_num; i++) {
            all_data[i+j*channel_num] = mic_buffer[i][j];
        }
        for (i = 0; i < ref_num; i++) {
            all_data[mic_num+i+j*channel_num] = ref_buffer[i][j];
        }
    }

    // TX data processing. eg:
    MixAudio((short *)all_data, (short *)out, mic_num, ref_num, context_sample_num);

    memcpy(context->out_buffer, out, context_sample_num*sizeof(short)); // 把算法的输出数据搬运到context->out_buffer
    *output_index += 1;
    return 0;
}

IRAM0_TEXT_ATTR int VspDoRxExampleProc(VSP_CONTEXT *context, int *output_index)
{
    VSP_CONTEXT_HEADER *ctx_header  = context->ctx_header;

    if (ctx_header->rx_num == 2) { // 双通道处理
        VspCopyRxChannelToOut(context, 0, *output_index);
        VspCopyRxChannelToOut(context, 1, *output_index+1);
        // RX data processing. eg:
        VSPDoSetOutputGain(context, *output_index, -3);  // 对rx数据增益-3dB
        VSPDoSetOutputGain(context, *output_index+1, -3);// 对rx数据增益-3dB

        *output_index += 2;
    }
    else if (ctx_header->rx_num == 1) { // 单通道处理
        VspCopyRxChannelToOut(context, 0, *output_index);
        // RX data processing. eg:
        VSPDoSetOutputGain(context, *output_index, -3);  // 对rx数据增益-3dB

        *output_index += 1;
    }

    return 0;
}

IRAM0_TEXT_ATTR int VspDoExampleDone(void)
{
    return 0;
}

//================================================================================================

IRAM0_TEXT_ATTR int VspDoI2sOutput6Channel16kData(VSP_CONTEXT *context)
{
    VSP_CONTEXT_HEADER *ctx_header  = context->ctx_header;

    int ref_num                    = ctx_header->ref_num;
    int mic_num                    = ctx_header->mic_num;

    if (mic_num != 4 || ref_num != 2)
        return -1;

    short *mic[4];
    short *ref[2];


    for (int i = 0; i < mic_num; i++) {
        mic[i] = VspProcessGetMicFrame(context,i,0); //获取到N个mic数据
    }
    for (int i = 0; i < ref_num; i++) {
        ref[i] = VspProcessGetRefFrame(context,i,0); //获取到N个ref数据
    }

    VspCopy6Channel16kDataTo2Channel48kSpk(context, mic[0], mic[1], mic[2], mic[3], ref[0], ref[1]);

    return 0;
}
