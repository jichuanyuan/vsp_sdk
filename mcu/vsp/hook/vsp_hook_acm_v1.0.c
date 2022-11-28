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
#include "../vsp_buffer.h"
#include "../common/vsp_plc_event.h"
#include "vsp_hook.h"
#include <board_config.h>
#include <driver/i2c.h>
#include <driver/audio_out.h>
#include <driver/dsp.h>
#include <driver/delay.h>
#include <driver/gpio.h>
#include <driver/clock.h>
#include <driver/uart.h>
#include <driver/usb_gadget.h>
#include <driver/uac2_core.h>
#include "../common/uart_message_v2.h"
#include <multi_button.h>

#define LOG_TAG "[HOOK]"

//#define HOOK_DEBUG
#ifdef HOOK_DEBUG
#define HOOK_DBG_LOG(...)                printf( __VA_ARGS__ )
#else
#define HOOK_DBG_LOG(...)
#endif

#define BUTTON_VOLUME_UP_GPIO   (7)
#define BUTTON_VOLUME_DOWN_GPIO (9)
#define BUTTON_MIC_MUTE_GPIO    (8)

#define BOARD_LED_RED           (33)
#define BOARD_LED_GREEN         (32)

#ifdef CONFIG_ENABLE_RECORD_CHANNAL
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
#endif
//=================================================================================================


//==========================
// uac
static unsigned int uac_data_playback_pos_w;
struct uac_core_data_update_cbk ucd_cbk;
struct uac_core_data_update_info uac_data_info = {.version = 0xFF01,};
static int s_plc_event_ctx_index = 0;
//=================================================================================================
// Hook Event Process

#define _CTX_NUM_OF_CHANNEL (CONFIG_VSP_SRAM_FRAME_NUM_PER_CHANNEL / CONFIG_VSP_FRAME_NUM_PER_CONTEXT)
#define _CTX_SINGLE_SIZE (VSP_FRAME_SIZE * CONFIG_VSP_FRAME_NUM_PER_CONTEXT * sizeof(SAMPLE))  // 一个context周期单通道数据量
#define _CTX_SINGLE_NUM  (VSP_FRAME_SIZE * CONFIG_VSP_FRAME_NUM_PER_CONTEXT)                   // 一个context周期单通道样点数
#define _OUT_SAMPLES CONFIG_VSP_CF_CON_OUT_SAMPLES
#define _S_COUNT  CONFIG_VSP_CF_CON_OUT_BUF_COUNT

static unsigned char *uac_data_addr_r = NULL;
static unsigned char *uac_data_addr_r_cur = NULL;
static unsigned int s_uac_flag = 0;
static unsigned int s_uac_flag_prev = 0;
static unsigned int s_mic_mute = 0;
static unsigned int s_counter = 0;
static unsigned int s_play_flag = 0;

#define BUS_ID  0
#define ES8156_CHIP_ADR_BASE 0x08    //ES8156 I2C ADDRESS 8λ��ַ��0x20

// #define ES8159_CTL_VOLUME

#ifdef ES8159_CTL_VOLUME
typedef enum {
    UAC_CTL = 0,
    ES8159_CTL = 1,
}CTL_MODE;

typedef struct {
    unsigned char   gap;
    short   volume_dB;
    CTL_MODE        ctl_mod;
} PLAY_VOLUME;

static const PLAY_VOLUME play_volume_map[] = {
    {.gap = 1, .volume_dB = 0xBF - 14,  .ctl_mod = ES8159_CTL},
    {.gap = 2, .volume_dB = 0xBF - 8,   .ctl_mod = ES8159_CTL},
    {.gap = 3, .volume_dB = 0xBF - 4,   .ctl_mod = ES8159_CTL},
    {.gap = 4, .volume_dB = -18,        .ctl_mod = UAC_CTL},
    {.gap = 5, .volume_dB = -6,         .ctl_mod = UAC_CTL},
    {.gap = 6, .volume_dB = -4 ,        .ctl_mod = UAC_CTL},
    {.gap = 7, .volume_dB = 0,          .ctl_mod = UAC_CTL},
    {.gap = 8, .volume_dB = 0xBF + 4,   .ctl_mod = ES8159_CTL},
    {.gap = 9,  .volume_dB = 0xBF + 6,  .ctl_mod = ES8159_CTL},
    {.gap = 10, .volume_dB = 0xBF + 10, .ctl_mod = ES8159_CTL},
};

#define VOLUME_MAP_SIZE sizeof(play_volume_map) / sizeof(play_volume_map[0])
static unsigned int current_gap = 5;    // 当前音量等级
#endif

static int WriteReg(unsigned int chip_address, unsigned int reg_address, unsigned char tx_data)
{
    int ret = 0;
    ret = gx_i2c_tx(BUS_ID, chip_address, reg_address, &tx_data, 1);
    return ret;
}

void es8156_Initialize(void)
{
    WriteReg(ES8156_CHIP_ADR_BASE, 0x18,0x00);
    WriteReg(ES8156_CHIP_ADR_BASE, 0x20,0x2A);
    WriteReg(ES8156_CHIP_ADR_BASE, 0x21,0x16);
    WriteReg(ES8156_CHIP_ADR_BASE, 0x22,0x08);
    WriteReg(ES8156_CHIP_ADR_BASE, 0x23,0x8A);
    WriteReg(ES8156_CHIP_ADR_BASE, 0x0A,0x01);
    WriteReg(ES8156_CHIP_ADR_BASE, 0x0B,0x01);
    WriteReg(ES8156_CHIP_ADR_BASE, 0x14,0xBF);
    WriteReg(ES8156_CHIP_ADR_BASE, 0x01,0xA1);
    WriteReg(ES8156_CHIP_ADR_BASE, 0x09,0x02);
    WriteReg(ES8156_CHIP_ADR_BASE, 0x02,0x84);
    WriteReg(ES8156_CHIP_ADR_BASE, 0x0D,0x14);
    WriteReg(ES8156_CHIP_ADR_BASE, 0x08,0x3F);
    WriteReg(ES8156_CHIP_ADR_BASE, 0x00,0x02);
    WriteReg(ES8156_CHIP_ADR_BASE, 0x00,0x03);
    WriteReg(ES8156_CHIP_ADR_BASE, 0x25,0x20);

}

static void _MicMuteProcess(int mic_mute)
{
    if (mic_mute) {
        GpioSetLevel(BOARD_LED_GREEN, GPIO_LEVEL_LOW);
        AudioInSetMicEnable(0x00);
    } else {
        GpioSetLevel(BOARD_LED_GREEN, GPIO_LEVEL_HIGH);
        AudioInSetMicEnable(0xff);
    }
}

// UAC下行关闭的时候，清空spk buffer和uac缓冲buffer
static void Clean_Buff(void)
{
    VSP_CONTEXT_HEADER *context_header = VspGetSRAMContextHeader();
    short *spk_addr = context_header->spk_buffer;
    memset(DEV_TO_MCU(spk_addr), 0, _CTX_SINGLE_SIZE*_CTX_NUM_OF_CHANNEL);

    memset(uac_data_info.playback_buff_addr, 0, uac_data_info.playback_buff_len);
}

//=================================================================================================
#ifdef CONFIG_VSP_CF_CON_PLAY_MODE_2
static int play_ctx_index = 0; // Audio Out正在播放的context index
#endif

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
            s_play_flag = 0;

            Clean_Buff();
            break;

        case UAC_DOWN_STREAM_ON:
            HOOK_DBG_LOG("on\n");
            s_uac_flag = 1;
            s_play_flag = 1;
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
            s_plc_event_ctx_index = plc_event.ctx_index;

            if (s_play_flag == 1)
            {
                s_play_flag = 0;
                play_ctx_index = plc_event.ctx_index - 6; // 保证dsp和AudioPlay中间有几个context的缓冲,已避免播放过程出现的杂音问题

                VSP_CONTEXT *ctx_buffer;
                unsigned int ctx_size;
                VspGetSRAMContext(play_ctx_index, &ctx_buffer, &ctx_size);
                VSP_CONTEXT_HEADER *ctx_header = (VSP_CONTEXT_HEADER *)DEV_TO_MCU(ctx_buffer->ctx_header);
                short *rx_out = (short*)((unsigned int)(ctx_buffer->out_buffer + _CTX_SINGLE_NUM * (CONFIG_VSP_OUT_NUM - 1)) - (unsigned int)(ctx_header->ctx_buffer));
                AudioOutPlay(AUDIO_OUT_ROUTE_BUFFER, (const short *)rx_out, _CTX_SINGLE_SIZE);
            }

#ifdef CONFIG_ENABLE_RECORD_CHANNAL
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

            int numerator = 0 <= 0 ? 1 : 0;
            int denominator = 0 >= 0 ? 1 : -0;

            s_ntf_pcm_data.len = context_sample_num * sizeof(SAMPLE) * numerator / denominator;
            SAMPLE *send_addr_6 = (SAMPLE *)DEV_TO_MCU(ctx_buffer->out_buffer);
            s_ntf_pcm_data.body_addr = (unsigned char*)send_addr_6;
            UartMessageAsyncSend(&s_ntf_pcm_data);
#endif
            break;

        default:
            break;
    }

    return 0;
}

/*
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

    uac_data_playback_pos_w = w_pos;
    w_pos_before = w_pos;

    // 在中断内获取uac数据
    unsigned int pos_w = uac_data_playback_pos_w;
    unsigned char *buff = (unsigned char *)uac_data_info.playback_buff_addr;

    uac_data_addr_r_cur = ((unsigned char *)buff) + pos_w;
    if (pos_w < _CTX_SINGLE_SIZE) {
        uac_data_addr_r =  ((unsigned char *)buff) + _CTX_SINGLE_SIZE;
    } else {
        uac_data_addr_r =  ((unsigned char *)buff);
    }

    return 0;
}*/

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

    uac_data_playback_pos_w = w_pos;
    w_pos_before = w_pos;

    // 在中断内获取uac数据
    unsigned int pos_w = uac_data_playback_pos_w;
    unsigned char *buff = (unsigned char *)uac_data_info.playback_buff_addr;

    uac_data_addr_r_cur = ((unsigned char *)buff) + pos_w;

    int num = w_pos / _CTX_SINGLE_SIZE;
    if (num == 0)
    {
        uac_data_addr_r =  ((unsigned char *)buff) + _CTX_SINGLE_SIZE * (CONFIG_VSP_SRAM_CONTEXT_NUM - 1);
    }
    else
    {
        uac_data_addr_r =  ((unsigned char *)buff) + _CTX_SINGLE_SIZE * (num - 1);
    }

    /*
    原来HookFillSpk()是在mcu tickets内循环调用的，会进行uac->spk间的数据拷贝。
    同时，uac中断会触发，进行pc->uac的数据拷贝。那么这两者的拷贝数据动作会出现不同步的风险。
    比如uac->spk的拷贝过程中，出现pc->uac的拷贝动作。
    把HookFillSpk()放到uac_playback_cbk后调用，确保同步
    */
    HookFillSpk();

    return 0;
}

#ifdef CONFIG_VSP_CF_CON_PLAY_OUT_DATA
static int _AudioPlayCallback(unsigned int read_addr, void *priv)
{
#ifdef CONFIG_VSP_CF_CON_PLAY_MODE_2
    if (s_uac_flag == 1) {
        play_ctx_index ++;

        VSP_CONTEXT_HEADER *ctx_header = VspGetSRAMContextHeader();
        VSP_CONTEXT *ctx_buffer;
        unsigned int ctx_size;
        VspGetSRAMContext(play_ctx_index, &ctx_buffer, &ctx_size);
        short *rx_out = (short*)((unsigned int)(ctx_buffer->out_buffer + _CTX_SINGLE_NUM * (CONFIG_VSP_OUT_NUM - 1)) - (unsigned int)(ctx_header->ctx_buffer));
        AudioOutPlay(AUDIO_OUT_ROUTE_BUFFER, (const short *)rx_out, _CTX_SINGLE_SIZE);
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

#ifdef ES8159_CTL_VOLUME
static void UacHidSendVolumeDown(void)
{
    current_gap = (current_gap == 1) ? current_gap:current_gap - 1;
    printf("current gap = %d\n", current_gap);
    int p_index = current_gap - 1;

    if(play_volume_map[p_index].ctl_mod == ES8159_CTL) {
        AudioOutSetVolume(AUDIO_OUT_ROUTE_BUFFER, -18);
        printf("down ES8156 volume = %x\n",*(unsigned char *)&play_volume_map[p_index].volume_dB);
        WriteReg(ES8156_CHIP_ADR_BASE, 0x14, *(unsigned char *)&play_volume_map[p_index].volume_dB);
    } else if (play_volume_map[p_index].ctl_mod == UAC_CTL) {
        WriteReg(ES8156_CHIP_ADR_BASE, 0x14, 0xBF);
        printf("down UAC volume = %d\n",play_volume_map[p_index].volume_dB);
        AudioOutSetVolume(AUDIO_OUT_ROUTE_BUFFER, play_volume_map[p_index].volume_dB);
    }
}

static void UacHidSendVolumeUp(void)
{
    current_gap = (current_gap == 10) ? current_gap:current_gap + 1;
    printf("current gap = %d\n", current_gap);
    int p_index = current_gap - 1;

    if(play_volume_map[p_index].ctl_mod == ES8159_CTL) {
        AudioOutSetVolume(AUDIO_OUT_ROUTE_BUFFER, 0);
        printf("up ES8156 volume = %x\n",*(unsigned char *)&play_volume_map[p_index].volume_dB);
        WriteReg(ES8156_CHIP_ADR_BASE, 0x14, *(unsigned char *)&play_volume_map[p_index].volume_dB);
    } else if (play_volume_map[p_index].ctl_mod == UAC_CTL) {
        WriteReg(ES8156_CHIP_ADR_BASE, 0x14, 0xBF);
        printf(" up UAC volume = %d\n",play_volume_map[p_index].volume_dB);
        AudioOutSetVolume(AUDIO_OUT_ROUTE_BUFFER, play_volume_map[p_index].volume_dB);
    }
}
#else
static void UacHidSendVolumeDown(void)
{
    return;
 /*
    volume = (volume == -18) ? volume:volume - 2;
    printf("down volume = %d\n", volume);
    AudioOutSetVolume(AUDIO_OUT_ROUTE_BUFFER, volume);*/
}

static void UacHidSendVolumeUp(void)
{
    return;
/*
    volume = (volume == 0) ? volume : volume + 2;
    printf("up volume = %d\n", volume);
    AudioOutSetVolume(AUDIO_OUT_ROUTE_BUFFER, volume);*/
}

#endif

static void UacHidSendVolumeReset(void)
{
    return;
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

    GpioSetDirection(BUTTON_MIC_MUTE_GPIO, GPIO_DIRECTION_INPUT);
    button_init(&btn_mic_mute, _ReadButtonMicMuteGpio, 0);
    button_attach(&btn_mic_mute, PRESS_DOWN, _ButtonMicMuteCallback);
    button_start(&btn_mic_mute);
}
#endif

int HookProcessInit(void)
{
#ifdef CONFIG_ENABLE_RECORD_CHANNAL
    UartMessageAsyncDone();
    UART_MSG_INIT_CONFIG init_config = {
        .magic = MSG_HOST_MAGIC,
        .port = _SERIAL_PORT_,
        .baudrate = _BAUDRATE_,
        .reinit_flag = 1
    };
    UartMessageAsyncInit(&init_config);
#endif

#ifdef CONFIG_VSP_UAC_MODE_HID_PROTOCOL_TEAMS
    s_hid_handle = HidOpen();
    multi_button_init();
#endif

    GpioSetDirection(BOARD_LED_RED, GPIO_DIRECTION_OUTPUT);
    GpioSetDirection(BOARD_LED_GREEN, GPIO_DIRECTION_OUTPUT);
    GpioSetLevel(BOARD_LED_RED, GPIO_LEVEL_LOW);
    GpioSetLevel(BOARD_LED_GREEN, GPIO_LEVEL_LOW);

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
    buffer_config.buffer_size = ((ctx_header->ctx_size * ctx_header->ctx_num) / 1024) * 1024;
# elif defined CONFIG_VSP_CF_CON_PLAY_MODE_1
    buffer_config.buffer_addr = (const short *)MCU_TO_DEV((unsigned int)s_out_buff);
    buffer_config.buffer_size = _OUT_SAMPLES * _S_COUNT * sizeof(short);
# endif

    buffer_config.channel_type = AUDIO_OUT_CHANNEL_MONO;
    buffer_config.sample_rate = AUDIO_OUT_SAMPLE_RATE_16000;
    buffer_config.play_callback = _AudioPlayCallback;

    AudioOutInit(NULL, &buffer_config);

    mdelay(10);
#endif

    printf("pos %d/%d\n", uac_data_playback_pos_w, uac_data_info.playback_buff_len);

    es8156_Initialize();
    AudioOutSetVolume(AUDIO_OUT_ROUTE_BUFFER, 0);

#ifdef ES8159_CTL_VOLUME
    AudioOutSetVolume(AUDIO_OUT_ROUTE_BUFFER, play_volume_map[current_gap - 1].volume_dB);
    printf("init gap = %d UAC volmue db = %d,ES8156 = %d\n",current_gap,play_volume_map[current_gap - 1].volume_dB, 0);
#endif

    return 0;
}

int HookFillSpk(void)
{
    static unsigned char *prev_src_addr  = NULL;
    static int prev_dest_index = -1; // ctx index
    unsigned int cur_dest_index = s_plc_event_ctx_index + 6;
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
#ifdef CONFIG_ENABLE_RECORD_CHANNAL
    UartMessageAsyncTick(); // 串口录音
#endif

    //HookFillSpk(); // usb playback 音频拷贝到 context spk buffer内

    if (s_counter >= 6) { // 每隔4个context的时间(40ms)，检测一次按键消息
        button_ticks();
        s_counter = 0;
    }

    return 0;
}

