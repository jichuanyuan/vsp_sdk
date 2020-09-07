/* Voice Signal Preprocess
 * Copyright (C) 2001-2019 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_hook_bluetooth_v1_0.c
 *
 */

#include <stdio.h>
#include <string.h>

#include <autoconf.h>
#include <vsp_message.h>
#include <vsp_context.h>
#include <vsp_ext.h>


#include <driver/misc.h>
#include <driver/irr.h>

#include "../vsp_buffer.h"
#include "../common/vsp_plc_event.h"
#include "vsp_hook.h"

#include <board_config.h>

#include <driver/audio_out.h>
#include <driver/dsp.h>
#include <driver/delay.h>
#include <driver/spi_flash.h>
#include <driver/gpio.h>
#include <driver/irr.h>
#include <driver/clock.h>
#include <driver/uart.h>
#include <driver/uart_message.h>

#define LOG_TAG "[HOOK]"

//=================================================================================================
static int s_connect_state = -1;                  //0: bluetooth connect;1: bt connected，ble unconnected;2:ble connected，bt unconnected; 3:bt,ble connected;
static int s_wav_stream_state = 0;                //0:stop wav stream; 1:start pcm wav stream;2:start opus wav stream;
static int s_music_state = -1;                    //0: pause; 1: play
static int s_led_state = -1;                      //led state, default;
static int s_mtc_flag = 0;                        //MTC;
//=================================================================================================

static char _UartGetState(void)
{
    switch (UartGetCommandID()) {
        case UCI_NOTIFY_RX_CONNECT_STATE:
        {
            s_connect_state = UartGetCommandState();
            break;
        }
        case UCI_NOTIFY_RX_WAV_STREAM_STATE:
        {
            s_wav_stream_state = UartGetCommandState();
            PLC_STATUS plc_status = {.vpa_mode = s_wav_stream_state == 1 ? PLC_STATUS_VPA_TALKING : PLC_STATUS_VPA_ACTIVE};
            // VspSetPlcStatus(PST_SWITCH_VPA_MODE, &plc_status);
            break;
        }
        case UCI_NOTIFY_RX_MUSIC_STATE:
        {
            s_music_state = UartGetCommandState();
            break;
        }
        case UCI_NOTIFY_RX_LED_STATE:
        {
           s_led_state = UartGetCommandState();
            break;
        }
        case UCI_NOTIFY_RX_MTC_STATE:
        {
            s_mtc_flag = UartGetCommandState();
            break;
        }
        default:
            break;
    }

    return 0;
}

static int _HookProcessUartSendWav(char *wav_addr, unsigned int wav_length)
{
    return UartSendWav(wav_addr, wav_length);
}

static int _HookProcessUartSendWavEnd(void)
{
    return UartSendWavEnd();
}

static int _HookProcessUartSendOpusData(char *data_addr, unsigned int data_length)
{
    return UartSendCompressedAudio(data_addr, data_length);
}

//=================================================================================================
// Hook Event Process
#if defined (CONFIG_VSP_OUT_INTERLACED) && (defined CONFIG_VSP_CF_BT_V1_0_UART_SEND_OUTPUT_CHANNLE_DATA)
#define DEINTERLACE_BUFF_LEN  1024
static short s_deinterlace_buff[DEINTERLACE_BUFF_LEN];
# endif
static int _PlcUartSendOutputData(int value)
{
#ifdef CONFIG_VSP_CF_BT_V1_0_ENABLE_UART_SEND_OUTPUT_DATA
    VSP_CONTEXT *ctx_buffer;
    unsigned int ctx_size;
    int current_context_index = 0;
    int max_index_in_channel  = 0;
    static int index = 0;
    VspGetSRAMContext(current_context_index, &ctx_buffer, &ctx_size);
    VSP_CONTEXT_HEADER *context_header = (VSP_CONTEXT_HEADER *)DEV_TO_MCU(ctx_buffer->ctx_header);
    int context_num_per_channel = context_header->frame_num_per_channel / context_header->frame_num_per_context;
    switch (value) {
        case UPR_SEND_WAV:
            {
                if (index == 0) {
                    for (int i = 0; i < context_num_per_channel; i++) {
                        VspGetSRAMContext(i, &ctx_buffer, &ctx_size);
                        if (ctx_buffer->ctx_index > max_index_in_channel) max_index_in_channel = ctx_buffer->ctx_index;
                    }
                    VspGetSRAMContext(max_index_in_channel, &ctx_buffer, &ctx_size);
                    current_context_index = max_index_in_channel % context_num_per_channel;
                    index = max_index_in_channel + 1;
                } else {
                    VspGetSRAMContext(index, &ctx_buffer, &ctx_size);
                    current_context_index = index % context_num_per_channel;
                    index ++;
                }

                int frame_length       = context_header->frame_length * context_header->sample_rate / 1000;
                int context_sample_num = frame_length * context_header->frame_num_per_context;
#if defined CONFIG_VSP_CF_BT_V1_0_UART_SEND_OUTPUT_CHANNLE_DATA
                short *send_addr = (short *)DEV_TO_MCU(ctx_buffer->out_buffer);
#elif defined CONFIG_VSP_CF_BT_V1_0_UART_SEND_MIC_CHANNLE_DATA
                short *send_addr = (((short *)DEV_TO_MCU(context_header->mic_buffer)) + context_sample_num * current_context_index);
#endif

#if defined (CONFIG_VSP_OUT_INTERLACED) && (defined CONFIG_VSP_CF_BT_V1_0_UART_SEND_OUTPUT_CHANNLE_DATA)
                if (context_sample_num > DEINTERLACE_BUFF_LEN) {
                    printf(LOG_TAG"s_deinterlace_buff is smaller\n");
                    return -1;
                }

                //Deinterlace
                int out_num = context_header->out_num;
                for(int i = 0; i < context_sample_num; i++) {
                    s_deinterlace_buff[i] = send_addr[out_num*i];
                }
                _HookProcessUartSendWav((char *)s_deinterlace_buff, context_sample_num * sizeof(short));
#else
                _HookProcessUartSendWav((char *)send_addr, context_sample_num * sizeof(short));
#endif
                break;
            }
        case UPR_SEND_OPUS_DATA:
            {
                int frame_num_per_context = context_header->frame_num_per_context;
                int frame_num_per_channel = context_header->frame_num_per_channel;
                max_index_in_channel = 0;
                if (index == 0) {
                    for (int i = 0; i < context_num_per_channel; i++) {
                        VspGetSRAMContext(i, &ctx_buffer, &ctx_size);
                        if (ctx_buffer->ctx_index > max_index_in_channel) max_index_in_channel = ctx_buffer->ctx_index;
                    }
                    VspGetSRAMContext(max_index_in_channel, &ctx_buffer, &ctx_size);
                    current_context_index = max_index_in_channel * frame_num_per_context % frame_num_per_channel;
                    index = max_index_in_channel + 1;
                } else {
                    VspGetSRAMContext(index, &ctx_buffer, &ctx_size);
                    current_context_index = index * frame_num_per_context % frame_num_per_channel;
                    index ++;
                }

                VSP_EXT_BUFFER *ext_buffer = DEV_TO_MCU((ctx_buffer->ext_buffer));
                VSP_CODEC_DATA_HEADER *codec_header = &(ext_buffer->buffer.codec_data.codec_header);
                unsigned int output_addr = (unsigned int) DEV_TO_MCU((ext_buffer->buffer.codec_data.data));
                unsigned int frame_num = codec_header->frame_num;
                unsigned int output_length = 0;
                for (int i = 0; i < frame_num; i++) {
                    output_length += ext_buffer->buffer.codec_data.codec_size[i];
                }
                if (output_length)
                    _HookProcessUartSendOpusData((char *)output_addr, output_length);
                break;
            }
        case UPR_SEND_WAV_END:
            index = 0;
            // _HookProcessUartSendWavEnd();
            break;
        default:
            break;
    }

#endif

    return 0;
}

static int _HookProcessUart(unsigned int event_id)
{
    if(event_id > 99 )printf("event_id =%d\n", event_id);
    int result = -1;
    static unsigned int send_wav_flag = 0;
    switch(event_id) {
        case 105:
            UartSendCommand(UCI_NOTIFY_TX_MUSIC_STATE, UCA_VOLUME_UP);
            break;
        case 106:
            UartSendCommand(UCI_NOTIFY_TX_MUSIC_STATE, UCA_VOLUME_DOWN);
            break;
        case 103:
            UartSendCommand(UCI_NOTIFY_TX_MUSIC_STATE, UCA_MUSIC_PAUSE);
            break;
        case 104:
            UartSendCommand(UCI_NOTIFY_TX_MUSIC_STATE, UCA_MUSIC_PLAY);
            break;
        case 113:
            UartSendCommand(UCI_NOTIFY_TX_MUSIC_STATE, UCA_MUSIC_NEXT);
            break;
        case 112:
            UartSendCommand(UCI_NOTIFY_TX_MUSIC_STATE, UCA_MUSIC_PREV);
            break;
        case 114:
            UartSendCommand(UCI_NOTIFY_TX_CALLING_STATE, UCA_PHONE_ANSWER);
            break;
        case 115:
            UartSendCommand(UCI_NOTIFY_TX_CALLING_STATE, UCA_PHONE_REJECT);
            break;
        case 101:
        case 100:
            UartSendCommand(UCI_NOTIFY_TX_WAKEUP_STATE, UCA_WAKE_UP);
            //s_wav_stream_state = 1;
        case DSP_PROCESS_DONE_EVENT_ID: // event : DSP callback
            {
                if (s_wav_stream_state == 1) {
                    send_wav_flag = 1;
                    result = UPR_SEND_WAV;
                } else if (s_wav_stream_state == 2) {
                    send_wav_flag = 1;
                    result =  UPR_SEND_OPUS_DATA;
                } else if (send_wav_flag) {
                    send_wav_flag = 0;
                    result =  UPR_SEND_WAV_END;
                }
                break;
            }
        default:
            break;
    }

    _PlcUartSendOutputData(result);
    return result;
}

//=================================================================================================
int HookEventResponse(PLC_EVENT plc_event)
{
    _HookProcessUart(plc_event.event_id);
    return 0;
}

int HookProcessInit(void)
{
    return 0;
}

int HookProcessTick(void)
{
    // printf("%s %d\n", __func__,__LINE__);
    if (UartGetPacket() == 0) {
        _UartGetState();
    }

    return 0;
}

