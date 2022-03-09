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
#include "../common/vsp_queue.h"

#define LOG_TAG "[HOOK]"

//==========================
// uac
static unsigned int uac_data_cycle;
static unsigned int uac_data_playback_pos_w;
struct uac_core_data_update_cbk ucd_cbk;

struct uac_core_data_update_info uac_data_info = {.version = 0xFF01,};

//=================================================================================================
static int s_mic_state = -1;
static int s_led_state = -1;
static int s_plc_event_ctx_index = 0;
//=================================================================================================
// Hook Event Process

#define _CTX_NUM_OF_CHANNEL (CONFIG_VSP_SRAM_FRAME_NUM_PER_CHANNEL / CONFIG_VSP_FRAME_NUM_PER_CONTEXT)
#define _CTX_SINGLE_SIZE (VSP_FRAME_SIZE * CONFIG_VSP_FRAME_NUM_PER_CONTEXT * sizeof(SAMPLE))  // 一个context周期单通道数据量
#define _CTX_SINGLE_NUM  (VSP_FRAME_SIZE * CONFIG_VSP_FRAME_NUM_PER_CONTEXT)                   // 一个context周期单通道样点数
#define _OUT_SAMPLES CONFIG_VSP_CF_CON_OUT_SAMPLES
#define _S_COUNT  CONFIG_VSP_CF_CON_OUT_BUF_COUNT

static short s_out_buff[_OUT_SAMPLES * _S_COUNT] __attribute__((aligned(128)));
static int s_o_buff_w = 0; //s_out_buff 的写指针

static unsigned char *uac_data_addr_r = NULL;
static unsigned int s_uac_flag = 0;

static int volume_map;
static unsigned int s_mic_mute = 0;

/*
static void _RebootToFactoryFirmware(void)
{
    extern int _start_boot_switch_;
    *(volatile unsigned int *)&_start_boot_switch_ = 0x42555831; // 写"BUX1"到寄存器

    // Watchdog reset
    WatchdogInit(1, 1, NULL);
    while(1) {}
}
*/

//=================================================================================================

static int play_ctx_index = 0;
static int play_flag = 0;
int HookEventResponse(PLC_EVENT plc_event)
{
    unsigned int event_id = plc_event.event_id;

    switch(event_id) {
        case UAC_UP_STREAM_OFF:
            break;
        case UAC_DOWN_SET_VOLUME:
            volume_map = plc_event.uac_volume;
            printf("volume_map %d\n", plc_event.uac_volume);
            break;
        case UAC_DOWN_STREAM_OFF:
            printf("off\n");
            s_uac_flag = 0;
            play_flag = 0;
            break;
        case UAC_DOWN_STREAM_ON:
            printf("on\n");
            s_uac_flag = 1;
# ifdef CONFIG_VSP_CF_CON_PLAY_MODE_2
            play_ctx_index = s_plc_event_ctx_index;

            VSP_CONTEXT *ctx_buffer;
            unsigned int ctx_size;
            VspGetSRAMContext(play_ctx_index, &ctx_buffer, &ctx_size);
            VSP_CONTEXT_HEADER *ctx_header = (VSP_CONTEXT_HEADER *)DEV_TO_MCU(ctx_buffer->ctx_header);
            short *rx_out = (unsigned int)(ctx_buffer->out_buffer + _CTX_SINGLE_NUM * (CONFIG_VSP_OUT_NUM - 1)) - (unsigned int)(ctx_header->ctx_buffer);
            AudioOutPlay(AUDIO_OUT_ROUTE_BUFFER, (const short *)rx_out, _CTX_SINGLE_SIZE);
# endif
            break;
        case DSP_PROCESS_DONE_EVENT_ID:
            s_plc_event_ctx_index = plc_event.ctx_index;
            break;
        default: break;
    }

    if (plc_event.event_id == DSP_PROCESS_DONE_EVENT_ID && uac_data_addr_r) {
        VSP_CONTEXT *ctx_buffer;
        unsigned int ctx_size;
        VspGetSRAMContext(s_plc_event_ctx_index, &ctx_buffer, &ctx_size);
        short *current_out_addr = (short *)DEV_TO_MCU(ctx_buffer->out_buffer);
            VSP_CONTEXT_HEADER *ctx_header = (VSP_CONTEXT_HEADER *)DEV_TO_MCU(ctx_buffer->ctx_header);
        short *current_mic_addr = (short *)DEV_TO_MCU(ctx_header->mic_buffer) + (s_plc_event_ctx_index % _CTX_NUM_OF_CHANNEL) * _CTX_SINGLE_NUM;

        if (s_uac_flag == 1) {
            memcpy(&s_out_buff[s_o_buff_w], &current_out_addr[_CTX_SINGLE_NUM * (CONFIG_VSP_OUT_NUM - 1)], _CTX_SINGLE_SIZE); // RX out 在最后一路单独放了一份
//            memcpy(&s_out_buff[s_o_buff_w], current_mic_addr, _CTX_SINGLE_SIZE); // RX out 在最后一路单独放了一份

# ifdef CONFIG_VSP_CF_CON_PLAY_MODE_1
            AudioOutPlay(AUDIO_OUT_ROUTE_BUFFER, (const short *)(s_o_buff_w * sizeof(short)), _CTX_SINGLE_SIZE); // 每次播一个context的数据
# endif
            s_o_buff_w += _CTX_SINGLE_NUM;
            s_o_buff_w = (s_o_buff_w >= (_OUT_SAMPLES * _S_COUNT)) ? 0 : s_o_buff_w;

# if 0 // 每次播_OUT_SAMPLES个样点
            static unsigned int _index_prev = 0;
            unsigned int        _index_cur  = s_o_buff_w / _OUT_SAMPLES; // 分块播放
            if (_index_prev != _index_cur) {
                _index_prev = _index_cur;
#  ifdef CONFIG_VSP_CF_CON_PLAY_MODE_1
                AudioOutPlay(AUDIO_OUT_ROUTE_BUFFER, (const short *)(_OUT_SAMPLES * _index_cur * sizeof(short)), _OUT_SAMPLES * sizeof(short));
#  endif
            }
# endif
        }

    }

    return 0;
}


#define BUTTON_VOLUME_UP_GPIO   (14)
#define BUTTON_VOLUME_DOWN_GPIO (32)
#define BUTTON_MIC_NUTE_GPIO    (33)


static unsigned char s_mic_gain[4];
static unsigned char s_ref_gain[2];


static unsigned int s_mic_mute_flag = 1;
static unsigned int s_volume_up_flag = 1;
static unsigned int s_volume_down_flag = 1;

static int _ButtonMicMuteTimerCallback(void *data)
{
    unsigned int gpio = (unsigned int) data;

    if (GpioGetLevel(gpio)) {
        return 0;
    }

    if (!s_mic_mute) {
        for (int i = 0; i < sizeof(s_mic_gain); i++) {
            AudioInSetMicChannelGain(i, 0);
        }

        for (int i = 0; i < sizeof(s_ref_gain); i++) {
            AudioInSetRefChannelGain(i, 0);
        }
    } else {
        for (int i = 0; i < sizeof(s_mic_gain); i++) {
            AudioInSetMicChannelGain(i, s_mic_gain[i]);
        }

        for (int i = 0; i < sizeof(s_ref_gain); i++) {
            AudioInSetRefChannelGain(i , s_ref_gain[i]);
        }
    }
    s_mic_mute = !s_mic_mute;

    TimerUnregisterCallback(_ButtonMicMuteTimerCallback);

    s_mic_mute_flag = 1;
    return 0;
}

static int _ButtonVolumeUpTimerCallback(void *data)
{
    unsigned int gpio = (unsigned int) data;

    if (GpioGetLevel(gpio)) {
        return 0;
    }

    s_volume_up_flag = 1;
    TimerUnregisterCallback(_ButtonVolumeUpTimerCallback);
    return 0;
}


static int _ButtonVolumeDownTimerCallback(void *data)
{
    unsigned int gpio = (unsigned int) data;

    if (GpioGetLevel(gpio)) {
        return 0;
    }

    s_volume_down_flag = 1;
    TimerUnregisterCallback(_ButtonVolumeDownTimerCallback);
    return 0;
}

static int _ButtonGpioCallback(unsigned int port, void *pdata)
{

    unsigned int gpio = (unsigned int)pdata;
    switch (gpio) {
    case BUTTON_VOLUME_UP_GPIO:
        {
            if (s_volume_up_flag) {
                AudioOutSetVolume(AUDIO_OUT_ROUTE_BUFFER, ++volume_map > 18 ? 18 : volume_map);
//                printf("+%d\n", volume_map);
                int ret = TimerRegisterCallback(_ButtonVolumeUpTimerCallback, BUTTON_VOLUME_UP_GPIO, 10);
                s_volume_up_flag = 0;
            }
            break;
        }
    case BUTTON_VOLUME_DOWN_GPIO:
        {

            // printf("qqqq\n");
            if (s_volume_down_flag) {
                AudioOutSetVolume(AUDIO_OUT_ROUTE_BUFFER, --volume_map < -18 ? -18 : volume_map);
//                printf("-%d\n", volume_map);
                int ret = TimerRegisterCallback(_ButtonVolumeDownTimerCallback, BUTTON_VOLUME_DOWN_GPIO, 10);
                s_volume_down_flag = 0;
            }
            break;
        }
    case BUTTON_MIC_NUTE_GPIO:
        {
            if (s_mic_mute_flag) {
                int ret = TimerRegisterCallback(_ButtonMicMuteTimerCallback, BUTTON_MIC_NUTE_GPIO, 10);
                s_mic_mute_flag = 0;
            }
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

    if (w_pos_before == w_pos) {
        printf("err: w_pos_before == w_pos\n");
        return -1;
    }

    buff_size = uac_data_info.playback_buff_len;
    if (w_pos > buff_size) {
        printf("err: w_pos > buff_size\n");
        return -1;
    }

    if (w_pos == 0)
        uac_data_cycle++;

    uac_data_playback_pos_w = w_pos;
    w_pos_before = w_pos;

    // 在中断内获取uac数据
    unsigned int pos_w = uac_data_playback_pos_w;
    unsigned char *buff = (unsigned char *)uac_data_info.playback_buff_addr;

    if (pos_w < _CTX_SINGLE_SIZE) {
        uac_data_addr_r =  ((unsigned char *)buff) + _CTX_SINGLE_SIZE;
    } else {
        uac_data_addr_r =  ((unsigned char *)buff);
    }

    return 0;
}


#ifdef CONFIG_VSP_CF_CON_PLAY_OUT_DATA
static int _AudioPlayCallback(unsigned int read_addr, void *priv)
{
#ifdef CONFIG_VSP_CF_CON_PLAY_MODE_2
    if (s_uac_flag == 1) {
        unsigned long long start_us = get_time_us();
        play_ctx_index ++;
//        play_ctx_index = play_ctx_index >= _CTX_NUM_OF_CHANNEL ? (play_ctx_index - _CTX_NUM_OF_CHANNEL) : play_ctx_index;
        VSP_CONTEXT_HEADER *ctx_header = VspGetSRAMContextHeader();
        VSP_CONTEXT *ctx_buffer;
        unsigned int ctx_size;
        VspGetSRAMContext(play_ctx_index, &ctx_buffer, &ctx_size);
        short *rx_out = (unsigned int)(ctx_buffer->out_buffer + _CTX_SINGLE_NUM * (CONFIG_VSP_OUT_NUM - 1)) - (unsigned int)(ctx_header->ctx_buffer);
        AudioOutPlay(AUDIO_OUT_ROUTE_BUFFER, (const short *)rx_out, _CTX_SINGLE_SIZE);
        unsigned long long end_us = get_time_us();
        // printf("%d\n", end_us - start_us);
    }
#endif
    return 0;
}
#endif

int HookProcessInit(void)
{
    if (GpioEnableTrigger(BUTTON_VOLUME_UP_GPIO,   GPIO_TRIGGER_EDGE_FALLING, _ButtonGpioCallback, (void *)BUTTON_VOLUME_UP_GPIO)) {
        printf(LOG_TAG"GpioEnableTrigger Failed !\n");
        return -1;
    }

    if (GpioEnableTrigger(BUTTON_VOLUME_DOWN_GPIO, GPIO_TRIGGER_EDGE_FALLING, _ButtonGpioCallback, (void *)BUTTON_VOLUME_DOWN_GPIO)) {
        printf(LOG_TAG"GpioEnableTrigger Failed !\n");
        return -1;
    }

    if (GpioEnableTrigger(BUTTON_MIC_NUTE_GPIO, GPIO_TRIGGER_EDGE_FALLING, _ButtonGpioCallback, (void *)BUTTON_MIC_NUTE_GPIO)) {
        printf(LOG_TAG"GpioEnableTrigger Failed !\n");
        return -1;
    }

    for (int i = 0; i < sizeof(s_mic_gain); i++) {
        s_mic_gain[i] = AudioInGetMicChannelGain(i);
        printf("s_mic_gain[i] %d\n", s_mic_gain[i]);
    }

    for (int i = 0; i < sizeof(s_ref_gain); i++) {
        s_ref_gain[i] = AudioInGetRefChannelGain(i);
        printf("s_ref_gain[i] %d\n",s_ref_gain[i]);
    }

    // 用于获取uac下行数据
    static int init = 0;
    if (!init) {
        ucd_cbk.playback = uac_playback_cbk;
        uac_core_data_update_get_info(&uac_data_info);
        uac_core_data_update_callback_register(&ucd_cbk);
        init = 1;
    }

#ifdef CONFIG_VSP_CF_CON_PLAY_OUT_DATA
    AUDIO_OUT_BUFFER_CONFIG buffer_config;
    memset((void *)&buffer_config, 0, sizeof(AUDIO_OUT_BUFFER_CONFIG));

# if defined CONFIG_VSP_CF_CON_PLAY_MODE_2
    VSP_CONTEXT_HEADER *ctx_header = VspGetSRAMContextHeader();
    buffer_config.buffer_addr = (const short *)ctx_header->ctx_buffer;
    buffer_config.buffer_size = ctx_header->ctx_size * ctx_header->ctx_num;
# elif defined CONFIG_VSP_CF_CON_PLAY_MODE_1
    buffer_config.buffer_addr = (const short *)MCU_TO_DEV((unsigned int)s_out_buff);
    buffer_config.buffer_size = _OUT_SAMPLES * _S_COUNT * sizeof(short);
# endif

    buffer_config.channel_type = AUDIO_OUT_CHANNEL_MONO;
    buffer_config.sample_rate = AUDIO_OUT_SAMPLE_RATE_16000;
    buffer_config.play_callback = _AudioPlayCallback;

    AudioOutInit(NULL, &buffer_config);

    mdelay(10);

#ifdef CONFIG_BOARD_GX8008C_CONFERENCE_SYSTEM_2V
    AW88298_Initialize();   // 功放驱动初始化，需要在audio out初始化之后
#endif

    AudioOutSetVolume(AUDIO_OUT_ROUTE_BUFFER, 0);
#endif
    printf("pos [%d] %d/%d\n", uac_data_cycle, uac_data_playback_pos_w, uac_data_info.playback_buff_len);

    return 0;
}

int HookFillSpk(void)
{
    static unsigned char *prev_src_addr  = NULL;
    static int prev_dest_index = -1; // ctx index
    unsigned int cur_dest_index = s_plc_event_ctx_index + 2;
    if ((prev_src_addr != uac_data_addr_r) && (prev_dest_index != cur_dest_index)) { // 数据源已更新，且拷贝目标地址已更新
        prev_src_addr = uac_data_addr_r;
        prev_dest_index = cur_dest_index;

        VSP_CONTEXT_HEADER *context_header = VspGetSRAMContextHeader();
        short *current_spk_addr = context_header->spk_buffer + (cur_dest_index % _CTX_NUM_OF_CHANNEL) * _CTX_SINGLE_NUM;

        memcpy(DEV_TO_MCU(current_spk_addr), uac_data_addr_r, _CTX_SINGLE_SIZE);
    }
    return 0;
}

int HookProcessTick(void)
{
    HookFillSpk();

    return 0;
}

