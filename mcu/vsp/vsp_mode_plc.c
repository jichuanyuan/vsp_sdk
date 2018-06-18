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
#include <driver/spi_flash.h>
#include <driver/misc.h>
#include <driver/gpio.h>
#include <driver/irr.h>

#include <vsp_firmware.h>

#include "vsp_mode_boot_wav.h"

#include "vsp_led_player.h"
#include "vsp_mode.h"
#include "vsp_buffer.h"
#include "vsp_snpu.h"

#define LOG_TAG "[PLC]"

//=================================================================================================
typedef struct {
    unsigned char event;
    unsigned char led;
    unsigned char wav;
}PlcEventInfo;

static struct {
    PlcEventInfo event_info[10];
    void *wav0_addr;
    void *wav1_addr;
}s_PlcConfigInfo;


typedef enum {
    VSP_PLC_SUB_MODE_WAIT = 0,
    VSP_PLC_SUB_MODE_KWS_0 = 100, //
    VSP_PLC_SUB_MODE_KWS_1 = 101, //
    VSP_PLC_SUB_MODE_KWS_2 = 102, //
    VSP_PLC_SUB_MODE_KWS_3 = 103, //
    VSP_PLC_SUB_MODE_KWS_4 = 104, //
    VSP_PLC_SUB_MODE_KWS_5 = 105, //
    VSP_PLC_SUB_MODE_KWS_6 = 106, //
    VSP_PLC_SUB_MODE_KWS_7 = 107, //
    VSP_PLC_SUB_MODE_KWS_8 = 108, //
    VSP_PLC_SUB_MODE_KWS_9 = 109, //
} VSP_PLC_SUB_MODE;

typedef int (*VSP_PLC_SUB_MODE_PROC)(void);

typedef struct {
    VSP_PLC_SUB_MODE        sub_mode;
    VSP_PLC_SUB_MODE_PROC   proc;
} VSP_PLC_SUB_MODE_INFO;

static struct {
    unsigned char   kws_value;
    unsigned char   kws_enable;
    unsigned char   vad_value;
    unsigned char   vad_enable;
    unsigned int    led_state;            // 0: uninitialized; 1: initialized
    unsigned int    plc_state;            // 0: uninitialized; 1: initialized
    int             event;
    VSP_PLC_SUB_MODE    cur_mode;
    VSP_PLC_SUB_MODE    next_mode;
} s_plc_state = {0};

static unsigned int s_event_led_state = 50;

static int _EventProcLed(unsigned char color)
{
    switch (color) {
        case 0:{
            GpioSetDirection(14, GPIO_DIRECTION_OUTPUT);
            GpioSetLevel(14, GPIO_LEVEL_LOW);

            GpioSetDirection(33, GPIO_DIRECTION_OUTPUT);
            GpioSetLevel(33, GPIO_LEVEL_LOW);


            LedSetPixel(0, (LED_PIXEL)(0xff000000));
            LedFlush();
            break;
        }
        case 1:{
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

            LedSetPixel(0, (LED_PIXEL)(0xffffffff));
            LedFlush();
            break;
        }
        case 2:{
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
        case 3:{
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
    void *wav_addr = NULL;
    switch (wav_num) {
        case 0:{
            wav_addr = s_PlcConfigInfo.wav0_addr;
            break;
        }
        case 1:{
            wav_addr = s_PlcConfigInfo.wav1_addr;
            break;
        }
        default:
            break;
    }

    AudioOutInit(AUDIO_OUT_SAMPLE_RATE_22050, AUDIO_OUT_CHANNEL_MONO,\
                 (const short *)(((unsigned int)wav_addr) - 0x40000000 + 48) ,\
                 (30000 - 48) / 1024 * 1024);

    AudioOutPlayBuffer(0, ((30000 - 48) / 1024 * 1024));

    return 0;
}

static int _Event(unsigned int event)
{
    for (int i = 0; i < 10; i++) {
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

            if (context->vad != s_plc_state.vad_value) {
                    s_plc_state.vad_value = context->vad;
                    s_plc_state.vad_enable = 1;
            }

            if (context->kws) {
                s_plc_state.kws_value = context->kws;
                s_plc_state.event = s_plc_state.kws_value;
                printf("s_plc_state.kws_value = %d\n", s_plc_state.kws_value);
            }
        }
    }
    else if (request->header.type == VMT_DM_RUN_SNPU_TASK) {
        VspRunSnpuTask((VMB_DM_RUN_SNPU_TASK *)&request->run_snpu_task);
    }
    return 0;
}

//=================================================================================================


#define AUDIO_OUT_BUFFER_SIZE (3072 * 3)
static char s_audio_out_buffer[AUDIO_OUT_BUFFER_SIZE+256] __attribute__((aligned(8)));

#if defined(CONFIG_VSP_PLC_WORKS_ON_SRAM) || defined(CONFIG_VSP_PLC_WORKS_ON_DDR)
// Reuse audio out buffer as DMA buffer
// TODO: Let SPL Load DSP from flash to SRAM, and then Init DSP in SRAM (Need modify DspInit)
static int _PlcLoadDsp(void)
{
    ssize_t offset = CONFIG_VSP_PLC_LOAD_DSP_FROM;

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

static int _PlcLoadConfig(void){
    ssize_t offset = 0x40000;
    if (SpiFlashInit(s_audio_out_buffer, AUDIO_OUT_BUFFER_SIZE) != 0) {
        printf(LOG_TAG"Flash init error!\n");
        return -1;
    }

    printf("_PlcLoadWav\n");

    s_PlcConfigInfo.wav0_addr = DEV_TO_MCU(0x30000);
    s_PlcConfigInfo.wav1_addr = DEV_TO_MCU(0x60000);

    int ret = 0;
    ret = SpiFlashRead(offset, (unsigned char *)(s_PlcConfigInfo.event_info), 30);
    ret = SpiFlashRead(offset + 30, (unsigned char *)(s_PlcConfigInfo.wav0_addr), 30000);
    ret = SpiFlashRead(offset + 30030, (unsigned char *)(s_PlcConfigInfo.wav1_addr), 30000);

    return 0;
}


//=================================================================================================

static int _PlcAudioInRecordCallback(int frame_index, void *priv)
{
    // Delay a frame to make sure REF is fullfilled or algorithm may visit data across context
    if (frame_index > CONFIG_VSP_PLC_CONTEXT_OFFSET_BETWEEN_MIC_AND_REF) {
        VSP_CONTEXT *ctx_addr;
        unsigned int ctx_size;
        unsigned context_index = frame_index - (CONFIG_VSP_PLC_CONTEXT_OFFSET_BETWEEN_MIC_AND_REF + 1);
#ifdef CONFIG_VSP_PLC_WORKS_ON_SRAM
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

static int _PlcInitializeDspCallback(volatile VSP_MSG_DSP_MCU *response, void *priv)
{
    VSP_MSG_MCU_DSP *request = (VSP_MSG_MCU_DSP *)priv;
    if (response->header.magic == request->header.magic &&
        response->header.type == VMT_DM_HELLO_DONE &&
        response->header.param == 0 &&
        response->hello_done.message_version == VSP_MESSAGE_VERSION)
        return 0;
    return -1;
}

static int _PlcInitializeDsp(unsigned timeout_ms)
{
    VSP_CONTEXT *context_addr;
    unsigned int context_size;
#ifdef CONFIG_VSP_PLC_WORKS_ON_SRAM
    if (VspGetSRAMContext(0, &context_addr, &context_size))
        return -1;
#else
    if (VspGetDDRContext(0, &context_addr, &context_size))
        return -1;
#endif
    VSP_CONTEXT_HEADER *ctx_header_addr = DEV_TO_MCU(context_addr->ctx_header);
    ctx_header_addr->ref_offset_to_mic = CONFIG_VSP_PLC_CONTEXT_OFFSET_BETWEEN_MIC_AND_REF;

    VSP_MSG_MCU_DSP message;
    message.header.type = VMT_MD_HELLO;
    message.header.magic = get_time_ms();
    message.header.param = 0;
    message.header.size = sizeof(VMB_MD_HELLO) / sizeof(unsigned int);
    message.hello.message_version = VSP_MESSAGE_VERSION;
    message.hello.context_header_addr = context_addr->ctx_header;
    message.hello.context_header_size = sizeof(VSP_CONTEXT_HEADER);
    return DspSendVspMessage((unsigned int *)&message, message.header.size + 1,
                             _PlcInitializeDspCallback, &message, timeout_ms);
}

//-------------------------------------------------------------------------------------------------

static int _PlcCleanUpDspCallback(volatile VSP_MSG_DSP_MCU *response, void *priv)
{
    VSP_MSG_MCU_DSP *request = (VSP_MSG_MCU_DSP *)priv;
    if (response->header.magic == request->header.magic && response->header.type == VMT_DM_CLEANUP_DONE)
        return 0;
    return -1;
}

static int _PlcCleanUpDsp(unsigned timeout_ms)
{
    VSP_MSG_MCU_DSP message;
    message.header.type = VMT_MD_CLEANUP;
    message.header.magic = get_time_ms();
    message.header.param = 0;
    message.header.size = 0;
    return DspSendVspMessage((unsigned int *)&message, message.header.size + 1,
                             _PlcCleanUpDspCallback, &message, timeout_ms);
}

//=================================================================================================

static int _PlcModeInit(void)
{
    printf(LOG_TAG"Init PLC mode\n");
    unsigned int start = 0;
    start = get_time_ms();

    memset(&s_plc_state, 0, sizeof(s_plc_state));

#if defined(CONFIG_VSP_PLC_WORKS_ON_SRAM) || defined(CONFIG_VSP_PLC_WORKS_ON_DDR)
    // Load DSP from Flash
    if (_PlcLoadDsp()) {
        printf(LOG_TAG"LoadDSP Failed !\n");
        return -1;
    }

    // Initialize the Mic/Ref/Ctx Buffers
#ifdef CONFIG_VSP_PLC_WORKS_ON_SRAM
    VspInitSRAMBuffer();
#else
    CpuWakeup();
    mdelay(1000);
    VspInitStaticDDRBuffer(CONFIG_VSP_PLC_DDR_START_ADDR);
#endif

#endif

    // Start DSP
    mdelay(50); // wait LOAD_DSP to initialize
    if (_PlcInitializeDsp(50)) {
        printf(LOG_TAG"Failed to initialize DSP!\n");
        return -1;
    }
    DspSetVspCallback(_PlcDspCallback, NULL);

    // Start SNPU
    VspSnpuInit();

    // Start Audio In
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

    _PlcLoadConfig();

    s_plc_state.plc_state = 1;
    s_plc_state.event = -1;

    printf(LOG_TAG"Init PLC mode done with %d ms\n", get_time_ms() - start);
    return 0;
}

//-------------------------------------------------------------------------------------------------

static void _PlcModeDone(void)
{
    AudioInDone();
    SnpuDone();
    DspSetVspCallback(NULL, NULL);
     _PlcCleanUpDsp(50);
    memset(&s_plc_state, 0, sizeof(s_plc_state));
    printf(LOG_TAG"Exit PLC mode\n");
}

//-------------------------------------------------------------------------------------------------

static void _PlcModeTick(void)
{
    if (s_plc_state.plc_state && !s_plc_state.led_state) {
        LedInit();
        printf("LedInit()\n");
        s_plc_state.led_state = 1;
    }

    if (s_plc_state.event != -1) {
        _Event(s_plc_state.event);
        s_plc_state.event = -1;
    }

    if (!s_plc_state.plc_state && s_plc_state.led_state) {
        LedDone();
        s_plc_state.led_state = 0;
    }
}

//=================================================================================================

const VSP_MODE_INFO vsp_plc_mode_info = {
    .type = VSP_MODE_PLC,
    .init = _PlcModeInit,
    .done = _PlcModeDone,
    .proc = NULL,
    .tick = _PlcModeTick
};
