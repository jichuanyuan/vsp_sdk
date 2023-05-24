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

#include <driver/misc.h>
#include <driver/irr.h>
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
#include <driver/usb_gadget.h>

#include <multi_button.h>

#include "../vsp_buffer.h"
#include "../common/vsp_vpa.h"
#include "../common/vsp_plc_event.h"
#include "vsp_hook.h"

#define LOG_TAG "[HOOK]"
// #define HOOK_DEBUG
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
#elif (defined CONFIG_BOARD_GX8008C_MICROSOFT_MONO_USB_MICROPHONE_1V)
#define BUTTON_VOLUME_UP_GPIO   (3)
#define BUTTON_VOLUME_DOWN_GPIO (2)
#define BUTTON_MIC_MUTE_GPIO    (1)

#define LED_HOOK_GPIO       (32)
#define LED_MUTE_GPIO       (33)
#define LED_TEAMS_GPIO      (32)
#else
#define BUTTON_VOLUME_UP_GPIO   (14)
#define BUTTON_VOLUME_DOWN_GPIO (32)
#define BUTTON_MIC_MUTE_GPIO    (4)
#define LED_HOOK_GPIO       (1)
#define LED_MUTE_GPIO       (2)
#define LED_TEAMS_GPIO      (3)
#endif

//=================================================================================================
// Hook Event Process
static unsigned int s_mic_mute = 0;
static unsigned int s_counter = 0;

static void _MicMuteProcess(int mic_mute)
{
#if (defined CONFIG_BOARD_VENDOR_MERRY_USB_HEADSET) || (defined CONFIG_BOARD_GX8008C_MICROSOFT_MONO_USB_MICROPHONE_1V)
    HOOK_DBG_LOG("## %s  0x%x\n", __func__, mic_mute);
    if (mic_mute) {
        GpioSetLevel(LED_MUTE_GPIO, GPIO_LEVEL_LOW);
        AudioInSetMicEnable(0x00);
    } else {
        GpioSetLevel(LED_MUTE_GPIO, GPIO_LEVEL_HIGH);
        AudioInSetMicEnable(0xff);
    }
#else
# ifndef CONFIG_MCU_ENABLE_UART_PRINTF
    if (mic_mute) {
        GpioSetLevel(LED_MUTE_GPIO, GPIO_LEVEL_HIGH);
        AudioInSetMicEnable(0x00);
    } else {
        GpioSetLevel(LED_MUTE_GPIO, GPIO_LEVEL_LOW);
        AudioInSetMicEnable(0xff);
    }
# endif
#endif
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
            break;
        case UAC_DOWN_STREAM_ON:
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
            break;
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
#if (defined CONFIG_BOARD_VENDOR_MERRY_USB_HEADSET) || (defined CONFIG_BOARD_GX8008C_MICROSOFT_MONO_USB_MICROPHONE_1V)
    GpioSetLevel(LED_MUTE_GPIO, GPIO_LEVEL_HIGH);
#else
    GpioSetLevel(LED_MUTE_GPIO, GPIO_LEVEL_LOW);
#endif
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

#if ((defined CONFIG_BOARD_GX8008C_CONFERENCE_SYSTEM_2V) || (defined CONFIG_BOARD_GX8008C_CONFERENCE_SYSTEM_HORN) || (defined CONFIG_BOARD_GX8008_CONFERENCE_SYSTEM_DS_V122))
    extern void AW88298_Initialize(void);
    AW88298_Initialize();   // 功放驱动初始化，需要在audio out初始化之后
#endif
    return 0;
}

int HookProcessTick(void)
{
    if (s_counter == 5) {
        button_ticks();
        s_counter = 0;
    }
    return 0;
}

