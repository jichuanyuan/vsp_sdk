/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_mode_codec.c: VSP CODEC mode, as its name, the mode play an act as an Audio Codec Chip,
 *  in the mode:
 *      # We receive audio data from HOST through IIS then play out through DAC,
 *          and send processed audio data to HOST via IIS,
 *          and send VAD/KWS signal to HOST via UART and DAC
 *      # As an alternative, we also support receiving audio from ADC, but needn't playback.
 *
 */

#include <autoconf.h>

#include <stdio.h>
#include <string.h>
#include <base_addr.h>

#include <driver/audio_mic.h>
#include <driver/audio_ref.h>
#include <driver/audio_out.h>
#include <driver/cpu.h>
#include <driver/dsp.h>
#include <driver/delay.h>
#include <driver/spi_flash.h>
#include <driver/uart.h>

#include <vsp_firmware.h>

#include "vsp_led_player.h"
#include "vsp_mode.h"
#include "vsp_buffer.h"
#include "vsp_snpu.h"

//#define test

#ifdef test
#define CODEC_PRINTF printf
#else
#define CODEC_PRINTF(x...) while(0)
#endif

#define uart_printf printf

#define LOG_TAG "[CODEC]"

//=================================================================================================

#define DVAD_TIMEOUT_COUNT      (CONFIG_VSP_VAD_TIMEOUT)

typedef enum {
    VSP_CODEC_STATE_AVAD,     // Process Audio for VAD signal
    VSP_CODEC_STATE_DVAD,     // Process Audio for KWS signal
} VSP_CODEC_STATE;

//=================================================================================================

static int _CodecAudioInRecordCallback(int frame_index, void *priv)
{
    // Delay a frame to make sure REF is fullfilled or algorithm may visit data across context
    if (frame_index > 0) {
        VSP_CONTEXT *ctx_addr;
        unsigned int ctx_size;
        unsigned context_index = frame_index - 1;
        VspGetSRAMContext(context_index, &ctx_addr, &ctx_size);
        ctx_addr->frame_index = context_index * CONFIG_VSP_FRAME_NUM_PER_CONTEXT;
        ctx_addr->ctx_index = context_index;
        ctx_addr->mic_mask = AudioInGetMicEnable();
        ctx_addr->ref_mask = 0xFFFF;
        ctx_addr->direction = -1;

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

static int _CodecAudioInAvadCallback(uint8_t state, void *priv)
{
    return 0;
}

//-------------------------------------------------------------------------------------------------

static int _CodecDspCallback(volatile VSP_MSG_DSP_MCU *request, void *priv)
{
    CODEC_PRINTF("_CodecDspCallback\n");
    if (request->header.type == VMT_DM_PROCESS_DONE) {
        // For DSP KWS or other case, only post the context to CPU.
        if (request->header.param == VSP_PROCESS_ACTIVE) {

            VSP_CONTEXT *context = (VSP_CONTEXT *)DEV_TO_MCU(request->process_done.context_addr);

            if (context->vad) {
                uart_printf("context->vad = %d\n", context->vad);
            }

            if (context->kws) {
                uart_printf("context->kws = %d\n", context->kws);
            }

            if (context->ctx_index < 3)
                return 0;

            VSP_CONTEXT *ctx_addr1;
            unsigned int ctx_size1;
            unsigned context_index1 = context->ctx_index - 3;
            VspGetSRAMContext(context_index1, &ctx_addr1, &ctx_size1);

            VSP_CONTEXT_HEADER *ctx_header  = (VSP_CONTEXT_HEADER *)DEV_TO_MCU(ctx_addr1->ctx_header);

            VSP_CONTEXT *ctx0_addr;
            unsigned int ctx0_size;
            VspGetSRAMContext(0, &ctx0_addr, &ctx0_size);

            AudioOutPlayBuffer((void *)((unsigned int)DEV_TO_MCU(ctx_addr1->out_buffer) - (unsigned int)ctx0_addr), ctx_header->out_buffer_size / 8 * 8);
         }
    }
    else if (request->header.type == VMT_DM_RUN_SNPU_TASK) {
        VspRunSnpuTask((VMB_DM_RUN_SNPU_TASK *)&request->run_snpu_task);
    }

    return 0;
}

//=================================================================================================

static int _CodecModeProcSetParam(volatile VSP_MSG_CPU_MCU *request)
{
    // Send a opt to DSP
    VSP_MSG_MCU_DSP message;
    message.header.type  = VMT_MD_SET_PARAM;
    message.header.param = request->header.param;
    message.header.magic = request->header.magic;
    message.header.size  = sizeof(VMB_CM_SET_PARAM) / sizeof(unsigned int);
    message.set_param.param_addr = request->set_param.param_addr;
    message.set_param.param_size = request->set_param.param_size;

    DspPostVspMessage((unsigned int *)&message, message.header.size + 1);

    return 0;
}

//-------------------------------------------------------------------------------------------------

static int _CodecLEDFrameDone(unsigned int index, void *priv_data)
{
    VSP_MSG_MCU_CPU message;
    message.header.type = VMT_MC_SYNC_LED_QUEUE;
    message.header.size = 0;
    CpuPostVspMessage(&message.header.value, message.header.size + 1);
    return 0;
}

static const VSP_LED_TASK s_codec_led_task = {
    .mode = VSP_LED_MODE_SLAVE,
    .frame_done = _CodecLEDFrameDone,
};

//=================================================================================================

static int _CodecInitializeDspCallback(volatile VSP_MSG_DSP_MCU *response, void *priv)
{
    VSP_MSG_MCU_DSP *request = (VSP_MSG_MCU_DSP *)priv;
    if (response->header.magic == request->header.magic &&
        response->header.type == VMT_DM_HELLO_DONE &&
        response->header.param == 0 &&
        response->hello_done.message_version == VSP_MESSAGE_VERSION)
        return 0;
    return -1;
}


// Reuse audio out buffer as DMA buffer
#define AUDIO_OUT_BUFFER_SIZE 3072 * 3
    static char s_audio_out_buffer[AUDIO_OUT_BUFFER_SIZE] __attribute__((aligned(8)));
    static char *s_dma_buffer = s_audio_out_buffer;
#define DMA_BUFFER_SIZE AUDIO_OUT_BUFFER_SIZE

    // TODO: Let SPL Load DSP from flash to SRAM, and then Init DSP in SRAM (Need modify DspInit)
static int _CodecLoadDsp(void)
{
    ssize_t offset = CONFIG_VSP_CODEC_LOAD_DSP_FROM;

    if (SpiFlashInit(s_dma_buffer, DMA_BUFFER_SIZE) != 0) {
        CODEC_PRINTF(LOG_TAG"Flash init error!\n");
        return -1;
    }

    VSP_FIRMWARE_DSP_HEADER dsp_header;
    SpiFlashRead(offset, (unsigned char *)&dsp_header, sizeof(VSP_FIRMWARE_DSP_HEADER));

    CODEC_PRINTF(LOG_TAG" dsp_header.magic = %x\n", dsp_header.magic);
    CODEC_PRINTF(LOG_TAG" dsp_header.message_version = %x\n", dsp_header.message_version);
    CODEC_PRINTF(LOG_TAG" dsp_header.ptcm_size = %d\n", dsp_header.ptcm_size);
    CODEC_PRINTF(LOG_TAG" dsp_header.dtcm_size = %d\n", dsp_header.dtcm_size);
    CODEC_PRINTF(LOG_TAG" dsp_header.sram_size = %d\n", dsp_header.sram_size);
    CODEC_PRINTF(LOG_TAG" dsp_header.sram_base = %x\n", dsp_header.sram_base);

    if (dsp_header.message_version != VSP_MESSAGE_VERSION)
    {
        CODEC_PRINTF(LOG_TAG"The DSP firmware is not compatiale with us!\n");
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

    SpiFlashRead(offset + sizeof(VSP_FIRMWARE_DSP_HEADER), dsp_config.ptcm.addr, dsp_config.ptcm.size);
    SpiFlashRead(offset + sizeof(VSP_FIRMWARE_DSP_HEADER) + dsp_config.ptcm.size, dsp_config.dtcm.addr, dsp_config.dtcm.size);
    SpiFlashRead(offset + sizeof(VSP_FIRMWARE_DSP_HEADER) + dsp_config.ptcm.size + dsp_config.dtcm.size, dsp_config.sram.addr, dsp_config.sram.size);

    DspInit(&dsp_config);

    return 0;
}

static int _CodecInitializeDsp(unsigned timeout_ms)
{
    VSP_CONTEXT *context_addr;
    unsigned int context_size;
    if (VspGetSRAMContext(0, &context_addr, &context_size))
        return -1;

    VSP_CONTEXT_HEADER *ctx_header_addr = DEV_TO_MCU(context_addr->ctx_header);
    ctx_header_addr->ref_offset_to_mic = 0;

    VSP_MSG_MCU_DSP message;
    message.header.type = VMT_MD_HELLO;
    message.header.magic = get_time_ms();
    message.header.param = 0;
    message.header.size = sizeof(VMB_MD_HELLO) / sizeof(unsigned int);
    message.hello.message_version = VSP_MESSAGE_VERSION;
    message.hello.context_header_addr = context_addr->ctx_header;
    message.hello.context_header_size = sizeof(VSP_CONTEXT_HEADER);
    return DspSendVspMessage((unsigned int *)&message, message.header.size + 1,
                             _CodecInitializeDspCallback, &message, timeout_ms);
}

//-------------------------------------------------------------------------------------------------

static int _CodecCleanUpDspCallback(volatile VSP_MSG_DSP_MCU *response, void *priv)
{
    VSP_MSG_MCU_DSP *request = (VSP_MSG_MCU_DSP *)priv;
    if (response->header.magic == request->header.magic && response->header.type == VMT_DM_CLEANUP_DONE)
        return 0;
    return -1;
}

static int _CodecCleanUpDsp(unsigned timeout_ms)
{
    VSP_MSG_MCU_DSP message;
    message.header.type = VMT_MD_CLEANUP;
    message.header.magic = get_time_ms();
    message.header.param = 0;
    message.header.size = 0;
    return DspSendVspMessage((unsigned int *)&message, message.header.size + 1,
                             _CodecCleanUpDspCallback, &message, timeout_ms);
}

//=================================================================================================

static int _CodecModeInit(void)
{
    CODEC_PRINTF(LOG_TAG"Init CODEC mode\n");

    VspInitSRAMBuffer();

    // Load and Start DSP
    _CodecLoadDsp();
    mdelay(50);
    if (_CodecInitializeDsp(50)) {
        CODEC_PRINTF(LOG_TAG"Failed to initialize DSP!\n");
        return -1;
    }
    DspSetVspCallback(_CodecDspCallback, NULL);

    // Start SNPU
    VspSnpuInit();

    // Start Audio Capture
    AUDIO_IN_CONFIG audio_in_config;
    VspGetSRAMAudioInConfig(&audio_in_config);
    audio_in_config.ref_channel_num = 2;
    audio_in_config.record_callback = _CodecAudioInRecordCallback;
    audio_in_config.avad_callback = _CodecAudioInAvadCallback;
    if (AudioInInit(&audio_in_config, 0)) {
        CODEC_PRINTF(LOG_TAG"Failed to initialize the Audio In Device!\n");
        return -1;
    }

    // Initialize Audio Playback
    VSP_CONTEXT *context_addr;
    unsigned int context_size;
    if (VspGetSRAMContext(0, &context_addr, &context_size))
        return -1;

    AudioOutInit(AUDIO_OUT_SAMPLE_RATE_16000, AUDIO_OUT_CHANNEL_MONO,\
                 (const short *)MCU_TO_DEV(context_addr) ,\
                 context_size * CONFIG_VSP_SRAM_CONTEXT_NUM * 1024 / 1024);

    CODEC_PRINTF(LOG_TAG"CodecMode Initialized at %llu(us)\n", get_time_us());

    return 0;
}

static void _CodecModeDone(void)
{
    // Stop Audio Catpure
    AudioInDone();

    // Stop SNPU
    VspSnpuDone();

    // Stop DSP
    DspSetVspCallback(NULL, NULL);
    _CodecCleanUpDsp(50);

    CODEC_PRINTF(LOG_TAG"Exit CODEC mode\n");
}

static int _CodecModeProc(volatile VSP_MSG_CPU_MCU *request)
{
    switch (request->header.type) {
        case VMT_CM_SET_PARAM:
            return _CodecModeProcSetParam(request);
        default:
            return -1;
    }
}

//-------------------------------------------------------------------------------------------------

const VSP_MODE_INFO vsp_codec_mode_info = {
    .type = VSP_MODE_CODEC,
    .init = _CodecModeInit,
    .done = _CodecModeDone,
    .proc = _CodecModeProc,
    .tick = NULL,
};
