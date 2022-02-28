
/* Voice Signal Preprocess
 * Copyright (C) 2001-2019 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_hook_oneshort_v1_0.c
 *
 */

#include <stdio.h>
#include <types.h>

#include "vsp_hook.h"
#include "../common/uart_message_v2.h"
#include "../vsp_buffer.h"

#include <autoconf.h>
#include <board_config.h>
#include <vsp_context.h>

#define LOG_TAG "[HOOK]"

#define _SERIAL_PORT_ 0
#define _BAUDRATE_ 1500000


static MSG_PACK s_ntf_pcm_data = {
    .port = _SERIAL_PORT_,
    .msg_header.magic = MSG_HOST_MAGIC,
    .msg_header.cmd = MSG_NTF_PCM_DATA,
    .msg_header.flags = 0,
    .body_addr = NULL,
    .len = 0
};

//=================================================================================================
// Hook Event Process
int HookProcessInit(void) {
    UartMessageAsyncDone();
    UART_MSG_INIT_CONFIG init_config = {
        .magic = MSG_HOST_MAGIC,
        .port = _SERIAL_PORT_,
        .baudrate = _BAUDRATE_,
        .reinit_flag = 1
    };
    UartMessageAsyncInit(&init_config);

    return 0;
}

int HookEventResponse(PLC_EVENT plc_event) {

    if (plc_event.event_id >= 100 && plc_event.event_id < 300)

    printf(LOG_TAG"event_id = %d\n", plc_event.event_id);
    switch (plc_event.event_id) {
    case DSP_PROCESS_DONE_EVENT_ID:
        {

            VSP_CONTEXT *ctx_buffer;
            unsigned int ctx_size;

            VspGetSRAMContext(plc_event.ctx_index, &ctx_buffer, &ctx_size);
            VSP_CONTEXT_HEADER *context_header = (VSP_CONTEXT_HEADER *)DEV_TO_MCU(ctx_buffer->ctx_header);
            int frame_num_per_context = context_header->frame_num_per_context;
            int frame_num_per_channel = context_header->frame_num_per_channel;
            int frame_length       = context_header->frame_length * context_header->sample_rate / 1000;
            int context_sample_num = frame_length * context_header->frame_num_per_context;
            int offset = context_sample_num * (plc_event.ctx_index % (frame_num_per_channel / frame_num_per_context)); // 样点数
            int channer_offset = frame_num_per_channel * frame_length; // 样点数

            s_ntf_pcm_data.len = context_sample_num * sizeof(SAMPLE);

#ifdef CONFIG_ENABLE_UART_RECORD_MIC_0
            SAMPLE *send_addr_0 = (((SAMPLE *)DEV_TO_MCU(context_header->mic_buffer)) + 0 * channer_offset + offset);
            s_ntf_pcm_data.body_addr = (unsigned char*)send_addr_0;
            UartMessageAsyncSend(&s_ntf_pcm_data);
#endif
#ifdef CONFIG_ENABLE_UART_RECORD_MIC_1
            SAMPLE *send_addr_1 = (((SAMPLE *)DEV_TO_MCU(context_header->mic_buffer)) + 1 * channer_offset + offset);
            s_ntf_pcm_data.body_addr = (unsigned char*)send_addr_1;
            UartMessageAsyncSend(&s_ntf_pcm_data);
#endif
#ifdef CONFIG_ENABLE_UART_RECORD_MIC_2
            SAMPLE *send_addr_2 = (((SAMPLE *)DEV_TO_MCU(context_header->mic_buffer)) + 2 * channer_offset + offset);
            s_ntf_pcm_data.body_addr = (unsigned char*)send_addr_2;
            UartMessageAsyncSend(&s_ntf_pcm_data);
#endif
#ifdef CONFIG_ENABLE_UART_RECORD_MIC_3
            SAMPLE *send_addr_3 = (((SAMPLE *)DEV_TO_MCU(context_header->mic_buffer)) + 3 * channer_offset + offset);
            s_ntf_pcm_data.body_addr = (unsigned char*)send_addr_3;
            UartMessageAsyncSend(&s_ntf_pcm_data);
#endif
#ifdef CONFIG_ENABLE_UART_RECORD_REF_0
            SAMPLE *send_addr_4 = (((SAMPLE *)DEV_TO_MCU(context_header->ref_buffer)) + 0 * channer_offset + offset);
            s_ntf_pcm_data.body_addr = (unsigned char*)send_addr_4;
            UartMessageAsyncSend(&s_ntf_pcm_data);
#endif
#ifdef CONFIG_ENABLE_UART_RECORD_REF_1
            SAMPLE *send_addr_5 = (((SAMPLE *)DEV_TO_MCU(context_header->ref_buffer)) + 1 * channer_offset + offset);
            s_ntf_pcm_data.body_addr = (unsigned char*)send_addr_5;
            UartMessageAsyncSend(&s_ntf_pcm_data);
#endif

#ifdef CONFIG_ENABLE_UART_RECORD_OUT_0
            int numerator = CONFIG_ENABLE_UART_RECORD_OUT_0_SIZE_DIV <= 0 ? 1 : CONFIG_ENABLE_UART_RECORD_OUT_0_SIZE_DIV;
            int denominator = CONFIG_ENABLE_UART_RECORD_OUT_0_SIZE_DIV >= 0 ? 1 : -CONFIG_ENABLE_UART_RECORD_OUT_0_SIZE_DIV;

            s_ntf_pcm_data.len = context_sample_num * sizeof(SAMPLE) * numerator / denominator;
            SAMPLE *send_addr_6 = (SAMPLE *)DEV_TO_MCU(ctx_buffer->out_buffer);
            s_ntf_pcm_data.body_addr = (unsigned char*)send_addr_6;
            UartMessageAsyncSend(&s_ntf_pcm_data);
#endif
            break;
        }

    default:
        break;

    }

    return 0;
}

int HookProcessTick(void) {
    UartMessageAsyncTick();
    return 0;
}

