/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_mode_plc.c:
 */

#include <autoconf.h>

#include <stdio.h>
#include <string.h>
#include <base_addr.h>

#include <board_config.h>

#include <driver/audio_mic.h>
#include <driver/audio_ref.h>
#include <driver/audio_out.h>
#include <driver/cpu.h>
#include <driver/dsp.h>
#include <driver/delay.h>
#include <driver/udc.h>
#include <driver/udc_uac2.h>
#include <driver/vsp_uac_fifo_manager.h>
#include <driver/spi_flash.h>
#include <driver/misc.h>
#include <driver/gpio.h>
#include <driver/irr.h>
#include <driver/uac_core.h>

#include <vsp_firmware.h>

#include "vsp_led_player.h"
#include "vsp_mode.h"
#include "vsp_buffer.h"
#include "vsp_vpa.h"

#define LOG_TAG "[PLC]"

// Configuration Check
#ifdef CONFIG_VSP_PLC_WORKS_ON_SRAM

#if CONFIG_VSP_PLC_CONTEXT_OFFSET_BETWEEN_MIC_AND_REF > CONFIG_VSP_SRAM_FRAME_NUM_PER_CHANNEL / CONFIG_VSP_FRAME_NUM_PER_CONTEXT
#error "PLC Context Offset is great than Context Num"
#endif

#else

#if CONFIG_VSP_PLC_CONTEXT_OFFSET_BETWEEN_MIC_AND_REF > CONFIG_VSP_DDR_FRAME_NUM_PER_CHANNEL / CONFIG_VSP_FRAME_NUM_PER_CONTEXT
#error "PLC Context Offset is great than Context Num"
#endif

#endif

//=================================================================================================

typedef struct {
    unsigned char event;
    unsigned char led;
    unsigned char wav;
}PlcEventInfo;

static struct {
    PlcEventInfo event_info[CONFIG_VSP_PLC_CONFIG_SIZE / sizeof(PlcEventInfo)];
    void *wav_addr;
}s_PlcConfigInfo;

static struct {
    unsigned char   kws_value;
    unsigned char   kws_enable;
    unsigned char   vad_value;
    unsigned char   vad_enable;
    unsigned int    led_state;            // 0: uninitialized; 1: initialized
    unsigned int    plc_state;            // 0: uninitialized; 1: initialized
    int             event;
} s_plc_state = {0};

static unsigned int s_event_led_state = 30;

//=================================================================================================

typedef struct {
    unsigned char vad;
    unsigned char key;
} VSP_UAC_HID_VAD_TABLE;

typedef struct {
    unsigned char kws;
    unsigned char key;
} VSP_UAC_HID_KWS_TABLE;

typedef enum {
    VSP_UAC_SUB_MODE_STATE_IDLE         = 0x00,
    VSP_UAC_SUB_MODE_STATE_PLAY_N_REC_N = 1 << UAC2_CONNECT_STATE_BIT | 1 << UAC2_HID_STATE_BIT,
    VSP_UAC_SUB_MODE_STATE_PLAY_Y_REC_N = 1 << UAC2_CONNECT_STATE_BIT | 1 << UAC2_HID_STATE_BIT | 1 << UAC2_PLAYBACK_STATE_BIT,
    VSP_UAC_SUB_MODE_STATE_PLAY_N_REC_Y = 1 << UAC2_CONNECT_STATE_BIT | 1 << UAC2_HID_STATE_BIT | 1 << UAC2_RECORD_STATE_BIT,
    VSP_UAC_SUB_MODE_STATE_PLAY_Y_REC_Y = 1 << UAC2_CONNECT_STATE_BIT | 1 << UAC2_HID_STATE_BIT | 1 << UAC2_PLAYBACK_STATE_BIT | 1 << UAC2_RECORD_STATE_BIT,
    VSP_UAC_SUB_MODE_STATE_KWS_ENABLE   = 0x10,
    VSP_UAC_SUB_MODE_STATE_VAD          = 0x30,
} VSP_UAC_SUB_MODE_STATE;

typedef void (*VSP_UAC_SUB_MODE_PROC)(void);

typedef struct {
    VSP_UAC_SUB_MODE_STATE  state; // sub-mode in UAC MODE
    LED_PIXEL               pixel;
    VSP_UAC_SUB_MODE_PROC   proce;
} VSP_UAC_SUB_MODE_INFO;

//=================================================================================================

#define AUDIO_OUT_BUFFER_SIZE (3072 * 3)
static char s_audio_out_buffer[AUDIO_OUT_BUFFER_SIZE+256] __attribute__((aligned(8)));

static struct {
    unsigned int    audio_in_handle;
    unsigned int    audio_out_handle;
#ifdef CONFIG_VSP_PLC_MODE_ENABLE_SEND_HID
    int             hid_handle;
#endif
    int             gs_handle;
    char            hid_key[8];
    unsigned char   kws_value;
    unsigned char   kws_enable;
    unsigned char   vad_value;
    unsigned char   vad_enable;
    unsigned char   sub_mode_last_index;
    unsigned        reserved:2;
    unsigned int    led_state;            // 0: uninitialized; 1: initialized
    unsigned int    uac_state;            // 0: uninitialized; 1: initialized
    unsigned int    ctx_last_index;
} s_uac_state = {0};

static const VSP_UAC_HID_VAD_TABLE s_uac_hid_vad_table[] = {
    {  0, 0x14}, // vad == 0       -> 'q'
    {  1, 0x1A}, // vad == 1       -> 'w'
};

static const VSP_UAC_HID_KWS_TABLE s_uac_hid_kws_table[] = {
    {100, 0x04}, //      -> 'a'
    {101, 0x05}, //      -> 'b'
    {102, 0x06}, //      -> 'c'
    {103, 0x07}, //      -> 'd'
    {104, 0x08}, //      -> 'e'
    {105, 0x09}, //      -> 'f'
    {106, 0x0A}, //      -> 'g'
    {107, 0x0B}, //      -> 'h'
    {108, 0x0C}, //      -> 'i'
    {109, 0x0D}, //      -> 'j'
    {110, 0x0E}, //      -> 'k'
    {111, 0x0F}, //      -> 'l'
    {112, 0x10}, //      -> 'm'
};

static void _UacSubModeVadProce(void)
{
#ifdef CONFIG_VSP_PLC_MODE_ENABLE_SEND_HID
    // Send hid
    for (unsigned int i = 0; i < sizeof(s_uac_hid_vad_table) / sizeof(VSP_UAC_HID_VAD_TABLE); ++i) {
        if(s_uac_state.vad_value == s_uac_hid_vad_table[i].vad) {
            s_uac_state.hid_key[2] = s_uac_hid_vad_table[i].key;
            HidWrite(s_uac_state.hid_handle, s_uac_state.hid_key, 8);
            s_uac_state.hid_key[2] = 0x00;
            HidWrite(s_uac_state.hid_handle, s_uac_state.hid_key, 8);
            break;
        }
    }
#endif
    s_uac_state.vad_enable = 0;
}
static void _UacSubModeKwsProce(void)
{
    if (s_uac_state.kws_value) {
#ifdef CONFIG_VSP_UAC_MODE_ENABLE_IRR
        IrrSendCode(0x12, 0x34);
#endif

#ifdef CONFIG_VSP_PLC_MODE_ENABLE_SEND_HID
        // Send hid
        for (unsigned int i = 0; i < sizeof(s_uac_hid_kws_table) / sizeof(VSP_UAC_HID_KWS_TABLE); ++i) {
            if(s_uac_state.kws_value == s_uac_hid_kws_table[i].kws) {
                s_uac_state.hid_key[2] = s_uac_hid_kws_table[i].key;
                HidWrite(s_uac_state.hid_handle, s_uac_state.hid_key, 8);
                s_uac_state.hid_key[2] = 0x00;
                HidWrite(s_uac_state.hid_handle, s_uac_state.hid_key, 8);
                break;
            }
        }
#endif
        s_uac_state.kws_value = 0;
    }
}

static const VSP_UAC_SUB_MODE_INFO s_uac_sub_mode_list[] = {
    {VSP_UAC_SUB_MODE_STATE_IDLE        , .pixel.bits = {  0,   0,   0,   0}, NULL},                 // idle
    {VSP_UAC_SUB_MODE_STATE_PLAY_N_REC_N, .pixel.bits = {  0,   0, 255, 255}, NULL},                 // no_aplay and no_record    -> blue
    {VSP_UAC_SUB_MODE_STATE_PLAY_Y_REC_N, .pixel.bits = {  0, 255, 255, 255}, NULL},                 // aplay and no_record       -> cyan
    {VSP_UAC_SUB_MODE_STATE_PLAY_N_REC_Y, .pixel.bits = {255,   0, 255, 255}, NULL},                 // no_aplay and record       -> purple
    {VSP_UAC_SUB_MODE_STATE_PLAY_Y_REC_Y, .pixel.bits = {  0, 255,   0, 255}, NULL},                 // aplay and record          -> green
    {VSP_UAC_SUB_MODE_STATE_VAD         , .pixel.bits = {  0,   0,   0,   0}, _UacSubModeVadProce},  // vad                       -> NULL
    {VSP_UAC_SUB_MODE_STATE_KWS_ENABLE  , .pixel.bits = {255,   0,   0, 255}, _UacSubModeKwsProce},  // kws enable                -> red blink
};

//=================================================================================================
static int _PlcLoadConfig(void)
{
    printf("_PlcLoadConfig\n");
    ssize_t offset = CONFIG_VSP_PLC_LOAD_CONFIG_FROM;
    if (SpiFlashInit(s_audio_out_buffer, AUDIO_OUT_BUFFER_SIZE) != 0) {
        printf(LOG_TAG"Flash init error!\n");
        return -1;
    }

    int ret = 0;
    ret = SpiFlashRead(offset, (unsigned char *)(s_PlcConfigInfo.event_info), CONFIG_VSP_PLC_CONFIG_SIZE);
    return 0;
}

static int _PlcLoadWav(int index)
{
    ssize_t offset = CONFIG_VSP_PLC_LOAD_CONFIG_FROM;
    if (SpiFlashInit(s_audio_out_buffer, AUDIO_OUT_BUFFER_SIZE) != 0) {
        printf(LOG_TAG"Flash init error!\n");
        return -1;
    }
    s_PlcConfigInfo.wav_addr = DEV_TO_MCU(0x30000);

    int ret = 0;
    ret = SpiFlashRead(offset + CONFIG_VSP_PLC_CONFIG_SIZE + CONFIG_VSP_PLC_WAV_SIZE * index, (unsigned char *)(s_PlcConfigInfo.wav_addr), CONFIG_VSP_PLC_WAV_SIZE);

    return 0;
}

static int _EventProcLed(unsigned char color)
{
    switch (color) {
        case 0: {
            GpioSetDirection(14, GPIO_DIRECTION_OUTPUT);
            GpioSetLevel(14, GPIO_LEVEL_LOW);

            GpioSetDirection(33, GPIO_DIRECTION_OUTPUT);
            GpioSetLevel(33, GPIO_LEVEL_LOW);

            break;
        }
        case 1: {
            GpioSetDirection(14, GPIO_DIRECTION_OUTPUT);
            GpioSetLevel(14, GPIO_LEVEL_HIGH);

            GpioSetDirection(33, GPIO_DIRECTION_OUTPUT);
            GpioSetLevel(33, GPIO_LEVEL_HIGH);

            if (s_event_led_state < 10) {
                s_event_led_state = 10;
            } else if (s_event_led_state > 90) {
                s_event_led_state = 90;
            } else {
                GpioSetDirection(15, GPIO_DIRECTION_OUTPUT);
                GpioEnablePWM(15, 1000, 5);
            }

            break;
        }
        case 2: {
            GpioSetDirection(14, GPIO_DIRECTION_OUTPUT);
            GpioSetLevel(14, GPIO_LEVEL_HIGH);

            GpioSetDirection(33, GPIO_DIRECTION_OUTPUT);
            GpioSetLevel(33, GPIO_LEVEL_HIGH);

            GpioSetDirection(16, GPIO_DIRECTION_OUTPUT);
            GpioSetDirection(15, GPIO_DIRECTION_OUTPUT);

            if (s_event_led_state < 5) {
                s_event_led_state = 5;
            } else if (s_event_led_state > 100) {
                s_event_led_state = 100;
            } else {
                s_event_led_state += 5;
                GpioEnablePWM(16, 30000, s_event_led_state);
                GpioEnablePWM(15, 30000, s_event_led_state);
            }
            break;
        }
        case 3: {
            GpioSetDirection(14, GPIO_DIRECTION_OUTPUT);
            GpioSetLevel(14, GPIO_LEVEL_HIGH);

            GpioSetDirection(33, GPIO_DIRECTION_OUTPUT);
            GpioSetLevel(33, GPIO_LEVEL_HIGH);

            GpioSetDirection(16, GPIO_DIRECTION_OUTPUT);
            GpioSetDirection(15, GPIO_DIRECTION_OUTPUT);

            if (s_event_led_state < 5) {
                s_event_led_state = 5;
            } else if (s_event_led_state > 100) {
                s_event_led_state = 100;
            } else {
                s_event_led_state -= 5;
                GpioEnablePWM(16, 30000, s_event_led_state);
                GpioEnablePWM(15, 30000, s_event_led_state);
            }
            break;
        }
        default:
           break;
    }

    return 0;
}

static int _EventProcWav(unsigned char wav_num)
{
    _PlcLoadWav(wav_num);
    AUDIO_OUT_BUFFER_CONFIG buffer_config = {
        .sample_rate = AUDIO_OUT_SAMPLE_RATE_16000,
        .channel_type = AUDIO_OUT_CHANNEL_MONO,
        .buffer_addr = (const short *)(((unsigned int)s_PlcConfigInfo.wav_addr) - 0x40000000 + 48),
        .buffer_size = (CONFIG_VSP_PLC_WAV_SIZE - 48) / 1024 * 1024
    };
    AudioOutInit(NULL, &buffer_config);
    AudioOutSetVolume(AUDIO_OUT_ROUTE_BUFFER, 128);
    AudioOutPlay(AUDIO_OUT_ROUTE_BUFFER, 0, ((CONFIG_VSP_PLC_WAV_SIZE - 48) / 1024 * 1024));

    return 0;
}

static int _Event(unsigned int event)
{
    printf("kws_value = %d \n", event);
    for (int i = 0; i < CONFIG_VSP_PLC_CONFIG_SIZE / sizeof(PlcEventInfo); i++) {
        if (s_PlcConfigInfo.event_info[i].event == event) {
            _EventProcLed(s_PlcConfigInfo.event_info[i].led);
            _EventProcWav(s_PlcConfigInfo.event_info[i].wav);
            break;
        }
    }
    return 0;
}

//=================================================================================================

static int _PlcDspCallback(volatile VSP_MSG_DSP_MCU *request, void *priv)
{
    if (request->header.type == VMT_DM_PROCESS_DONE) {
        if (request->header.param == VSP_PROCESS_ACTIVE) {
            VSP_CONTEXT *context = DEV_TO_MCU(request->process_done.context_addr);
            short *out_buffer = DEV_TO_MCU(context->out_buffer);

#ifdef CONFIG_VSP_PLC_WORKS_ON_SRAM
            AudioBuffProduce(s_uac_state.audio_in_handle, out_buffer, VspGetSRAMMicBufferLength());
#else   // DDR + Linux
            AudioBuffProduce(s_uac_state.audio_in_handle, out_buffer, VspGetDDRMicBufferLength());
#ifdef CONFIG_VSP_PLC_WORKS_ON_LINUX
            // Send Context to CPU
            VSP_MSG_MCU_CPU message;
            message.header.type = VMT_MC_PROCESS_DONE;
            message.header.size = sizeof(VMB_MC_PROCESS_DONE) / sizeof(unsigned int);
            message.header.magic = request->header.magic;
            message.header.param = request->header.param;
            message.process_done.context_addr = request->process_done.context_addr;
            message.process_done.context_size = request->process_done.context_size;
            CpuPostVspMessage(&message.header.value, message.header.size + 1);
#endif
#endif

            if (context->vad != s_uac_state.vad_value) {
                if ((context->ctx_index - s_uac_state.ctx_last_index) > 2) {
                    s_uac_state.vad_value = context->vad;
                    s_uac_state.vad_enable = 1;
                    s_uac_state.ctx_last_index = context->ctx_index;
                }
            }

            if (s_uac_state.kws_enable)
                s_uac_state.kws_enable--;

            if (context->kws) {
                s_uac_state.kws_value = context->kws;
                s_uac_state.kws_enable = 5; // Control led blink duration of 5 * 30ms

                s_plc_state.kws_value = context->kws;
                s_plc_state.event = s_plc_state.kws_value;
            }

            if (context->vad != s_plc_state.vad_value) {
                    s_plc_state.vad_value = context->vad;
                    s_plc_state.vad_enable = 1;
            }
        }
    }
    return 0;
}

//=================================================================================================

static int _UacErrorNotifyCallback(void)
{
    return 0;
}

static int _UacConnectNotifyCallback(unsigned int state)
{
    return 0;
}

static const UAC2_DEVICE_DESCRIPTION _uac2_device_description = {
    .manufacturer_name = CONFIG_VSP_UAC_MANUFACTURER_NAME,
    .product_name = CONFIG_VSP_UAC_PRODUCT_NAME,
    .serial_number = CONFIG_VSP_UAC_SERIAL_NUMBER,
};

static UAC2_CALLBACKS s_uac2_callback = {
    .error_callback = _UacErrorNotifyCallback,
    .notify_callback = _UacConnectNotifyCallback,
};

//=================================================================================================

static int _PlcAudioInRecordCallback(int frame_index, void *priv)
{
    if (frame_index > CONFIG_VSP_PLC_CONTEXT_OFFSET_BETWEEN_MIC_AND_REF) {
        VSP_CONTEXT *ctx_addr;
        unsigned int ctx_size;
        unsigned context_index = frame_index - (CONFIG_VSP_PLC_CONTEXT_OFFSET_BETWEEN_MIC_AND_REF + 1);
#ifdef CONFIG_VSP_PLC_WORKS_ON_SRAM
        VspGetSRAMContext(context_index, &ctx_addr, &ctx_size);
#else
        VspGetDDRContext(context_index, &ctx_addr, &ctx_size);
#endif
        ctx_addr->mic_mask      = AudioInGetMicEnable();
        ctx_addr->ref_mask      = 0xFFFF;
        ctx_addr->frame_index   = context_index * CONFIG_VSP_FRAME_NUM_PER_CONTEXT;
        ctx_addr->ctx_index     = context_index;
        ctx_addr->vad           = 0;
        ctx_addr->kws           = 0;
        ctx_addr->gain_current  = AudioInGetMicGain();
        ctx_addr->gain_setting  = ctx_addr->gain_current;
        ctx_addr->direction     = -1;

        // Send a context to DSP
        VSP_MSG_MCU_DSP message;
        message.header.type = VMT_MD_PROCESS;
        message.header.param = VSP_PROCESS_ACTIVE;
        message.header.magic = context_index;
        message.header.size = sizeof(VMB_MD_PROCESS) / sizeof(unsigned int);
        message.process.context_addr = (void *)MCU_TO_DEV(ctx_addr);
        message.process.context_size = ctx_size;
        DspPostVspMessage((unsigned int *)&message, message.header.size + 1);
    }

    return 0;
}

//=================================================================================================

static int _PlcModeInit(VSP_MODE_TYPE prev_mode)
{
    printf(LOG_TAG"Init PLC mode\n");

    unsigned int start = get_time_ms();
    memset(&s_uac_state, 0, sizeof(s_uac_state));

#ifdef CONFIG_VSP_PLC_MODE_ENABLE_IRR
    IrrSendInit(CONFIG_BOARD_GPIO_IRR);
#endif

#if defined(CONFIG_VSP_PLC_WORKS_ON_SRAM) || defined(CONFIG_VSP_PLC_WORKS_ON_DDR)
    // Load VPA from Flash
    if (VspLoadVpaFromFlash(CONFIG_VSP_PLC_LOAD_DSP_FROM, s_audio_out_buffer, AUDIO_OUT_BUFFER_SIZE)) {
        printf(LOG_TAG"LoadDSP Failed !\n");
        return -1;
    }
#endif

#ifdef CONFIG_VSP_PLC_WORKS_ON_SRAM
    // Prepare Buffer for SRAM mode
    VspInitSRAMBuffer();
#endif
#ifdef CONFIG_VSP_PLC_WORKS_ON_DDR
    // Prepare Buffer for DDR without Linux mode
    CpuWakeup();
    mdelay(1000);
    VspSetStaticDDRBuffer(CONFIG_VSP_UAC_DDR_START_ADDR);
    VspInitDDRBuffer();
#endif
#ifdef CONFIG_VSP_PLC_WORKS_ON_LINUX
    VspInitDDRBuffer();
#endif

    // UAC Buffer Initialization
    // Audio Out -> UAC Input
#ifdef CONFIG_VSP_PLC_WORKS_ON_SRAM
    s_uac_state.audio_in_handle = AudioBuffMngrInit(VspGetSRAMOutPutAddr(), VspGetSRAMMicBufferLength(), 0, VspGetSRAMBufferLength());
#else
    s_uac_state.audio_in_handle = AudioBuffMngrInit(VspGetDDROutPutAddr(), VspGetDDRMicBufferLength(), 0, VspGetDDRBufferLength());
#endif

    s_uac2_callback.ain_buff_handle = s_uac_state.audio_in_handle;

    // Start UAC
    UAC2_CHANNEL_CONFIG vsp_to_uac2_channel_config;
    vsp_to_uac2_channel_config.channel_mask = (1 << CONFIG_VSP_OUT_NUM) - 1;
    vsp_to_uac2_channel_config.sample_rate = 16000;

    UAC2_CHANNEL_CONFIG uac2_to_ref_channel_config;
    uac2_to_ref_channel_config.channel_mask = UAC2_CHANNEL_STEREO;
    uac2_to_ref_channel_config.sample_rate = 48000;

    UdcInit();
    Uac2Init(&vsp_to_uac2_channel_config, &uac2_to_ref_channel_config,
             &_uac2_device_description, &s_uac2_callback,
             NULL);

#ifdef CONFIG_VSP_PLC_MODE_ENABLE_SEND_HID
    // Start HID
    s_uac_state.hid_handle = HidOpen();
#endif

    mdelay(50); // wait LOAD_DSP to initialize
#ifdef CONFIG_VSP_PLC_WORKS_ON_SRAM
    if (VspInitializeVpa(VspGetSRAMContextHeader(), _PlcDspCallback, NULL)) {
        printf(LOG_TAG"Failed to initialize VPA for SRAM!\n");
        return -1;
    }
#else
    if (VspInitializeVpa(VspGetDDRContextHeader(), _PlcDspCallback, NULL)) {
        printf(LOG_TAG"Failed to initialize VPA for DDR!\n");
        return -1;
    }
#endif

    // Start Audio In
    // Audio In should be put at the tail.
    AUDIO_IN_CONFIG audio_in_config;
#ifdef CONFIG_VSP_PLC_WORKS_ON_SRAM
    VspGetSRAMAudioInConfig(&audio_in_config);
#else
    VspGetDDRAudioInConfig(&audio_in_config);
#endif
    audio_in_config.record_callback = _PlcAudioInRecordCallback;

    if (AudioInInit(&audio_in_config, 0)) {
        printf(LOG_TAG"Failed to initialize the Audio In Device!\n");
        return -1;
    }

    s_uac_state.uac_state = 1;
    uac_core_init(s_audio_out_buffer);

    _PlcLoadConfig();
    s_plc_state.plc_state = 1;
    s_plc_state.event = -1;

    printf(LOG_TAG"Init PLC mode done with %d ms\n", get_time_ms() - start);
    return 0;
}

//-------------------------------------------------------------------------------------------------

static void _PlcModeDone(VSP_MODE_TYPE next_mode)
{
#ifdef CONFIG_VSP_PLC_MODE_ENABLE_SEND_HID
    HidClose(s_uac_state.hid_handle);
#endif

    Uac2Done();
    UdcDone();

    AudioInDone();

    AudioBuffMngrDone(s_uac_state.audio_in_handle);
    AudioBuffMngrDone(s_uac_state.audio_out_handle);

    VspCleanupVpa();

    memset(&s_uac_state, 0, sizeof(s_uac_state));
    printf(LOG_TAG"Exit PLC mode\n");
}

//=================================================================================================

static void _UacUpdateUI(void)
{
    unsigned int usb_current_state = 0;

    if (s_uac_state.vad_enable) {
        usb_current_state = VSP_UAC_SUB_MODE_STATE_VAD;
    }
    else if (s_uac_state.kws_enable) {
        usb_current_state = VSP_UAC_SUB_MODE_STATE_KWS_ENABLE;
    }
    else {
        usb_current_state = Uac2GetState();
    }

    int sub_mode_current_index = -1;

    for (unsigned int i = 0; i < sizeof(s_uac_sub_mode_list) / sizeof(VSP_UAC_SUB_MODE_INFO); ++i) {
        if(usb_current_state == s_uac_sub_mode_list[i].state) {
            sub_mode_current_index = i;
            break;
        }
    }

    if (sub_mode_current_index != -1) {
        // switch to current mode
        if (sub_mode_current_index != s_uac_state.sub_mode_last_index) {
            s_uac_state.sub_mode_last_index = sub_mode_current_index;
        }
    } else {
        // switch to sub-idle mode
        s_uac_state.sub_mode_last_index = 0;
    }

    LedSetPixel(0, s_uac_sub_mode_list[s_uac_state.sub_mode_last_index].pixel);
    LedFlush();

    if (s_uac_sub_mode_list[s_uac_state.sub_mode_last_index].proce)
        s_uac_sub_mode_list[s_uac_state.sub_mode_last_index].proce();
}

static void _PlcModeTick(void)
{

    if (s_uac_state.uac_state && !s_uac_state.led_state) {
        LedInit();
        s_uac_state.led_state = 1;
    }

    _UacUpdateUI();

    if (s_plc_state.event != -1) {
        _Event(s_plc_state.event);
        s_plc_state.event = -1;
    }


    if (!s_uac_state.uac_state && s_uac_state.led_state) {
        LedDone();
        s_uac_state.led_state = 0;
    }

    uac_core_task();
}

//=================================================================================================

const VSP_MODE_INFO vsp_plc_mode_info = {
    .type = VSP_MODE_PLC,
    .init = _PlcModeInit,
    .done = _PlcModeDone,
    .proc = NULL,
    .tick = _PlcModeTick
};
