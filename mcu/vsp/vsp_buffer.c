/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED
 *
 * vsp_buffer.c: VSP buffer
 *
 */

#include <autoconf.h>

#include <stdio.h>
#include <base_addr.h>

#include "vsp_buffer.h"

#define LOG_TAG "[BUFFER]"

//=================================================================================================
// Check some parameters

#if defined(CONFIG_VSP_HAS_STANDBY_MODE)    || \
    defined(CONFIG_VSP_UAC_WORKS_ON_SRAM)   || \
    defined(CONFIG_VSP_HAS_CODEC_MODE)      || \
    defined(CONFIG_VSP_PLC_WORKS_ON_SRAM)

#if (VSP_FRAME_SIZE * CONFIG_VSP_SRAM_FRAME_NUM_PER_CHANNEL) % 128 != 0
#error "Channel Buffer Size SHOULD be times of 1024!"
#endif

#if CONFIG_VSP_SRAM_FRAME_NUM_PER_CHANNEL % CONFIG_VSP_FRAME_NUM_PER_CONTEXT != 0
#error "SRAM Frame Number of Channel SHOULD be times of Frame Number of Context!"
#endif

//=================================================================================================

#if defined(CONFIG_VSP_UAC_WORKS_ON_SRAM) || defined(CONFIG_VSP_HAS_CODEC_MODE) || defined(CONFIG_VSP_PLC_WORKS_ON_SRAM)
#define _SRAM_HAS_REF_BUFFER
#endif

// Microphone Input Buffer in SRAM
static short s_mic_buffer[VSP_FRAME_SIZE * CONFIG_VSP_SRAM_FRAME_NUM_PER_CHANNEL * CONFIG_MIC_ARRAY_MIC_NUM] __attribute__((aligned(8)));

#ifdef _SRAM_HAS_REF_BUFFER
static short s_ref_buffer[VSP_FRAME_SIZE * CONFIG_VSP_SRAM_FRAME_NUM_PER_CHANNEL * CONFIG_VSP_REF_NUM] __attribute__((aligned(8)));
#endif

// Context Info
static VSP_CONTEXT_HEADER s_context_header __attribute__((aligned(8)));

// Context and its related buffer
static VSP_CONTEXT_BUFFER s_context_buffer[CONFIG_VSP_SRAM_CONTEXT_NUM] __attribute__((aligned(8)));

static const VSP_BUFFER_SPEC sc_sram_buffer_spec = {
    .mic_num = CONFIG_MIC_ARRAY_MIC_NUM,
    .ref_num = CONFIG_VSP_REF_NUM,
    .out_num = CONFIG_VSP_OUT_NUM,

    .frame_length = VSP_FRAME_LENGTH,
    .frame_num = CONFIG_VSP_SRAM_FRAME_NUM_PER_CHANNEL,
    .sample_rate = VSP_SAMPLE_RATE,

    .context_size = sizeof(VSP_CONTEXT_BUFFER),
    .context_num = CONFIG_VSP_SRAM_CONTEXT_NUM,

    .log_buffer_size = 0,
    .ext_buffer_size = 0,
    .tmp_buffer_size = 0,
};

static const unsigned int sc_sram_channel_size = VSP_FRAME_LENGTH * CONFIG_VSP_SRAM_FRAME_NUM_PER_CHANNEL * VSP_SAMPLE_RATE * 2 / 1000;

//-------------------------------------------------------------------------------------------------

const VSP_BUFFER_SPEC *VspGetSRAMBufferSpec(void)
{
    return &sc_sram_buffer_spec;
}

void VspInitSRAMBuffer(void)
{
    // Initialize Context Header
    s_context_header.version = VSP_CONTEXT_VERSION;

    s_context_header.mic_num = CONFIG_MIC_ARRAY_MIC_NUM;
    s_context_header.mic_buffer = (short *)MCU_TO_DEV(s_mic_buffer);
    s_context_header.mic_buffer_size = sizeof(s_mic_buffer);

#ifdef _SRAM_HAS_REF_BUFFER
    s_context_header.ref_num = CONFIG_VSP_REF_NUM;
    s_context_header.ref_buffer = (short *)MCU_TO_DEV(s_ref_buffer);
    s_context_header.ref_buffer_size = sizeof(s_ref_buffer);
#else
    s_context_header.ref_num = 0;
    s_context_header.ref_buffer = NULL;    // NULL
    s_context_header.ref_buffer_size = 0;
#endif

    s_context_header.out_num = CONFIG_VSP_OUT_NUM;
#ifdef CONFIG_VSP_OUT_INTERLACED
    s_context_header.out_interlaced = 1;
#else
    s_context_header.out_interlaced = 0;
#endif
    s_context_header.out_buffer_size = CONFIG_VSP_FRAME_NUM_PER_CONTEXT * VSP_FRAME_SIZE * CONFIG_VSP_OUT_NUM * sizeof(short);

    s_context_header.frame_num_per_context = CONFIG_VSP_FRAME_NUM_PER_CONTEXT;
    s_context_header.frame_num_per_channel = CONFIG_VSP_SRAM_FRAME_NUM_PER_CHANNEL;
    s_context_header.frame_length = VSP_FRAME_LENGTH;
    s_context_header.sample_rate = VSP_SAMPLE_RATE;
    s_context_header.ref_offset_to_mic = 0;

#ifdef CONFIG_VSP_VPA_FEATURES_DIM
    s_context_header.features_dim_per_frame = CONFIG_VSP_VPA_FEATURES_DIM;
#else
    s_context_header.features_dim_per_frame = 0;
#endif

#ifdef CONFIG_VSP_VPA_SNPU_BUFFER_SIZE
    s_context_header.snpu_buffer_size = CONFIG_VSP_VPA_SNPU_BUFFER_SIZE * sizeof(SNPU_FLOAT);
#else
    s_context_header.snpu_buffer_size = 0;
#endif

    s_context_header.tmp_buffer = NULL;    // NULL
    s_context_header.tmp_buffer_size = 0;

    s_context_header.ctx_buffer = MCU_TO_DEV(s_context_buffer);
    s_context_header.ctx_size = sizeof(VSP_CONTEXT_BUFFER);
    s_context_header.ctx_num = CONFIG_VSP_SRAM_CONTEXT_NUM;

    
    printf(LOG_TAG"SRAM MIC Buffer Size: %ld\n", sizeof(s_mic_buffer));
#ifdef _SRAM_HAS_REF_BUFFER
    printf(LOG_TAG"SRAM REF Buffer Size: %ld\n", sizeof(s_ref_buffer));
#endif
    printf(LOG_TAG"SRAM CTX Header Size: %ld\n", sizeof(s_context_header));
    printf(LOG_TAG"SRAM CTX Buffer Size: %ld\n", sizeof(s_context_buffer));
}

void VspGetSRAMAudioInConfig(AUDIO_IN_CONFIG *config)
{
    config->buffer_addr = MCU_TO_DEV(s_mic_buffer);
    config->buffer_size = sizeof(s_mic_buffer);
    config->frame_size = sc_sram_buffer_spec.frame_length * sc_sram_buffer_spec.sample_rate * CONFIG_VSP_FRAME_NUM_PER_CONTEXT * sizeof(short) / 1000;
    config->channel_size = sc_sram_channel_size;
    config->mic_channel_num = sc_sram_buffer_spec.mic_num;
    config->ref_channel_num = sc_sram_buffer_spec.ref_num;
    config->sample_rate = sc_sram_buffer_spec.sample_rate;
    config->record_callback = NULL;
    config->avad_callback = NULL;
}

#ifdef _SRAM_HAS_REF_BUFFER
int VspGetSRAMAudioRefConfig(AUDIO_REF_CONFIG *config)
{
    config->buffer_addr = MCU_TO_DEV(s_ref_buffer);
    config->buffer_size = sizeof(s_ref_buffer);
    config->frame_size = sc_sram_buffer_spec.frame_length * sc_sram_buffer_spec.sample_rate * CONFIG_VSP_FRAME_NUM_PER_CONTEXT * sizeof(short) / 1000;
    config->channel_size = sc_sram_channel_size;
    config->channel_num = sc_sram_buffer_spec.ref_num;
    config->sample_rate = sc_sram_buffer_spec.sample_rate;
    
    return 0;
}
#endif

int VspGetSRAMContext(unsigned int index, VSP_CONTEXT **context, unsigned int *size)
{
    VSP_CONTEXT_BUFFER *context_buffer  = &s_context_buffer[index % CONFIG_VSP_SRAM_CONTEXT_NUM];
    context_buffer->context.ctx_header  = MCU_TO_DEV(&s_context_header);

#if CONFIG_VSP_OUT_NUM > 0
    context_buffer->context.out_buffer  = MCU_TO_DEV(&context_buffer->out_buffer);
#else
    context_buffer->context.out_buffer  = NULL;
#endif
#ifdef CONFIG_VSP_VPA_FEATURES_DIM
    context_buffer->context.features    = MCU_TO_DEV(&context_buffer->features);
#else
    context_buffer->context.features    = NULL;
#endif
#ifdef CONFIG_VSP_VPA_SNPU_BUFFER_SIZE
    context_buffer->context.snpu_buffer = MCU_TO_DEV(&context_buffer->snpu_buffer);
#else
    context_buffer->context.snpu_buffer = NULL;
#endif
#ifdef CONFIG_VSP_VPA_EXT_BUFFER_SIZE
    context_buffer->context.ext_buffer  = MCU_TO_DEV(&context_buffer->ext_buffer);
#else
    context_buffer->context.ext_buffer  = NULL;
#endif

    *context = &context_buffer->context;
    *size = sizeof(VSP_CONTEXT_BUFFER);
    
    return 0;
}

VSP_CONTEXT_HEADER * VspGetSRAMContextHeader(void)
{
    return &s_context_header;
}

//-------------------------------------------------------------------------------------------------

short * VspGetSRAMOutPutAddr(void)
{
#if CONFIG_VSP_OUT_NUM > 0
    return (short *)s_context_buffer[0].out_buffer;
#else
    return NULL;
#endif
}

unsigned int VspGetSRAMMicBufferLength(void)
{
    return s_context_header.out_buffer_size;
}

unsigned int VspGetSRAMBufferLength(void)
{
    return sizeof(VSP_CONTEXT_BUFFER);
}

#endif

//=================================================================================================

#if (VSP_FRAME_SIZE * CONFIG_VSP_DDR_FRAME_NUM_PER_CHANNEL) % 128 != 0
#error "Error DDR Buffer Configuration!"
#endif

#if CONFIG_VSP_DDR_FRAME_NUM_PER_CHANNEL % CONFIG_VSP_FRAME_NUM_PER_CONTEXT != 0
#error "DDR Frame Number of Channel SHOULD be times of Frame Number of Context!"
#endif

static VSP_BUFFER_CONFIG s_ddr_buffer_info = {0};

static const VSP_BUFFER_SPEC sc_ddr_buffer_spec = {
    .mic_num = CONFIG_MIC_ARRAY_MIC_NUM,
    .ref_num = CONFIG_VSP_REF_NUM,
    .out_num = CONFIG_VSP_OUT_NUM,
    .frame_length = VSP_FRAME_LENGTH,
    .frame_num = CONFIG_VSP_DDR_FRAME_NUM_PER_CHANNEL,
    .sample_rate = VSP_SAMPLE_RATE,
    .log_buffer_size = 1024,
    .context_size = sizeof(VSP_CONTEXT_BUFFER),
    .context_num = CONFIG_VSP_DDR_CONTEXT_NUM,
    .tmp_buffer_size = CONFIG_VSP_DDR_TEMP_BUFFER_SIZE * 4 * 1024,
#ifdef CONFIG_VSP_VPA_EXT_BUFFER_SIZE
    .ext_buffer_size = CONFIG_VSP_VPA_EXT_BUFFER_SIZE,
#else
    .ext_buffer_size = 0,
#endif
};

static const unsigned int sc_ddr_channel_size = VSP_FRAME_LENGTH * CONFIG_VSP_DDR_FRAME_NUM_PER_CHANNEL * VSP_SAMPLE_RATE / 1000 * sizeof(short);

// Get DDR Buffer Info
const VSP_BUFFER_SPEC *VspGetDDRBufferSpec(void)
{
    return &sc_ddr_buffer_spec;
}

// Initialize the buffer info in DDR
int VspInitDDRBuffer(const VSP_BUFFER_CONFIG *config)
{
    unsigned int total_size = sc_ddr_channel_size * (sc_ddr_buffer_spec.mic_num + sc_ddr_buffer_spec.ref_num);
    total_size += sc_ddr_buffer_spec.context_size * sc_ddr_buffer_spec.context_num;
    total_size += sizeof(VSP_CONTEXT_HEADER) + sc_ddr_buffer_spec.log_buffer_size;
    total_size += sc_ddr_buffer_spec.tmp_buffer_size;
    
    if (total_size != config->total_size) {
        printf(LOG_TAG"Buffer size doesn't match! We need %d, but %d provided! \n", total_size, config->total_size);
        return -1;
    }

    // Save configuration
    s_ddr_buffer_info.mic_buffer    = DEV_TO_MCU(config->mic_buffer);
    s_ddr_buffer_info.ref_buffer    = DEV_TO_MCU(config->ref_buffer);
    s_ddr_buffer_info.ctx_buffer    = DEV_TO_MCU(config->ctx_buffer);
    s_ddr_buffer_info.log_buffer    = DEV_TO_MCU(config->log_buffer);
    s_ddr_buffer_info.ctx_header    = DEV_TO_MCU(config->ctx_header);
    s_ddr_buffer_info.tmp_buffer    = DEV_TO_MCU(config->tmp_buffer);
    s_ddr_buffer_info.total_size    = config->total_size;
    
    // Initialize the Context Header
    s_ddr_buffer_info.ctx_header->version = VSP_CONTEXT_VERSION;
    s_ddr_buffer_info.ctx_header->mic_num = sc_ddr_buffer_spec.mic_num;
    s_ddr_buffer_info.ctx_header->ref_num = sc_ddr_buffer_spec.ref_num;
    s_ddr_buffer_info.ctx_header->out_num = sc_ddr_buffer_spec.out_num;

#ifdef CONFIG_VSP_OUT_INTERLACED
    s_ddr_buffer_info.ctx_header->out_interlaced = 1;
#else
    s_ddr_buffer_info.ctx_header->out_interlaced = 0;
#endif
    s_ddr_buffer_info.ctx_header->frame_num_per_context = CONFIG_VSP_FRAME_NUM_PER_CONTEXT;
    s_ddr_buffer_info.ctx_header->frame_num_per_channel = sc_ddr_buffer_spec.frame_num;
    s_ddr_buffer_info.ctx_header->frame_length = sc_ddr_buffer_spec.frame_length;
    s_ddr_buffer_info.ctx_header->sample_rate = sc_ddr_buffer_spec.sample_rate;
    s_ddr_buffer_info.ctx_header->ref_offset_to_mic = 0;

#ifdef CONFIG_VSP_VPA_FEATURES_DIM
    s_ddr_buffer_info.ctx_header->features_dim_per_frame = CONFIG_VSP_VPA_FEATURES_DIM;
#else
    s_ddr_buffer_info.ctx_header->features_dim_per_frame = 0;
#endif

    s_ddr_buffer_info.ctx_header->ctx_buffer = config->ctx_buffer;
    s_ddr_buffer_info.ctx_header->ctx_num = sc_ddr_buffer_spec.context_num;
    s_ddr_buffer_info.ctx_header->ctx_size = sizeof(VSP_CONTEXT_BUFFER);

#ifdef CONFIG_VSP_VPA_SNPU_BUFFER_SIZE
    s_ddr_buffer_info.ctx_header->snpu_buffer_size = CONFIG_VSP_VPA_SNPU_BUFFER_SIZE * sizeof(SNPU_FLOAT);
#else
    s_ddr_buffer_info.ctx_header->snpu_buffer_size = 0;
#endif
#ifdef CONFIG_VSP_VPA_EXT_BUFFER_SIZE
    s_ddr_buffer_info.ctx_header->ext_buffer_size = CONFIG_VSP_VPA_EXT_BUFFER_SIZE;
#else
    s_ddr_buffer_info.ctx_header->ext_buffer_size = 0;
#endif
    s_ddr_buffer_info.ctx_header->out_buffer_size = CONFIG_VSP_FRAME_NUM_PER_CONTEXT * VSP_FRAME_SIZE \
                                                    * sizeof(short) * CONFIG_VSP_OUT_NUM;


    s_ddr_buffer_info.ctx_header->mic_buffer = config->mic_buffer;
    s_ddr_buffer_info.ctx_header->mic_buffer_size = sc_ddr_channel_size * sc_ddr_buffer_spec.mic_num;

    s_ddr_buffer_info.ctx_header->ref_buffer = config->ref_buffer;
    s_ddr_buffer_info.ctx_header->ref_buffer_size = sc_ddr_channel_size * sc_ddr_buffer_spec.ref_num;

    s_ddr_buffer_info.ctx_header->tmp_buffer = config->tmp_buffer;
    s_ddr_buffer_info.ctx_header->tmp_buffer_size = sc_ddr_buffer_spec.tmp_buffer_size;
    
    return 0;
}

//-------------------------------------------------------------------------------------------------

int VspInitStaticDDRBuffer(unsigned int start_addr)
{
    unsigned int mic_buffer_size = sc_ddr_channel_size * sc_ddr_buffer_spec.mic_num;
    unsigned int ref_buffer_size = sc_ddr_channel_size * sc_ddr_buffer_spec.ref_num;
    unsigned int ctx_buffer_size = sc_ddr_buffer_spec.context_size * sc_ddr_buffer_spec.context_num;
    unsigned int log_buffer_size = sc_ddr_buffer_spec.log_buffer_size;
    unsigned int ctx_header_size = sizeof(VSP_CONTEXT_HEADER);
    unsigned int tmp_buffer_size = sc_ddr_buffer_spec.tmp_buffer_size;
    
    VSP_BUFFER_CONFIG config;
    config.mic_buffer = (void *)start_addr;
    config.ref_buffer = (void *)((unsigned int)config.mic_buffer + mic_buffer_size);
    config.ctx_buffer = (void *)((unsigned int)config.ref_buffer + ref_buffer_size);
    config.log_buffer = (void *)((unsigned int)config.ctx_buffer + ctx_buffer_size);
    config.ctx_header = (void *)((unsigned int)config.log_buffer + log_buffer_size);
    config.tmp_buffer = (void *)((unsigned int)config.ctx_header + ctx_header_size);
    config.total_size = mic_buffer_size + ref_buffer_size + ctx_buffer_size + log_buffer_size + ctx_header_size + tmp_buffer_size;
    
    return VspInitDDRBuffer(&config);
}

// Get buffer configuration for Audio In / Ref Settings
int VspGetDDRAudioInConfig(AUDIO_IN_CONFIG *config)
{
    if (!s_ddr_buffer_info.mic_buffer) {
        printf(LOG_TAG"DDR Buffer is not initialized!\n");
        return -1;
    }
    config->buffer_addr = MCU_TO_DEV(s_ddr_buffer_info.mic_buffer);
    config->buffer_size = sc_ddr_channel_size * sc_ddr_buffer_spec.mic_num;
    config->frame_size = sc_ddr_buffer_spec.frame_length * sc_ddr_buffer_spec.sample_rate * CONFIG_VSP_FRAME_NUM_PER_CONTEXT * sizeof(short) / 1000;
    config->channel_size = sc_ddr_channel_size;
    config->mic_channel_num = sc_ddr_buffer_spec.mic_num;
    config->ref_channel_num = sc_ddr_buffer_spec.ref_num;
    config->sample_rate = sc_ddr_buffer_spec.sample_rate;
    config->record_callback = NULL;
    config->avad_callback = NULL;
    
    return 0;
}

int VspGetDDRAudioRefConfig(AUDIO_REF_CONFIG *config)
{
    if (!s_ddr_buffer_info.ref_buffer) {
        printf(LOG_TAG"DDR Buffer is not initialized!\n");
        return -1;
    }
    config->buffer_addr = MCU_TO_DEV(s_ddr_buffer_info.ref_buffer);
    config->buffer_size = sc_ddr_channel_size * sc_ddr_buffer_spec.ref_num;
    config->frame_size  = sc_ddr_buffer_spec.frame_length * sc_ddr_buffer_spec.sample_rate * CONFIG_VSP_FRAME_NUM_PER_CONTEXT * sizeof(short) / 1000;
    config->channel_size = sc_ddr_channel_size;
    config->channel_num = sc_ddr_buffer_spec.ref_num;
    config->sample_rate = sc_ddr_buffer_spec.sample_rate;
    
    return 0;
}


// Get a context with its related buffer
int VspGetDDRContext(unsigned int index, VSP_CONTEXT **context, unsigned int *size)
{
    VSP_CONTEXT_BUFFER *context_buffer  = &s_ddr_buffer_info.ctx_buffer[index % sc_ddr_buffer_spec.context_num];
    context_buffer->context.ctx_header  = MCU_TO_DEV(s_ddr_buffer_info.ctx_header);
#if CONFIG_VSP_OUT_NUM > 0
    context_buffer->context.out_buffer  = MCU_TO_DEV(context_buffer->out_buffer);
#else
    context_buffer->context.out_buffer  = NULL;
#endif
#ifdef CONFIG_VSP_VPA_FEATURES_DIM
    context_buffer->context.features    = MCU_TO_DEV(&context_buffer->features);
#else
    context_buffer->context.features    = NULL;
#endif
#ifdef CONFIG_VSP_VPA_SNPU_BUFFER_SIZE
    context_buffer->context.snpu_buffer = MCU_TO_DEV(&context_buffer->snpu_buffer);
#else
    context_buffer->context.snpu_buffer = NULL;
#endif
#ifdef CONFIG_VSP_VPA_EXT_BUFFER_SIZE
    context_buffer->context.ext_buffer  = MCU_TO_DEV(&context_buffer->ext_buffer);
#else
    context_buffer->context.ext_buffer  = NULL;
#endif
    *context = &context_buffer->context;
    *size = sizeof(VSP_CONTEXT_BUFFER);
    
    return 0;
}

VSP_CONTEXT_HEADER * VspGetDDRContextHeader(void)
{
    return s_ddr_buffer_info.ctx_header;
}

//=================================================================================================

short * VspGetDDROutPutAddr(void)
{
#if CONFIG_VSP_OUT_NUM > 0
    return (short *)s_ddr_buffer_info.ctx_buffer[0].out_buffer;
#else
    return NULL;
#endif
}

unsigned int VspGetDDRMicBufferLength(void)
{
    return s_ddr_buffer_info.ctx_header->out_buffer_size;
}

unsigned int VspGetDDRBufferLength(void)
{
    return sizeof(VSP_CONTEXT_BUFFER);
}

//=================================================================================================

#ifdef CONFIG_MCU_ENABLE_DEBUG

void VspDumpContext(VSP_CONTEXT *context)
{
    printf(LOG_TAG"======================== VSP_CONTEXT ========================\n");
    printf(LOG_TAG" mic_mask:           %04x\n", context->mic_mask);
    printf(LOG_TAG" ref_mask:           %04x\n", context->ref_mask);
    printf(LOG_TAG" frame_index:        %d\n", context->frame_index);
    printf(LOG_TAG" vad:                %d\n", context->vad);
    printf(LOG_TAG" kws:                %d\n", context->kws);
    printf(LOG_TAG" out                 %d\n", context->out_buffer[0]);
}

#endif
