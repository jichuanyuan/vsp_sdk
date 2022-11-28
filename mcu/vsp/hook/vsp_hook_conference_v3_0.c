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
#include <vsp_param.h>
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
#include <multi_button.h>

#include "../common/vsp_agc.h"
#include "../common/vsp_queue.h"

#define LOG_TAG "[HOOK]"
 #define HOOK_DEBUG
#ifdef HOOK_DEBUG
#define HOOK_DBG_LOG(...)                printf( __VA_ARGS__ )
#else
#define HOOK_DBG_LOG(...)
#endif


#ifdef CONFIG_BOARD_VENDOR_MERRY_USB_HEADSET
#define BUTTON_VOLUME_UP_GPIO   (7)
#define BUTTON_VOLUME_DOWN_GPIO (9)
#define BUTTON_MIC_MUTE_GPIO    (8)
#define BUTTON_PHONE_GPIO       (34)
#define LED_MUTE_GPIO           (33)
#elif (defined CONFIG_BOARD_GX8008C_CONFERENCE_SYSTEM_HORN)
#define BUTTON_VOLUME_UP_GPIO   (32)
#define BUTTON_VOLUME_DOWN_GPIO (14)
#define BUTTON_MIC_MUTE_GPIO    (4)

#define LED_HOOK_GPIO       (1)
#define LED_MUTE_GPIO       (2)
#define LED_TEAMS_GPIO      (3)
#else
#define BUTTON_VOLUME_UP_GPIO   (14)
#define BUTTON_VOLUME_DOWN_GPIO (32)
#define BUTTON_MIC_MUTE_GPIO    (4)
#define LED_HOOK_GPIO       (1)
#define LED_MUTE_GPIO       (2)
#define LED_TEAMS_GPIO      (3)
#endif
//==========================
// uac
static unsigned int uac_data_cycle;
static unsigned int uac_data_playback_pos_w;
struct uac_core_data_update_cbk ucd_cbk;

struct uac_core_data_update_info uac_data_info = {.version = 0xFF01,};

static int s_plc_event_ctx_index = 0;
//=================================================================================================
// Hook Event Process

#define _CTX_NUM_OF_CHANNEL (CONFIG_VSP_SRAM_FRAME_NUM_PER_CHANNEL / CONFIG_VSP_FRAME_NUM_PER_CONTEXT)
#define _CTX_SINGLE_SIZE (VSP_FRAME_SIZE * CONFIG_VSP_FRAME_NUM_PER_CONTEXT * sizeof(SAMPLE))  // 一个context周期单通道数据量
#define _CTX_SINGLE_NUM  (VSP_FRAME_SIZE * CONFIG_VSP_FRAME_NUM_PER_CONTEXT)                   // 一个context周期单通道样点数
#define _CHANNEL_SINGLE_SIZE (_CTX_NUM_OF_CHANNEL * _CTX_SINGLE_SIZE)                              // 一个通道的数据量
#define _CHANNEL_SINGLE_NUM (_CTX_NUM_OF_CHANNEL * _CTX_SINGLE_NUM)                              // 一个通道的数据量
#define _OUT_SAMPLES CONFIG_VSP_CF_CON_OUT_SAMPLES
#define _S_COUNT  CONFIG_VSP_CF_CON_OUT_BUF_COUNT
#if (CONFIG_VSP_UAC_MODE_PLAYBACK_CHANNEL_NUMBER == 2 && CONFIG_VSP_SPK_NUM == 2)
# define _SPK_CP_NUM (2)
#else
# define _SPK_CP_NUM (1)
#endif

static short s_out_buff[_OUT_SAMPLES * _S_COUNT] __attribute__((aligned(128)));
static int s_o_buff_w = 0; //s_out_buff 的写指针

static unsigned char *uac_data_addr_r = NULL;
static unsigned char *uac_data_addr_r_cur = NULL;
static unsigned int s_uac_flag = 0;
static unsigned int s_uac_flag_prev = 0;
static unsigned int s_mic_mute = 0;
static unsigned int s_counter = 0;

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

static void _MicMuteProcess(int mic_mute)
{
#ifdef CONFIG_BOARD_VENDOR_MERRY_USB_HEADSET
    if (mic_mute) {
        GpioSetLevel(LED_MUTE_GPIO, GPIO_LEVEL_LOW);
        AudioInSetMicEnable(0x00);
    } else {
        GpioSetLevel(LED_MUTE_GPIO, GPIO_LEVEL_HIGH);
        AudioInSetMicEnable(0xff);
    }
#else
#ifndef CONFIG_MCU_ENABLE_UART_PRINTF
    if (mic_mute) {
        GpioSetLevel(LED_MUTE_GPIO, GPIO_LEVEL_HIGH);
        AudioInSetMicEnable(0x00);
    } else {
        GpioSetLevel(LED_MUTE_GPIO, GPIO_LEVEL_LOW);
        AudioInSetMicEnable(0xff);
    }
#endif
#endif
}

//=================================================================================================
#ifdef CONFIG_VSP_CF_CON_PLAY_MODE_2
static int play_ctx_index = 0;
#endif
static int play_flag = 0;
int HookEventResponse(PLC_EVENT plc_event)
{
    unsigned int event_id = plc_event.event_id;

    switch(event_id) {
        case UAC_UP_STREAM_OFF:
            break;
        case UAC_DOWN_SET_VOLUME:
            HOOK_DBG_LOG("volume_map %d\n", plc_event.uac_volume);
            break;
        case UAC_DOWN_STREAM_OFF:
            HOOK_DBG_LOG("off\n");
            s_uac_flag = 0;
            play_flag = 0;
            break;
        case UAC_DOWN_STREAM_ON:
            HOOK_DBG_LOG("on\n");
            s_uac_flag = 1;
# ifdef CONFIG_VSP_CF_CON_PLAY_MODE_2
            if (s_plc_event_ctx_index) {
                play_ctx_index = s_plc_event_ctx_index;

                VSP_CONTEXT *ctx_buffer;
                unsigned int ctx_size;
                VspGetSRAMContext(play_ctx_index, &ctx_buffer, &ctx_size);
                VSP_CONTEXT_HEADER *ctx_header = (VSP_CONTEXT_HEADER *)DEV_TO_MCU(ctx_buffer->ctx_header);
                short *rx_out = (unsigned int)(ctx_buffer->out_buffer + _CTX_SINGLE_NUM * (CONFIG_VSP_OUT_NUM - 1)) - (unsigned int)(ctx_header->ctx_buffer);
//                *(((SAMPLE*)DEV_TO_MCU(ctx_buffer->out_buffer)) + _CTX_SINGLE_NUM * (CONFIG_VSP_OUT_NUM - 1)) = -30000;
//                *(((SAMPLE*)DEV_TO_MCU(ctx_buffer->out_buffer))) = -30000;
                AudioOutPlay(AUDIO_OUT_ROUTE_BUFFER, (const short *)rx_out, _CTX_SINGLE_SIZE);
            }
# endif
            break;
        case UAC_UP_STREAM_MUTE:
            if (s_mic_mute != plc_event.mic_mute) {
                s_mic_mute = plc_event.mic_mute;
                _MicMuteProcess(s_mic_mute);
            }
            HOOK_DBG_LOG("pc mic mute 0x%x\n", s_mic_mute);
            break;
        case DSP_PROCESS_DONE_EVENT_ID:
            s_counter++;
//            HOOK_DBG_LOG("D\n");
            s_plc_event_ctx_index = plc_event.ctx_index;
            break;
        default:
            break;
    }

    if (plc_event.event_id == DSP_PROCESS_DONE_EVENT_ID && uac_data_addr_r) {
        VSP_CONTEXT *ctx_buffer;
        unsigned int ctx_size;
        VspGetSRAMContext(s_plc_event_ctx_index, &ctx_buffer, &ctx_size);
        short *current_out_addr = (short *)DEV_TO_MCU(ctx_buffer->out_buffer);
        // VSP_CONTEXT_HEADER *ctx_header = (VSP_CONTEXT_HEADER *)DEV_TO_MCU(ctx_buffer->ctx_header);
        // short *current_mic_addr = (short *)DEV_TO_MCU(ctx_header->mic_buffer) + (s_plc_event_ctx_index % _CTX_NUM_OF_CHANNEL) * _CTX_SINGLE_NUM;

        if (s_uac_flag == 1) {
//            memcpy(&s_out_buff[s_o_buff_w], &current_out_addr[_CTX_SINGLE_NUM * (CONFIG_VSP_OUT_NUM - 1)], _CTX_SINGLE_SIZE); // RX out 在最后一路单独放了一份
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

static VSP_PARAM vsp_param;
static int uac_playback_cbk(unsigned int w_pos)
{
    static unsigned int w_pos_before;
    unsigned int buff_size;

    if (w_pos_before == w_pos) {
         HOOK_DBG_LOG("err: w_pos_before == w_pos\n");
        return -1;
    }

    buff_size = uac_data_info.playback_buff_len;
    if (w_pos > buff_size) {
         HOOK_DBG_LOG("err: w_pos > buff_size\n");
        return -1;
    }

    if (w_pos == 0)
        uac_data_cycle++;

    uac_data_playback_pos_w = w_pos;
    w_pos_before = w_pos;

    // 在中断内获取uac数据
    unsigned int pos_w = uac_data_playback_pos_w;
    unsigned char *buff = (unsigned char *)uac_data_info.playback_buff_addr;

    uac_data_addr_r_cur = ((unsigned char *)buff) + pos_w;

    if (pos_w < _CTX_SINGLE_SIZE * CONFIG_VSP_UAC_MODE_PLAYBACK_CHANNEL_NUMBER) {
        uac_data_addr_r =  ((unsigned char *)buff) + _CTX_SINGLE_SIZE * CONFIG_VSP_UAC_MODE_PLAYBACK_CHANNEL_NUMBER;
    } else {
        uac_data_addr_r =  ((unsigned char *)buff);
    }

    static unsigned char *prev_src_addr  = NULL;
    if (s_uac_flag || s_uac_flag_prev) {
        if (prev_src_addr != uac_data_addr_r || !s_uac_flag) { // 数据源已更新
            prev_src_addr = uac_data_addr_r;
            s_uac_flag_prev = 1;

            // Send a opt to DSP
            VSP_MSG_MCU_DSP message;
            message.header.type  = VMT_MD_SET_PARAM;
            message.header.param = 0;
            message.header.magic = 0;
            message.header.size  = sizeof(VMB_CM_SET_PARAM) / sizeof(unsigned int);
            message.set_param.param_addr = MCU_TO_DEV(&vsp_param);
            message.set_param.param_size = sizeof(VSP_PARAM);


            vsp_param.type = VSP_PARAM_TYPE_UAC_DOWN_STATE;
            vsp_param.param.uac_down_state.uac_d_r_addr = MCU_TO_DEV(uac_data_addr_r_cur);
            vsp_param.param.uac_down_state.uac_d_onoff = s_uac_flag;

            DspPostVspMessage((unsigned int *)&message, message.header.size + 1);
        }
        s_uac_flag_prev = s_uac_flag;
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
        //  HOOK_DBG_LOG("%d\n", end_us - start_us);
    }
#endif
    return 0;
}
#endif

#ifdef CONFIG_VSP_UAC_MODE_HID_PROTOCOL_TEAMS
static int s_hid_handle;
static struct Button btn_volume_down;
static struct Button btn_volume_up;
static struct Button btn_mic_mute;
static void UacHidSendVolumeDown(void)
{
    unsigned char hid_content[2] = {0};
    hid_content[0] = 0x01; // report id
    hid_content[1] = 0x02;
    HidWrite(s_hid_handle, hid_content, 2);
}

static void UacHidSendVolumeUp(void)
{
    unsigned char hid_content[2] = {0};
    hid_content[0] = 0x01; // report id
    hid_content[1] = 0x01;
    HidWrite(s_hid_handle, hid_content, 2);
}

static void UacHidSendVolumeReset(void)
{
    unsigned char hid_content[2] = {0};

    hid_content[0] = 0x01; // report id
    hid_content[1] = 0x00;
    HidWrite(s_hid_handle, hid_content, 2);
}

static void UacHidSendMuteMic(void)
{
    unsigned char hid_content[3] = {0};
    hid_content[0] = 0x05; // report id
    hid_content[1] = 0x02;
    hid_content[2] = 0x00;
    HidWrite(s_hid_handle, hid_content, 3);

    hid_content[0] = 0x05; // report id
    hid_content[1] = 0x00;
    hid_content[2] = 0x00;
    HidWrite(s_hid_handle, hid_content, 3);
}

static uint8_t _ReadVolumeDownGpio(void)
{
    return GpioGetLevel(BUTTON_VOLUME_DOWN_GPIO);
}

static uint8_t _ReadVolumeUpGpio(void)
{
    return GpioGetLevel(BUTTON_VOLUME_UP_GPIO);
}

static uint8_t _ReadButtonMicMuteGpio(void)
{
    return GpioGetLevel(BUTTON_MIC_MUTE_GPIO);
}

static void _ButtonMicMuteCallback(void* btn)
{
    s_mic_mute = !s_mic_mute;
    _MicMuteProcess(s_mic_mute);
    UacHidSendMuteMic();
    HOOK_DBG_LOG("## %s  0x%x\n", __func__, s_mic_mute);
}

static void _ButtonVolumeDownCallback(void* btn)
{
    UacHidSendVolumeDown();
    HOOK_DBG_LOG("## %s\n", __func__);
}

static void _ButtonVolumeUpCallback(void* btn)
{
    UacHidSendVolumeUp();
    HOOK_DBG_LOG("## %s\n", __func__);
}

static void _ButtonVolumeResetCallback(void* btn)
{
    UacHidSendVolumeReset();
    HOOK_DBG_LOG("## %s\n", __func__);
}

static void multi_button_init(void)
{
    GpioSetDirection(BUTTON_VOLUME_DOWN_GPIO, GPIO_DIRECTION_INPUT);
    button_init(&btn_volume_down, _ReadVolumeDownGpio, 0);
    button_attach(&btn_volume_down, PRESS_DOWN, _ButtonVolumeDownCallback);
    button_attach(&btn_volume_down, PRESS_UP, _ButtonVolumeResetCallback);
    button_start(&btn_volume_down);

    GpioSetDirection(BUTTON_VOLUME_UP_GPIO, GPIO_DIRECTION_INPUT);
    button_init(&btn_volume_up, _ReadVolumeUpGpio, 0);
    button_attach(&btn_volume_up, PRESS_DOWN, _ButtonVolumeUpCallback);
    button_attach(&btn_volume_up, PRESS_UP, _ButtonVolumeResetCallback);
    button_start(&btn_volume_up);

    GpioSetDirection(LED_MUTE_GPIO, GPIO_DIRECTION_OUTPUT);
    GpioSetLevel(LED_MUTE_GPIO, GPIO_LEVEL_LOW);
    GpioSetDirection(BUTTON_MIC_MUTE_GPIO, GPIO_DIRECTION_INPUT);
    button_init(&btn_mic_mute, _ReadButtonMicMuteGpio, 0);
    button_attach(&btn_mic_mute, PRESS_DOWN, _ButtonMicMuteCallback);
    button_start(&btn_mic_mute);
}
#endif

int HookProcessInit(void)
{
#ifdef CONFIG_VSP_UAC_MODE_HID_PROTOCOL_TEAMS
    s_hid_handle = HidOpen();
    multi_button_init();
#endif

    // 用于获取uac下行数据
    static int init = 0;
    if (!init) {
        ucd_cbk.playback = uac_playback_cbk;
        uac_core_data_update_get_info(&uac_data_info);
        uac_core_data_update_callback_register(&ucd_cbk);
        init = 1;

#if 1
    // Send a opt to DSP
    VSP_MSG_MCU_DSP message;
    VSP_PARAM vsp_param;
    message.header.type  = VMT_MD_SET_PARAM;
    message.header.param = 0;
    message.header.magic = 0;
    message.header.size  = sizeof(VMB_CM_SET_PARAM) / sizeof(unsigned int);
    message.set_param.param_addr = MCU_TO_DEV(&vsp_param);
    message.set_param.param_size = sizeof(VSP_PARAM);


    vsp_param.type = VSP_PARAM_TYPE_UAC_DOWN_CONFIG;
    vsp_param.param.uac_down_config.uac_d_buff_addr = MCU_TO_DEV(uac_data_info.playback_buff_addr);
    vsp_param.param.uac_down_config.uac_d_buff_size = uac_data_info.playback_buff_len;
//    vsp_param.param.uac_down_config.uac_d_buff_size = 233;
    vsp_param.param.uac_down_config.uac_d_channal = CONFIG_VSP_UAC_MODE_PLAYBACK_CHANNEL_NUMBER;

    DspPostVspMessage((unsigned int *)&message, message.header.size + 1);


    printf("0x%x\n", uac_data_info.playback_buff_addr);

#endif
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

# if ((defined CONFIG_BOARD_GX8008C_CONFERENCE_SYSTEM_2V) || (defined CONFIG_BOARD_GX8008C_CONFERENCE_SYSTEM_HORN))
    extern void AW88298_Initialize(void);
    AW88298_Initialize();   // 功放驱动初始化，需要在audio out初始化之后
# endif
#endif
    HOOK_DBG_LOG("pos [%d] %d/%d\n", uac_data_cycle, uac_data_playback_pos_w, uac_data_info.playback_buff_len);

    return 0;
}

int HookFillSpk(void)
{
    static unsigned char *prev_src_addr  = NULL;
    static int prev_dest_index = -1; // ctx index
    unsigned int cur_dest_index = s_plc_event_ctx_index + 3;
    static unsigned int uac_ctx_index = 0;

    VSP_CONTEXT_HEADER *context_header = VspGetSRAMContextHeader();
    short *current_spk_addr = context_header->spk_buffer + (cur_dest_index % _CTX_NUM_OF_CHANNEL) * _CTX_SINGLE_NUM;
    short *uac_spk_addr = context_header->spk_buffer + (uac_ctx_index % _CTX_NUM_OF_CHANNEL) * _CTX_SINGLE_NUM;
    if (s_uac_flag) {
        if (prev_src_addr != uac_data_addr_r) { // 数据源已更新
            if (s_uac_flag_prev == 0) { // 每次开始播放时同步ctx index
//                HOOK_DBG_LOG("rr %d %d\n", uac_ctx_index, cur_dest_index);
                uac_ctx_index = cur_dest_index;
                s_uac_flag_prev = 1;
            }
            if (uac_ctx_index - cur_dest_index > 1 || cur_dest_index - uac_ctx_index > 1) {
                HOOK_DBG_LOG("RR %d %d\n", uac_ctx_index, cur_dest_index);
            }
            prev_src_addr = uac_data_addr_r;
            ++uac_ctx_index;
            memcpy(DEV_TO_MCU(uac_spk_addr), uac_data_addr_r, _CTX_SINGLE_SIZE);
        }
    } else if (s_uac_flag_prev && (prev_dest_index != cur_dest_index)) { // UAC下行关闭
        uac_ctx_index = cur_dest_index;
        prev_dest_index = cur_dest_index;
        if (prev_src_addr != uac_data_addr_r) { // 残留数据量超过一个context周期
            prev_src_addr = uac_data_addr_r;
            memcpy(DEV_TO_MCU(current_spk_addr), uac_data_addr_r, _CTX_SINGLE_SIZE); // 正常拷入spk
        } else { // 残留数据量不足一个context周期
            s_uac_flag_prev = 0 ;
            unsigned char *buff = (unsigned char *)uac_data_info.playback_buff_addr;

            if (uac_data_addr_r ==  ((unsigned char *)buff) + _CTX_SINGLE_SIZE) { // 从UAC循环buffer中拷贝残留数据到spka
                int others_size = uac_data_addr_r_cur - (unsigned char *)buff;
                memcpy((unsigned char*)DEV_TO_MCU(current_spk_addr),(unsigned char *)buff, others_size);
                memset((unsigned char*)DEV_TO_MCU(current_spk_addr) + others_size, 0, _CTX_SINGLE_SIZE - others_size); // 不足一个context的部分填0
            } else if (uac_data_addr_r ==  (unsigned char *)buff) {
                int others_size = uac_data_addr_r_cur - ((unsigned char *)buff  + _CTX_SINGLE_SIZE);
                memcpy((unsigned char*)DEV_TO_MCU(current_spk_addr),(unsigned char *)buff  + _CTX_SINGLE_SIZE, others_size);
                memset((unsigned char*)DEV_TO_MCU(current_spk_addr) + others_size, 0, _CTX_SINGLE_SIZE - others_size); // 不足一个context的部分填0
            }
            memset((unsigned char *)uac_data_info.playback_buff_addr, 0,uac_data_info.playback_buff_len); // UAC循环buffer清零
        }
    } else if (s_uac_flag_prev == 0 && (prev_dest_index != cur_dest_index)) {
        uac_ctx_index = cur_dest_index;
        prev_dest_index = cur_dest_index;
        memset(DEV_TO_MCU(current_spk_addr), 0, _CTX_SINGLE_SIZE); // UAC无数据，对 spk 填 0
    }
    return 0;
}

int HookProcessTick(void)
{
//    HookFillSpk();
    if (s_counter == 5) {
        button_ticks();
        s_counter = 0;
    }
    return 0;
}

