/* Voice Signal Preprocess
 * Copyright (C) 2001-2021 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_hook_8008c+bk3266_conference_v1_0.c
 *
 */

#include <stdio.h>
#include <string.h>

#include <autoconf.h>
#include <vsp_message.h>
#include <vsp_context.h>
#include <vsp_ext.h>
#include "../common/vsp_vpa.h"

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
#include <driver/imageinfo.h>
#include <driver/oem.h>
#include <driver/irq.h>
#include <driver/timer.h>
#include <driver/watchdog.h>
#include <driver/usb_gadget.h>
#include <driver/uac2_core.h>

#include "../common/vsp_agc.h"

#define LOG_TAG "[HOOK]"


//==========================
// uac
static unsigned int uac_data_cycle;
static unsigned int uac_data_playback_pos_w;
struct uac_core_data_update_cbk ucd_cbk;

struct uac_core_data_update_info uac_data_info = {
    .version = 0xFF01,
};



//=================================================================================================
// 0:BT connect; 1:BT connected，BLE unconnected; 2:BLE connected，BT unconnected; 3:BT & BLE connected;
// 0x11:Genie APP connected;
static int s_connect_state = -1;
// 0:stop wav stream; 1:start pcm wav stream; 2:start opus wav stream; 3:start 2-channel opus stream;
// 0x10:BT phone ring started; 0x11:BT phone ring ended;
static int s_wav_stream_state = 0;
// 0: pause; 1: play
static int s_music_state = -1;
// 0: close; 1: open
static int s_mic_state = -1;
// led state, default;
static int s_led_state = -1;
// MTC;
static int s_mtc_flag = 0;
// 0: invalid; 
static int s_plc_event_ctx_index = 0;
//=================================================================================================

#define BT_CONNECT_TIMEOUT_MAX (4000/60) // 4 seconds
static int s_bt_connect_timeout = 0;
static char _UartGetState(void)
{
    switch (UartGetCommandID()) {
        case UCI_NOTIFY_RX_CONNECT_STATE:
        {
            s_connect_state = UartGetCommandState();
            if (s_connect_state == 0x11) { // Genie APP connected
                s_bt_connect_timeout = BT_CONNECT_TIMEOUT_MAX;
            }
            break;
        }
        case UCI_NOTIFY_RX_WAV_STREAM_STATE:
        {
            int wav_state = UartGetCommandState();
            printf("%d\n", wav_state);
            PLC_STATUS plc_status = {.vpa_mode = PLC_STATUS_VPA_ACTIVE};
            if (wav_state == 0x11) {// Phone ring start
                s_plc_event_ctx_index = 0;
                plc_status.vpa_mode = PLC_STATUS_VPA_TALKING;
#ifdef CONFIG_VSP_PLC_ENABLE_AGC
                // Disable AGC
                AUDIO_IN_AGC_CONFIG config = {
                    .mode         = AUDIO_IN_AGC_MODE_DISABLE,
                };
                VspAudioInInitAgcConfig(&config);
                AudioInSetMicGain(30); // 恢复板级中设置的MIC和REF增益
                AudioInSetRefGain(2);
#endif
            }
            else if (wav_state == 0x01) { // Start pcm wave (BT sco connected)
                s_plc_event_ctx_index = 0;
                if (s_wav_stream_state == 0x11) {
                    break; // Do not switch plc status
                }
                else {
                    plc_status.vpa_mode = PLC_STATUS_VPA_TALKING;
#ifdef CONFIG_VSP_PLC_ENABLE_AGC
                // Disable AGC
                AUDIO_IN_AGC_CONFIG config = {
                    .mode         = AUDIO_IN_AGC_MODE_DISABLE,
                };
                VspAudioInInitAgcConfig(&config);
                AudioInSetMicGain(30); // 恢复板级中设置的MIC和REF增益
                AudioInSetRefGain(2);
#endif
                }
            }
            else if (wav_state == 0x00) { // Stop sending speech
                s_plc_event_ctx_index = 0;
#ifdef CONFIG_VSP_PLC_ENABLE_AGC
                // Enable AGC
                VspInitGainControl(NULL);
                VspAudioInInitAgcConfig(NULL);
                VspAudionInSetAgcSmoothParam(50);
#endif
            }
            else if (wav_state == 0x03) { // Start 2mic opus
                s_plc_event_ctx_index = 0;
                plc_status.vpa_mode = PLC_STATUS_VPA_TEST;
#ifdef CONFIG_VSP_PLC_ENABLE_AGC
                // Disable AGC
                AUDIO_IN_AGC_CONFIG config = {
                    .mode         = AUDIO_IN_AGC_MODE_DISABLE,
                };
                VspAudioInInitAgcConfig(&config);
                AudioInSetMicGain(30); // 恢复板级中设置的MIC和REF增益
                AudioInSetRefGain(2);
#endif
            }

            VspSetPlcStatus(PST_SWITCH_VPA_MODE, &plc_status);
            s_wav_stream_state = wav_state;
            break;
        }
        case UCI_NOTIFY_RX_MUSIC_STATE:
        {
            s_music_state = UartGetCommandState();
            break;
        }
        case UCI_NOTIFY_RX_MIC_STATE:
        {
            s_mic_state = UartGetCommandState();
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
        case UCI_NOTIFY_RX_QUERY_IMAGEINFO:
        {
            if (UartGetCommandState() == UCA_QUERY_IMAGEINFO){
                UartSendImageinfo();
            }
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
    if (s_wav_stream_state == 0x03) {
        return UartSendCommandWithData(UCI_NOTIFY_TX_2MIC_OPUS_DATA, (unsigned char *)data_addr, data_length);
    }
    else {
        return UartSendCompressedAudio(data_addr, data_length);
    }
}

//=================================================================================================
// Hook Event Process
#define DEINTERLACE_BUFF_LEN  1920
#if defined (CONFIG_VSP_OUT_INTERLACED) && (defined CONFIG_VSP_CF_BT_V1_0_UART_SEND_OUTPUT_CHANNLE_DATA)
static short s_deinterlace_buff[DEINTERLACE_BUFF_LEN];
#endif

static unsigned char *uac_data_buffer = NULL;
static unsigned int s_uac_flag = 0;


#if 0 // 以查询方式获取uac下行数据
static short s_deinterlace_buff[DEINTERLACE_BUFF_LEN] __attribute__((aligned(32))) = {0};
static unsigned int s_buff_w = 0;

// 数据量足够时返回0和指针参数，数据量不够时，返回-1
static int _GetUacPlaybackData(void *p) {
    static unsigned int pos_r = 0;
    static unsigned int cycle = 0;

    unsigned char *buff = (unsigned char *)uac_data_info.playback_buff_addr;
    unsigned int buff_len = uac_data_info.playback_buff_len;
    unsigned int pos_w = uac_data_playback_pos_w;

    if (cycle < uac_data_cycle) {
//        printf("cycle err %d\n", uac_data_cycle - cycle);
        cycle = uac_data_cycle - 1;
    }



    unsigned int data_size = (pos_w + buff_len - pos_r) % buff_len;
//    printf("-%d\n", data_size);
    if (data_size < 128) {
        return -1;
    }

#if 1
    if (data_size > 1024 && s_uac_flag == 0) {
        PLC_EVENT plc_event = {.event_id = 234, .ctx_index = 0};
        VspTriggerPlcEvent(plc_event);
    }

    for (int i = 0; i < data_size; i ++) {
        unsigned int index_f = (pos_r + i) >= buff_len ? (pos_r + i - buff_len) : (pos_r + i);
        unsigned int index_t = (s_buff_w + i) >= sizeof(s_deinterlace_buff) ? (s_buff_w + i - sizeof(s_deinterlace_buff)) : (s_buff_w + i);

        ((unsigned char *)s_deinterlace_buff)[index_t] = buff[index_f];
    }
    pos_r = (pos_r + data_size) % buff_len;
    s_buff_w = (s_buff_w + data_size) % sizeof(s_deinterlace_buff);
#endif

    cycle = uac_data_cycle;
    return -1;

}
#endif


static int _PlcUartSendOutputData(int value)
{
#ifdef CONFIG_VSP_CF_BT_V1_0_ENABLE_UART_SEND_OUTPUT_DATA
    VSP_CONTEXT *ctx_buffer;
    unsigned int ctx_size;
    
    VspGetSRAMContext(s_plc_event_ctx_index, &ctx_buffer, &ctx_size);
    VSP_CONTEXT_HEADER *context_header = (VSP_CONTEXT_HEADER *)DEV_TO_MCU(ctx_buffer->ctx_header);
    switch (value) {
        case UPR_SEND_WAV:
            {
                if (s_plc_event_ctx_index == 0) break;
                int frame_length       = context_header->frame_length * context_header->sample_rate / 1000;
                int context_sample_num = frame_length * context_header->frame_num_per_context;
# if defined CONFIG_VSP_CF_BT_V1_0_UART_SEND_OUTPUT_CHANNLE_DATA
                short *send_addr = (short *)DEV_TO_MCU(ctx_buffer->out_buffer);
# elif defined CONFIG_VSP_CF_BT_V1_0_UART_SEND_MIC_CHANNLE_DATA
                short *send_addr = (((short *)DEV_TO_MCU(context_header->mic_buffer)) + context_sample_num * current_context_index);
# endif
                if (s_uac_flag == 0) {
# if defined (CONFIG_VSP_OUT_INTERLACED) && (defined CONFIG_VSP_CF_BT_V1_0_UART_SEND_OUTPUT_CHANNLE_DATA)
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
# else
                    _HookProcessUartSendWav((char *)send_addr, context_sample_num * sizeof(short));
# endif
                } else {

                    static unsigned char *tmp_addr = NULL;

                    unsigned int pos_w = uac_data_playback_pos_w;
                    unsigned char *buff = (unsigned char *)uac_data_info.playback_buff_addr;

                    if (tmp_addr == uac_data_buffer) {
//                        printf("X\n");
//                        return 0;
                    } else if (s_uac_flag == 0) {
                        PLC_EVENT plc_event = {.event_id = 234, .ctx_index = 0};
                        VspTriggerPlcEvent(plc_event);
                    }
                    tmp_addr = uac_data_buffer;

                    _HookProcessUartSendWav((char *)uac_data_buffer, context_sample_num * sizeof(short));
                }
                break;
            }
        case UPR_SEND_OPUS_DATA:
            {
                if (s_plc_event_ctx_index == 0) break;
                VSP_EXT_BUFFER *ext_buffer = DEV_TO_MCU((ctx_buffer->ext_buffer));
                VSP_CODEC_DATA_HEADER *codec_header = &(ext_buffer->buffer.codec_data.codec_header);
                unsigned int output_addr = (unsigned int) DEV_TO_MCU((ext_buffer->buffer.codec_data.data));
                unsigned int frame_num = codec_header->frame_num;
                unsigned int output_length = 0;
                for (int i = 0; i < frame_num; i++) {
                    output_length += ext_buffer->buffer.codec_data.codec_size[i];
                }
                if (output_length) {
                    if (((s_wav_stream_state == 0x03) && (output_length != (frame_num*40*2)))
                        || ((s_wav_stream_state == 0x02) && (output_length != (frame_num*40)))) {
                        // Filter invalid packet length
                        break;
                    }
                    printf(LOG_TAG"frame_num: %d, output_length: %d\n", frame_num, output_length);
                    _HookProcessUartSendOpusData((char *)output_addr, output_length);
                }
                break;
            }
        case UPR_SEND_WAV_END:
            s_plc_event_ctx_index = 0;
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
//    if(event_id > 99) printf(LOG_TAG"event_id = %d\n",event_id);
    int result = -1;
    static unsigned int send_wav_flag = 0;

    if (s_mic_state == 0) {
        send_wav_flag = 0;
        return -1;
    }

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
        case 80:
        case 233: {
            if (s_uac_flag == 0) break;
            s_uac_flag = 0;
            UartSendCommand(UCI_NOTIFY_TX_WAKEUP_STATE, 1);
            break;
                  }
        case 81:
        case 234:
            if (s_uac_flag == 1) break;
            s_uac_flag = 1;
        case 101:
        case 100:
        {
            if (s_bt_connect_timeout == 0) { // 天猫精灵APP连接4秒后才做唤醒处理
                UartSendCommand(UCI_NOTIFY_TX_WAKEUP_STATE, UCA_WAKE_UP);
            }
        }
            //s_wav_stream_state = 1;
        case DSP_PROCESS_DONE_EVENT_ID: // event : DSP callback
            {
                if (s_bt_connect_timeout > 0) {
                    s_bt_connect_timeout--;
                }
                if (s_wav_stream_state == 1) {
                    send_wav_flag = 1;
                    result = UPR_SEND_WAV;
                } else if ((s_wav_stream_state == 2) || (s_wav_stream_state == 3)) {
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

static void _RebootToFactoryFirmware(void)
{
    extern int _start_boot_switch_;
    *(volatile unsigned int *)&_start_boot_switch_ = 0x42555831; // 写"BUX1"到寄存器

    // Watchdog reset
    WatchdogInit(1, 1, NULL);
    while(1) {}
}

//=================================================================================================
int HookEventResponse(PLC_EVENT plc_event)
{
    _HookProcessUart(plc_event.event_id);
    s_plc_event_ctx_index = plc_event.ctx_index;
    return 0;
}

static int _ButtonCallback(unsigned int port, void *pdata)
{
    printf("port %d\n", port);
    PLC_EVENT plc_event = {.event_id = 100, .ctx_index = 0};
    VspTriggerPlcEvent(plc_event);

    switch (port) {
        case 1:{
            break;
        }
        case 2:{
            break;
        }
        case 3:{
            break;
        }
        default:
            break;
    }

    return 0;
}

static int uac_playback_cbk(unsigned int w_pos)
{
    static unsigned int w_pos_before;
    unsigned int buff_size;

    if (w_pos_before == w_pos)
        return -1;

    buff_size = uac_data_info.playback_buff_len;
    if (w_pos > buff_size)
        return -1;

    if (w_pos == 0)
        uac_data_cycle++;

    uac_data_playback_pos_w = w_pos;
    w_pos_before = w_pos;

    // 在中断内获取uac数据
    unsigned int pos_w = uac_data_playback_pos_w;
    unsigned char *buff = (unsigned char *)uac_data_info.playback_buff_addr;

    if (pos_w < DEINTERLACE_BUFF_LEN) {
        uac_data_buffer =  ((unsigned char *)buff) + DEINTERLACE_BUFF_LEN;
    } else {
        uac_data_buffer =  (unsigned char *)buff;
    }
    return 0;
}
int HookProcessInit(void)
{
#if 0
    GpioSetDirection(32, GPIO_DIRECTION_INPUT);
    if (GpioEnableTrigger(32, GPIO_TRIGGER_EDGE_BOTH, _ButtonCallback, NULL)) {
        printf(LOG_TAG"GpioEnableTrigger Failed !\n");
        return -1;
    }
#endif
    GpioSetDirection(33, GPIO_DIRECTION_INPUT);
    if (GpioEnableTrigger(33, GPIO_TRIGGER_EDGE_BOTH, _ButtonCallback, NULL)) {
        printf(LOG_TAG"GpioEnableTrigger Failed !\n");
        return -1;
    }
    GpioSetDirection(34, GPIO_DIRECTION_INPUT);
    if (GpioEnableTrigger(34, GPIO_TRIGGER_EDGE_BOTH, _ButtonCallback, NULL)) {
        printf(LOG_TAG"GpioEnableTrigger Failed !\n");
        return -1;
    }



    // 用于获取uac下行数据
    static int init = 0;
    if (!init) {
        ucd_cbk.playback = uac_playback_cbk;
        uac_core_data_update_get_info(&uac_data_info);
        uac_core_data_update_callback_register(&ucd_cbk);
        init = 1;
    }

    printf("pos [%d] %d/%d\n", uac_data_cycle, uac_data_playback_pos_w, uac_data_info.playback_buff_len);
   
    return 0;
}

int HookProcessTick(void)
{
    //_GetUacPlaybackData(NULL);

    if (UartGetPacket() == 0) {
        _UartGetState();
    }

    return 0;
}

