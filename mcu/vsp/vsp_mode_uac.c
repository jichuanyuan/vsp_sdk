/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_mode_uac.c: VSP UAC mode implements a USB UAC/HID/UART device, which can:
 *      1) Receive REF signal from HOST with USB UAC device;
 *      2) Capture MIC signal from Audio In;
 *      3) Process MIC and REF signal with AEC, BF, KWS;
 *      4) Send KWS to HOST by USB HID device;
 *      5) Send OUT signal after AEC and BF to HOST by USB UAC device;
 *      6) Wakeup HOST by IRR sender or GPIO pulse;
 *      7) Drive the LED ring (optional), frames are sent through UART.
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

#include <vsp_firmware.h>

#include "vsp_led_player.h"
#include "vsp_mode.h"
#include "vsp_buffer.h"
#include "vsp_uac_core.h"
#include "vsp_snpu.h"

#define LOG_TAG "[UAC]"

// Configuration Check
#ifdef CONFIG_VSP_UAC_WORKS_ON_SRAM

#if CONFIG_VSP_UAC_CONTEXT_OFFSET_BETWEEN_MIC_AND_REF > CONFIG_VSP_SRAM_FRAME_NUM_PER_CHANNEL / CONFIG_VSP_FRAME_NUM_PER_CONTEXT
#error "UAC Context Offset is great than Context Num"
#endif

#else

#if CONFIG_VSP_UAC_CONTEXT_OFFSET_BETWEEN_MIC_AND_REF > CONFIG_VSP_DDR_FRAME_NUM_PER_CHANNEL / CONFIG_VSP_FRAME_NUM_PER_CONTEXT
#error "UAC Context Offset is great than Context Num"
#endif

#endif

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
    VSP_UAC_SUB_MODE_STATE_MUTE         = 0x20,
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
    int             hid_handle;
    int             gs_handle;
    char            hid_key[8];
    unsigned char   mute_enable;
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
    {100, 0x04}, // 你好小乐        -> 'a'
    {103, 0x05}, // 小宝开灯        -> 'b'
    {104, 0x06}, // 小宝关灯        -> 'c'
    {105, 0x07}, // 调亮一点        -> 'd'
    {106, 0x08}, // 调暗一点        -> 'e'
    {107, 0x09}, // 再亮一点        -> 'f'
    {108, 0x0A}, // 再暗一点        -> 'g'
    {109, 0x0B}, // 打开暖灯        -> 'h'
    {110, 0x0C}, // 打开白灯        -> 'i'
    {111, 0x0D}, // 最低亮度        -> 'j'
    {112, 0x0E}, // 最高亮度        -> 'k'
};

static void _UacSubModeVadProce(void)
{
    // Send hid
    for (int i = 0; i < sizeof(s_uac_hid_vad_table) / sizeof(VSP_UAC_HID_VAD_TABLE); ++i) {
        if(s_uac_state.vad_value == s_uac_hid_vad_table[i].vad) {
            s_uac_state.hid_key[2] = s_uac_hid_vad_table[i].key;
            HidWrite(s_uac_state.hid_handle, s_uac_state.hid_key, 8);

            s_uac_state.hid_key[2] = 0x00;
            HidWrite(s_uac_state.hid_handle, s_uac_state.hid_key, 8);
            break;
        }
    }

    s_uac_state.vad_enable = 0;
}

static void _UacSubModeKwsProce(void)
{
    if (s_uac_state.kws_value) {
#ifdef CONFIG_VSP_UAC_MODE_ENABLE_IRR
        IrrSendCode(0x12, 0x34);
#else
        // Send hid
        for (int i = 0; i < sizeof(s_uac_hid_kws_table) / sizeof(VSP_UAC_HID_KWS_TABLE); ++i) {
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
    {VSP_UAC_SUB_MODE_STATE_MUTE        , .pixel.bits = {255, 255,   0, 255}, NULL},                 // mute                      -> yellow
};

//=================================================================================================
// Mute Button

#ifdef CONFIG_VSP_UAC_MODE_ENABLE_MUTE_BTN

static int _UacMuteButtonCallback(unsigned int port, void *pdata)
{
    s_uac_state.mute_enable = !s_uac_state.mute_enable;
    return 0;
}

#endif

//=================================================================================================

static int _UacDspCallback(volatile VSP_MSG_DSP_MCU *request, void *priv)
{
    if (request->header.type == VMT_DM_PROCESS_DONE) {
        if (request->header.param == VSP_PROCESS_ACTIVE) {
            VSP_CONTEXT *context = DEV_TO_MCU(request->process_done.context_addr);
            short *out_buffer = DEV_TO_MCU(context->out_buffer);

            if (!s_uac_state.mute_enable) {
#ifdef CONFIG_VSP_UAC_WORKS_ON_SRAM
                AudioBuffProduce(s_uac_state.audio_in_handle, out_buffer, VspGetSRAMMicBufferLength());
#else   // DDR + Linux
                AudioBuffProduce(s_uac_state.audio_in_handle, out_buffer, VspGetDDRMicBufferLength());
#ifdef CONFIG_VSP_UAC_WORKS_ON_LINUX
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
            }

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
            }
        }
    }
    else if (request->header.type == VMT_DM_RUN_SNPU_TASK) {
        VspRunSnpuTask((VMB_DM_RUN_SNPU_TASK *)&request->run_snpu_task);
    }

    return 0;
}

//=================================================================================================

#if defined(CONFIG_VSP_UAC_WORKS_ON_SRAM) || defined(CONFIG_VSP_UAC_WORKS_ON_DDR)

// TODO: Let SPL Load DSP from flash to SRAM, and then Init DSP in SRAM (Need modify DspInit)
static int _UacLoadDsp(void)
{
    ssize_t offset = CONFIG_VSP_UAC_LOAD_DSP_FROM;

    if (SpiFlashInit(s_audio_out_buffer, AUDIO_OUT_BUFFER_SIZE) != 0) {
        printf(LOG_TAG"Flash init error!\n");
        return -1;
    }

    VSP_FIRMWARE_DSP_HEADER dsp_header;

	SpiFlashRead(offset, (unsigned char *)&dsp_header, sizeof(VSP_FIRMWARE_DSP_HEADER));

    printf(LOG_TAG" dsp_header.magic = %x\n", dsp_header.magic);
    printf(LOG_TAG" dsp_header.message_version = %x\n", dsp_header.message_version);
    printf(LOG_TAG" dsp_header.ptcm_size = %d\n", dsp_header.ptcm_size);
    printf(LOG_TAG" dsp_header.dtcm_size = %d\n", dsp_header.dtcm_size);
    printf(LOG_TAG" dsp_header.sram_size = %d\n", dsp_header.sram_size);
    printf(LOG_TAG" dsp_header.sram_base = %x\n", dsp_header.sram_base);

    if (dsp_header.message_version != VSP_MESSAGE_VERSION)
    {
        printf(LOG_TAG"The DSP firmware is not compatiale with us!\n");
        return -1;
    }

    DSP_CONFIG dsp_config;
    dsp_config.ptcm.addr = DEV_TO_MCU(0X80000);
    dsp_config.ptcm.size = dsp_header.ptcm_size;
    dsp_config.dtcm.addr = (void *)((unsigned int)dsp_config.ptcm.addr + dsp_header.ptcm_size);
    dsp_config.dtcm.size = dsp_header.dtcm_size;
    dsp_config.sram.addr = (void *)((unsigned int)dsp_config.dtcm.addr + dsp_header.dtcm_size);
    dsp_config.sram.size = dsp_header.sram_size;
    dsp_config.sram_base = (void *)dsp_header.sram_base;

	SpiFlashRead(offset + sizeof(VSP_FIRMWARE_DSP_HEADER), (unsigned char *)dsp_config.ptcm.addr, dsp_config.ptcm.size);
	SpiFlashRead(offset + sizeof(VSP_FIRMWARE_DSP_HEADER) + dsp_config.ptcm.size, (unsigned char *)dsp_config.dtcm.addr, dsp_config.dtcm.size);
	SpiFlashRead(offset + sizeof(VSP_FIRMWARE_DSP_HEADER) + dsp_config.ptcm.size + dsp_config.dtcm.size, (unsigned char *)dsp_config.sram.addr, dsp_config.sram.size);
	SpiFlashDone();

    DspInit(&dsp_config);

    return 0;
}

#endif

//=================================================================================================

static int _UacUsbAudioPlayCallback(unsigned int read_addr, unsigned int size)
{
    AudioOutPlayBuffer((short *)read_addr, size);
    return 0;
}

//-------------------------------------------------------------------------------------------------

static int _UacVolumeCtrlCallback(unsigned int volume, void *private_data)
{
    // 0 - 8192 => 0 - 128
    AudioOutSetVolume(volume / 64);
    return 0;
}

static int _UacMuteCtrlCallback(unsigned int mute, void *private_data)
{
    printf(LOG_TAG"_UacMuteCtrlCallback %d\n", mute);
    //s_uac_state.mute_enable = !s_uac_state.mute_enable; // switch to sub-mute mode

    AudioOutSetMute(mute);
    return 0;
}

static int _UacErrorNotifyCallback(void)
{
    return 0;
}

static int _UacConnectNotifyCallback(unsigned int state)
{
    return 0;
}

static unsigned int _UacGetSdcAddrCallback(void)
{
    return AudioOutGetSdcAddr();
}


static const UAC2_DEVICE_DESCRIPTION _uac2_device_description = {
    .manufacturer_name = CONFIG_VSP_UAC_MANUFACTURER_NAME,
    .product_name = CONFIG_VSP_UAC_PRODUCT_NAME,
    .serial_number = CONFIG_VSP_UAC_SERIAL_NUMBER,
};

static UAC2_CALLBACKS s_uac2_callback = {
    .audio_out_volume_callback = _UacVolumeCtrlCallback,
    .audio_out_mute_callback = _UacMuteCtrlCallback,
    .error_callback = _UacErrorNotifyCallback,
    .notify_callback = _UacConnectNotifyCallback,
    .audio_out_get_sdc_addr_callback = _UacGetSdcAddrCallback,
};

//=================================================================================================

static int _UacAudioInRecordCallback(int frame_index, void *priv)
{
    if (frame_index > CONFIG_VSP_UAC_CONTEXT_OFFSET_BETWEEN_MIC_AND_REF) {
        VSP_CONTEXT *ctx_addr;
        unsigned int ctx_size;
        unsigned context_index = frame_index - (CONFIG_VSP_UAC_CONTEXT_OFFSET_BETWEEN_MIC_AND_REF + 1);
#ifdef CONFIG_VSP_UAC_WORKS_ON_SRAM
        VspGetSRAMContext(context_index, &ctx_addr, &ctx_size);
#else
        VspGetDDRContext(context_index, &ctx_addr, &ctx_size);
#endif
        ctx_addr->frame_index = context_index * CONFIG_VSP_FRAME_NUM_PER_CONTEXT;
        ctx_addr->ctx_index = context_index;
        ctx_addr->mic_mask = AudioInGetMicEnable();
        ctx_addr->ref_mask = 0xFFFF;
        ctx_addr->direction = -1;
        ctx_addr->kws = 0;
        ctx_addr->vad = 0;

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

static int _UacInitializeDspCallback(volatile VSP_MSG_DSP_MCU *response, void *priv)
{
    VSP_MSG_MCU_DSP *request = (VSP_MSG_MCU_DSP *)priv;
    if (response->header.magic == request->header.magic &&
        response->header.type == VMT_DM_HELLO_DONE &&
        response->header.param == 0 &&
        response->hello_done.message_version == VSP_MESSAGE_VERSION)
        return 0;
    return -1;
}

static int _UacInitializeDsp(unsigned timeout_ms)
{
    VSP_CONTEXT *context_addr;
    unsigned int context_size;
#ifdef CONFIG_VSP_UAC_WORKS_ON_SRAM
    if (VspGetSRAMContext(0, &context_addr, &context_size))
        return -1;
#else
    if (VspGetDDRContext(0, &context_addr, &context_size))
        return -1;
#endif
    VSP_CONTEXT_HEADER *ctx_header_addr = DEV_TO_MCU(context_addr->ctx_header);
    ctx_header_addr->ref_offset_to_mic = CONFIG_VSP_UAC_CONTEXT_OFFSET_BETWEEN_MIC_AND_REF;

    VSP_MSG_MCU_DSP message;
    message.header.type = VMT_MD_HELLO;
    message.header.magic = get_time_ms();
    message.header.param = 0;
    message.header.size = sizeof(VMB_MD_HELLO) / sizeof(unsigned int);
    message.hello.message_version = VSP_MESSAGE_VERSION;
    message.hello.context_header_addr = context_addr->ctx_header;
    message.hello.context_header_size = sizeof(VSP_CONTEXT_HEADER);
    return DspSendVspMessage((unsigned int *)&message, message.header.size + 1,
                             _UacInitializeDspCallback, &message, timeout_ms);
}

//-------------------------------------------------------------------------------------------------

static int _UacCleanUpDspCallback(volatile VSP_MSG_DSP_MCU *response, void *priv)
{
    VSP_MSG_MCU_DSP *request = (VSP_MSG_MCU_DSP *)priv;
    if (response->header.magic == request->header.magic && response->header.type == VMT_DM_CLEANUP_DONE)
        return 0;
    return -1;
}

static int _UacCleanUpDsp(unsigned timeout_ms)
{
    VSP_MSG_MCU_DSP message;
    message.header.type = VMT_MD_CLEANUP;
    message.header.magic = get_time_ms();
    message.header.param = 0;
    message.header.size = 0;
    return DspSendVspMessage((unsigned int *)&message, message.header.size + 1,
                             _UacCleanUpDspCallback, &message, timeout_ms);
}

//=========================================================================================

static int _UacModeInit(void)
{
    printf(LOG_TAG"Init UAC mode\n");
    unsigned int start = 0;
    start = get_time_ms();

    memset(&s_uac_state, 0, sizeof(s_uac_state));

#ifdef CONFIG_VSP_UAC_MODE_ENABLE_IRR
    IrrSendInit(CONFIG_BOARD_GPIO_IRR);
#endif

#ifdef CONFIG_VSP_UAC_MODE_ENABLE_MUTE_BTN
    if (GpioEnableTrigger(CONFIG_BOARD_GPIO_MUTE_BTN, GPIO_TRIGGER_EDGE_FALLING, _UacMuteButtonCallback, NULL)) {
        printf(LOG_TAG"GpioEnableTrigger Failed !\n");
        return -1;
    }
#endif

#if defined(CONFIG_VSP_UAC_WORKS_ON_SRAM) || defined(CONFIG_VSP_UAC_WORKS_ON_DDR)
    // Load DSP from Flash
    if (_UacLoadDsp()) {
        printf(LOG_TAG"LoadDSP Failed !\n");
        return -1;
    }

    // Initialize the Mic/Ref/Ctx Buffers
#ifdef CONFIG_VSP_UAC_WORKS_ON_SRAM
    VspInitSRAMBuffer();
#else
    CpuWakeup();
    mdelay(1000);
    VspInitStaticDDRBuffer(CONFIG_VSP_UAC_DDR_START_ADDR);
#endif

#endif

    // UAC Buffer Initialization
    // Audio Play <- UAC Output, 2 Channels
    short *music_buffer = (short *)(s_audio_out_buffer - 0x40000000);

    s_uac_state.audio_out_handle = AudioBuffMngrInit(s_audio_out_buffer, AUDIO_OUT_BUFFER_SIZE, 1, 16);
    AudioBuffConsumerRegister(s_uac_state.audio_out_handle, (RD_CALLBACK)_UacUsbAudioPlayCallback);
    s_uac2_callback.aout_buff_handle = s_uac_state.audio_out_handle;
    AudioOutInit(AUDIO_OUT_SMAPLE_RATE_48000, AUDIO_OUT_CHANNEL_STEREO, music_buffer, AUDIO_OUT_BUFFER_SIZE);

    // Audio Out -> UAC Input
#ifdef CONFIG_VSP_UAC_WORKS_ON_SRAM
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

    // Start HID
    s_uac_state.hid_handle = HidOpen();

#ifdef CONFIG_VSP_UAC_MODE_ENABLE_LED_PLAYER
    s_uac_state.gs_handle = GsOpen();
#endif

    mdelay(50); // wait LOAD_DSP to initialize
    if (_UacInitializeDsp(50)) {
        printf(LOG_TAG"Failed to initialize DSP!\n");
        return -1;
    }

    // Install DSP Callback
    DspSetVspCallback(_UacDspCallback, NULL);

    // Start SNPU
    VspSnpuInit();

    // Start Audio In
    // Audio In should be put at the tail.
    AUDIO_IN_CONFIG audio_in_config;
#ifdef CONFIG_VSP_UAC_WORKS_ON_SRAM
    VspGetSRAMAudioInConfig(&audio_in_config);
#else
    VspGetDDRAudioInConfig(&audio_in_config);
#endif
    audio_in_config.record_callback = _UacAudioInRecordCallback;

    if (AudioInInit(&audio_in_config, 0)) {
        printf(LOG_TAG"Failed to initialize the Audio In Device!\n");
        return -1;
    }

#ifdef CONFIG_VSP_UAC_MODE_ENABLE_AGC
    AudioInAgcConfig(AUDIO_IN_AGC_CONFIG_STATE_ENABLE, NULL);
#endif

    s_uac_state.uac_state = 1;

	uac_core_init(s_audio_out_buffer);

    printf(LOG_TAG"Init UAC mode done with %d ms\n", get_time_ms() - start);
    return 0;
}

//-------------------------------------------------------------------------------------------------

static void _UacModeDone(void)
{
    HidClose(s_uac_state.hid_handle);
#ifdef CONFIG_VSP_UAC_MODE_ENABLE_LED_PLAYER
    GsClose(s_uac_state.gs_handle);
#endif
    Uac2Done();
    UdcDone();

    AudioInDone();

    AudioBuffMngrDone(s_uac_state.audio_in_handle);
    AudioBuffMngrDone(s_uac_state.audio_out_handle);

    VspSnpuDone();

    DspSetVspCallback(NULL, NULL);
     _UacCleanUpDsp(50);

#ifdef CONFIG_VSP_UAC_MODE_ENABLE_MUTE_BTN
    GpioDisableTrigger(CONFIG_BOARD_GPIO_MUTE_BTN);
#endif

    s_uac_state.mute_enable = 0;
    s_uac_state.vad_value= 0;
    s_uac_state.vad_enable= 0;
    s_uac_state.kws_value = 0;
    s_uac_state.kws_enable = 0;
    s_uac_state.sub_mode_last_index = 0;
    s_uac_state.ctx_last_index = 0;

    s_uac_state.uac_state = 0;
    printf(LOG_TAG"Exit UAC mode\n");
}

//-------------------------------------------------------------------------------------------------

#ifdef CONFIG_VSP_UAC_MODE_ENABLE_LED_PLAYER

static VSP_LED_QUEUE s_vsp_led_queue = {
    .version = VSP_LED_VERSION,
    .read = 0,
    .write = 0,
    .frame_num = CONFIG_VSP_LED_QUEUE_LENGTH,
    .pixel_num = CONFIG_VSP_LED_NUM
};

#define VSP_LED_FRAME_LENGTH (CONFIG_VSP_LED_NUM * sizeof(VSP_LED_PIXEL) + sizeof(VSP_LED_FRAME_HEADER))
static unsigned char s_vsp_led_frame[CONFIG_VSP_LED_QUEUE_LENGTH][VSP_LED_FRAME_LENGTH];

static int _UacGsFetchLedFrame(void)
{
    int read_cnt = VSP_LED_FRAME_LENGTH;
    char read_buf[VSP_LED_FRAME_LENGTH];

    read_cnt = GsRead(s_uac_state.gs_handle, read_buf, read_cnt);

    if (read_cnt == VSP_LED_FRAME_LENGTH && ((s_vsp_led_queue.write + 1) % s_vsp_led_queue.frame_num) != s_vsp_led_queue.read) {
        memcpy(s_vsp_led_frame + s_vsp_led_queue.write, read_buf, VSP_LED_FRAME_LENGTH);
        s_vsp_led_queue.write = (s_vsp_led_queue.write + 1) % s_vsp_led_queue.frame_num;
    }

    return 0;
}

static const VSP_LED_TASK s_uac_led_task = {
    .mode = VSP_LED_MODE_SLAVE,
};

#endif

//-------------------------------------------------------------------------------------------------

static void _UacUpdateUI(void)
{
    unsigned int usb_current_state = 0;

    if (s_uac_state.vad_enable) {
        usb_current_state = VSP_UAC_SUB_MODE_STATE_VAD;
    }
    else if (s_uac_state.kws_enable) {
        usb_current_state = VSP_UAC_SUB_MODE_STATE_KWS_ENABLE;
    }
    else if (s_uac_state.mute_enable) {
        usb_current_state = VSP_UAC_SUB_MODE_STATE_MUTE;
    }
    else {
        usb_current_state = Uac2GetState();
    }

    int sub_mode_current_index = -1;

    for (int i = 0; i < sizeof(s_uac_sub_mode_list) / sizeof(VSP_UAC_SUB_MODE_INFO); ++i) {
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

#ifdef CONFIG_VSP_UAC_MODE_ENABLE_LED_PLAYER
    _UacGsFetchLedFrame();
    VspLedFlush();
#else
    LedSetPixel(0, s_uac_sub_mode_list[s_uac_state.sub_mode_last_index].pixel);
    LedFlush();
#endif

    if (s_uac_sub_mode_list[s_uac_state.sub_mode_last_index].proce)
        s_uac_sub_mode_list[s_uac_state.sub_mode_last_index].proce();
}

static void _UacModeTick(void)
{
    if (s_uac_state.uac_state && !s_uac_state.led_state) {
#ifdef CONFIG_VSP_UAC_MODE_ENABLE_LED_PLAYER
        VspLedSetCpuQueue(&s_vsp_led_queue, (void *)s_vsp_led_frame);
        VspLedPlay(&s_uac_led_task);
#else
        LedInit();
#endif
        s_uac_state.led_state = 1;
    }

    _UacUpdateUI();

    if (!s_uac_state.uac_state && s_uac_state.led_state) {
#ifdef CONFIG_VSP_UAC_MODE_ENABLE_LED_PLAYER
        VspLedStop();
#else
        LedDone();
#endif
        s_uac_state.led_state = 0;
    }

	uac_core_task();
}

//=================================================================================================


const VSP_MODE_INFO vsp_uac_mode_info = {
    .type = VSP_MODE_UAC,
    .init = _UacModeInit,
    .done = _UacModeDone,
    .proc = NULL,
    .tick = _UacModeTick,
};

