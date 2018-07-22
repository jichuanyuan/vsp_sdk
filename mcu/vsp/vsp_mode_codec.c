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

#include "vsp_mode.h"
#include "vsp_buffer.h"
#include "vsp_vpa.h"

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

static int _CodecAudioInAvadCallback(uint8_t state, void *priv)
{
    return 0;
}

//-------------------------------------------------------------------------------------------------

static int _CodecDspCallback(volatile VSP_MSG_DSP_MCU *request, void *priv)
{
    if (request->header.type == VMT_DM_PROCESS_DONE) {
        if (request->header.param == VSP_PROCESS_ACTIVE) {

            VSP_CONTEXT *context = (VSP_CONTEXT *)DEV_TO_MCU(request->process_done.context_addr);
            if (context->ctx_index < 3)
                return 0;

            // We delay 3 context to send out data
            VSP_CONTEXT *ctx_buffer;
            unsigned int ctx_size;
            VspGetSRAMContext(context->ctx_index - 3, &ctx_buffer, &ctx_size);
#if 0
            // Output Context to UART
            if (context->vad) {
                uart_printf("context->vad = %d\n", context->vad);
            }

            if (context->kws) {
                uart_printf("context->kws = %d\n", context->kws);
            }
#endif
            // Send out OUT through IIS or DAC
            VSP_CONTEXT_HEADER *ctx_header = VspGetSRAMContextHeader();
            AudioOutPlayBuffer((void *)((unsigned int)ctx_buffer->out_buffer - (unsigned int)ctx_header->ctx_buffer),
                               ctx_header->out_buffer_size / 8 * 8);
         }
    }

    return 0;
}

//=================================================================================================

static int _CodecModeInit(VSP_MODE_TYPE prev_mode)
{
    printf(LOG_TAG"Init CODEC mode\n");
    unsigned int start = get_time_ms();

    // Initialize Audio In Buffer
    VspInitSRAMBuffer();
    AUDIO_IN_CONFIG audio_in_config;
    VspGetSRAMAudioInConfig(&audio_in_config);

    // Load VAP and Initialize it
    VspLoadVpaFromFlash(CONFIG_VSP_CODEC_LOAD_DSP_FROM, DEV_TO_MCU(audio_in_config.buffer_addr), audio_in_config.buffer_size);
    mdelay(100);
    VspInitializeVpa(VspGetSRAMContextHeader(), _CodecDspCallback, NULL);

    // Start Audio Capture
    audio_in_config.ref_channel_num = 2;
    audio_in_config.record_callback = _CodecAudioInRecordCallback;
    audio_in_config.avad_callback = _CodecAudioInAvadCallback;
    if (AudioInInit(&audio_in_config, 0)) {
        printf(LOG_TAG"Failed to initialize the Audio In Device!\n");
        return -1;
    }

    // Initialize Audio Playback
    VSP_CONTEXT_HEADER *ctx_header = VspGetSRAMContextHeader();
    AudioOutInit(AUDIO_OUT_SAMPLE_RATE_16000, AUDIO_OUT_CHANNEL_MONO,
                 (const short *) ctx_header->ctx_buffer,
                 ctx_header->ctx_size * ctx_header->ctx_num * 1024 / 1024);

    printf(LOG_TAG"Init CODEC mode done with %d ms\n", get_time_ms() - start);
    return 0;
}

static void _CodecModeDone(VSP_MODE_TYPE next_mode)
{
    AudioInDone();
    VspCleanupVpa();
    printf(LOG_TAG"Exit CODEC mode\n");
}

//-------------------------------------------------------------------------------------------------

const VSP_MODE_INFO vsp_codec_mode_info = {
    .type = VSP_MODE_CODEC,
    .init = _CodecModeInit,
    .done = _CodecModeDone,
    .proc = NULL,
    .tick = NULL,
};
