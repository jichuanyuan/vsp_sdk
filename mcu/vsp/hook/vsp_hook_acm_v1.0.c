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
#include <board_config.h>
#include <driver/i2c.h>
#include <driver/audio_out.h>
#include <driver/delay.h>
#include <driver/gpio.h>
#include <driver/clock.h>
#include <driver/uart.h>
#include <driver/usb_gadget.h>
#include <multi_button.h>

#include "vsp_hook.h"
#include "../vsp_buffer.h"
#include "../common/vsp_vpa.h"
#include "../common/uart_message_v2.h"
#include "../common/vsp_plc_event.h"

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
// Hook Event Process
static unsigned int s_mic_mute = 0;
static unsigned int s_counter = 0;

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

//=================================================================================================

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
            break;

        case UAC_DOWN_STREAM_ON:
            HOOK_DBG_LOG("on\n");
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

        default:
            break;
    }

    return 0;
}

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

    es8156_Initialize();

#ifdef ES8159_CTL_VOLUME
    AudioOutSetVolume(AUDIO_OUT_ROUTE_BUFFER, play_volume_map[current_gap - 1].volume_dB);
    printf("init gap = %d UAC volmue db = %d,ES8156 = %d\n",current_gap,play_volume_map[current_gap - 1].volume_dB, 0);
#endif

    return 0;
}

int HookProcessTick(void)
{
#ifdef CONFIG_ENABLE_RECORD_CHANNAL
    UartMessageAsyncTick(); // 串口录音
#endif

    if (s_counter >= 6) { // 每隔4个context的时间(40ms)，检测一次按键消息
        button_ticks();
        s_counter = 0;
    }

    return 0;
}

