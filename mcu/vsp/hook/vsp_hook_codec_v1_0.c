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

#include "../common/vsp_agc.h"

#define LOG_TAG "[HOOK]"


//==========================
// uac
static unsigned int uac_data_cycle;
static unsigned int uac_data_playback_pos_w;
struct uac_core_data_update_cbk ucd_cbk;

struct uac_core_data_update_info uac_data_info = {
    .version = 0xFF01,
};

typedef struct {
    void *ch0_src_addr;
    void *ch1_src_addr;
    unsigned int   ch0_src_size;
    unsigned int   ch1_src_size;
} CODEC_HOOK_HANDLE;

static CODEC_HOOK_HANDLE s_handle;

//=================================================================================================
#define __uac 0

#ifdef CONFIG_FUNCTION_CODEC_CHANNEL_STEREO
# if (defined CONFIG_CODEC_CHANNEL0_OUT0 && defined CONFIG_CODEC_CHANNEL1_UAC)
#  define __uac_out 1
#  define _SAMPLE_RATE               48000
#  define _BIT_WIDTH                 16
#  define _CHANNEL_NUMBER            2
# else
#  define _SAMPLE_RATE               CONFIG_FUNCTION_CODEC_SAMPLE_RATE
#  define _BIT_WIDTH                 CONFIG_FUNCTION_CODEC_BIT_WIDTH
#  define _CHANNEL_NUMBER           2
# endif
#else
# define _SAMPLE_RATE               CONFIG_FUNCTION_CODEC_SAMPLE_RATE
# define _BIT_WIDTH                 CONFIG_FUNCTION_CODEC_BIT_WIDTH
# define _CHANNEL_NUMBER           1
#endif


// 为方便双声道播放时对齐数据 AUDIO_BUFF_STORE_TIME_MS 应设为 AUDIO_BUFF_STORE_TIME_MS 的 1/2
// AUDIO_BUFF_STORE_TIME_MS 应设为context对应音频时长
// AUDIO_BUFF_STORE_TIME_MS 为uac模式配置，可在make menuconfig 的CONFIG_VSP_UAC_MODE_PLAYBACK_AUDIO_BUFF_STORE_TIME_MS选项配置
# define AUDIO_BUFF_STORE_TIME_MS   (VSP_FRAME_LENGTH * CONFIG_VSP_FRAME_NUM_PER_CONTEXT)//ms
# define AUDIO_OUT_BUFFER_SIZE (_CHANNEL_NUMBER * _SAMPLE_RATE / 1000 * (_BIT_WIDTH / 8) * AUDIO_BUFF_STORE_TIME_MS * 2)
static char s_audio_out_buffer[AUDIO_OUT_BUFFER_SIZE] __attribute__((aligned(1024))) = {0};
static unsigned int s_ping_pang = 1;

#define DEINTERLACE_BUFF_LEN  (_SAMPLE_RATE / 1000 * (_BIT_WIDTH / 8) * AUDIO_BUFF_STORE_TIME_MS)
#if defined (CONFIG_VSP_OUT_INTERLACED) && (defined CONFIG_VSP_CF_BT_V1_0_UART_SEND_OUTPUT_CHANNLE_DATA)
static short s_deinterlace_buff[DEINTERLACE_BUFF_LEN];
#endif

static unsigned char *uac_data_buffer = NULL;
static unsigned int s_uac_flag = 0;


#if 0 // 以查询方式获取uac下行数据
static short s_deinterlace_buff[DEINTERLACE_BUFF_LEN] __attribute__((aligned(32))) = {0};
static unsigned int s_buff_w = 0;

// 数据量足够时返回0和指针参数，数据量不够时，返回-1
static int _GetUacPlaybackData(void *p) {
    static unsigned int pos_r = 0;
    static unsigned int cycle = 0;

    unsigned char *buff = (unsigned char *)uac_data_info.playback_buff_addr;
    unsigned int buff_len = uac_data_info.playback_buff_len;
    unsigned int pos_w = uac_data_playback_pos_w;

    if (cycle < uac_data_cycle) {
//        printf("cycle err %d\n", uac_data_cycle - cycle);
        cycle = uac_data_cycle - 1;
    }



    unsigned int data_size = (pos_w + buff_len - pos_r) % buff_len;
//    printf("-%d\n", data_size);
    if (data_size < 128) {
        return -1;
    }

#if 1
    if (data_size > 1024 && s_uac_flag == 0) {
        PLC_EVENT plc_event = {.event_id = 234, .ctx_index = 0};
        VspTriggerPlcEvent(plc_event);
    }

    for (int i = 0; i < data_size; i ++) {
        unsigned int index_f = (pos_r + i) >= buff_len ? (pos_r + i - buff_len) : (pos_r + i);
        unsigned int index_t = (s_buff_w + i) >= sizeof(s_deinterlace_buff) ? (s_buff_w + i - sizeof(s_deinterlace_buff)) : (s_buff_w + i);

        ((unsigned char *)s_deinterlace_buff)[index_t] = buff[index_f];
    }
    pos_r = (pos_r + data_size) % buff_len;
    s_buff_w = (s_buff_w + data_size) % sizeof(s_deinterlace_buff);
#endif

    cycle = uac_data_cycle;
    return -1;

}
#endif



int HookEventResponse(PLC_EVENT plc_event)
{

    if (plc_event.event_id == DSP_PROCESS_DONE_EVENT_ID && plc_event.ctx_index > 20) {
        VSP_CONTEXT *ctx_addr;
        unsigned int ctx_size;
        unsigned context_index = plc_event.ctx_index;

        VspGetSRAMContext(context_index, &ctx_addr, &ctx_size);

        VSP_CONTEXT_HEADER *ctx_header = VspGetSRAMContextHeader();
        int frame_length       = ctx_header->frame_length * ctx_header->sample_rate / 1000;
        int context_sample_num = frame_length * ctx_header->frame_num_per_context;
        int context_sample_size = frame_length * ctx_header->frame_num_per_context * sizeof(SAMPLE);
        int context_num_per_channel = ctx_header->frame_num_per_channel / ctx_header->frame_num_per_context;
        int channel_sample_size = frame_length * ctx_header->frame_num_per_channel * sizeof(SAMPLE);
        int current_context_index = ctx_addr->ctx_index % context_num_per_channel;
        void *current_mic_addr = ctx_header->mic_buffer + context_sample_num * current_context_index;
        void *current_ref_addr = ctx_header->ref_buffer + context_sample_num * current_context_index;
        void *current_spk_addr = ctx_header->spk_buffer + context_sample_num * current_context_index;
        void *current_out_addr = ctx_addr->out_buffer;
        int   play_size = (ctx_header->out_buffer_size / ctx_header->out_num) / 8 * 8; // 一个通道一个context周期对应数据长度
#ifdef CONFIG_CODEC_CHANNEL0_OUT0
        void *ch0_addr = current_out_addr + play_size * 0;
#endif

#ifdef CONFIG_CODEC_CHANNEL0_OUT1
        void *ch0_addr = current_out_addr + play_size * 1;
#endif

#ifdef CONFIG_CODEC_CHANNEL0_OUT2
        void *ch0_addr = current_out_addr + play_size * 2;
#endif

#ifdef CONFIG_CODEC_CHANNEL0_OUT3
        void *ch0_addr = current_out_addr + play_size * 3;
#endif

#ifdef CONFIG_CODEC_CHANNEL0_OUT4
        void *ch0_addr = current_out_addr + play_size * 4;
#endif

#ifdef CONFIG_CODEC_CHANNEL0_OUT5
        void *ch0_addr = current_out_addr + play_size * 5;
#endif

#ifdef CONFIG_CODEC_CHANNEL0_REF0
        void *ch0_addr = current_ref_addr + channel_sample_size * 0;
#endif
#ifdef CONFIG_CODEC_CHANNEL0_REF1
        void *ch0_addr = current_ref_addr + channel_sample_size * 1;
#endif

#ifdef CONFIG_CODEC_CHANNEL0_MIC0
        void *ch0_addr = current_mic_addr + channel_sample_size * 0;
#endif
#ifdef CONFIG_CODEC_CHANNEL0_MIC1
        void *ch0_addr = current_mic_addr + channel_sample_size * 1;
#endif
#ifdef CONFIG_CODEC_CHANNEL0_MIC2
        void *ch0_addr = current_mic_addr + channel_sample_size * 2;
#endif
#ifdef CONFIG_CODEC_CHANNEL0_MIC3
        void *ch0_addr = current_mic_addr + channel_sample_size * 3;
#endif

#ifdef CONFIG_CODEC_CHANNEL0_NULL
        return 0;
#elif (_CHANNEL_NUMBER == 1)
        void *ch0_offset = ch0_addr - s_handle.ch0_src_addr;
        AudioOutPlay(AUDIO_OUT_ROUTE_BUFFER, ch0_offset, play_size);
#else
# ifdef CONFIG_CODEC_CHANNEL1_OUT0
        void *ch1_addr = current_out_addr + play_size * 0;
# endif

# ifdef CONFIG_CODEC_CHANNEL1_OUT1
        void *ch1_addr = current_out_addr + play_size * 1;
# endif

# ifdef CONFIG_CODEC_CHANNEL1_OUT2
        void *ch1_addr = current_out_addr + play_size * 2;
# endif

# ifdef CONFIG_CODEC_CHANNEL1_OUT3
        void *ch1_addr = current_out_addr + play_size * 3;
# endif

# ifdef CONFIG_CODEC_CHANNEL1_OUT4
        void *ch1_addr = current_out_addr + play_size * 4;
# endif

# ifdef CONFIG_CODEC_CHANNEL1_OUT5
        void *ch1_addr = current_out_addr + play_size * 5;
# endif

# ifdef CONFIG_CODEC_CHANNEL1_REF0
        void *ch1_addr = current_ref_addr + channel_sample_size * 0;
# endif
# ifdef CONFIG_CODEC_CHANNEL1_REF1
        void *ch1_addr = current_ref_addr + channel_sample_size * 1;
# endif

# ifdef CONFIG_CODEC_CHANNEL1_MIC0
        void *ch1_addr = current_mic_addr += channel_sample_size * 0;
# endif
# ifdef CONFIG_CODEC_CHANNEL1_MIC1
        void *ch1_addr = current_mic_addr += channel_sample_size * 1;
# endif
# ifdef CONFIG_CODEC_CHANNEL1_MIC2
        void *ch1_addr = current_mic_addr += channel_sample_size * 2;
# endif
# ifdef CONFIG_CODEC_CHANNEL1_MIC3
        void *ch1_addr = current_mic_addr += channel_sample_size * 3;
# endif
//        void *ch1_offset = (void *)(ch1_addr - s_handle.ch1_src_addr);


# ifdef __uac_out
        unsigned char *out_addr = (unsigned char *)DEV_TO_MCU(ctx_addr->out_buffer);
        int            out_size = (ctx_header->out_buffer_size / ctx_header->out_num) / 8 * 8;
        memcpy(s_audio_out_buffer + (s_ping_pang * out_size), out_addr, out_size);

        unsigned char *uac_addr = uac_data_buffer;
        memcpy(s_audio_out_buffer + (AUDIO_OUT_BUFFER_SIZE / 2) + (s_ping_pang * DEINTERLACE_BUFF_LEN), uac_addr, DEINTERLACE_BUFF_LEN);

        AudioOutPlay(AUDIO_OUT_ROUTE_BUFFER, s_ping_pang * out_size, (AUDIO_OUT_BUFFER_SIZE / 4)); // 双声道播放时，偏移地址和数据量依然按单声道计算
        s_ping_pang = s_ping_pang ? 0 : 1;
# else
        memcpy(s_audio_out_buffer + (s_ping_pang * play_size), DEV_TO_MCU(ch0_addr), play_size);

        memcpy(s_audio_out_buffer + (AUDIO_OUT_BUFFER_SIZE / 2) + (s_ping_pang * play_size), DEV_TO_MCU(ch1_addr), play_size);

        AudioOutPlay(AUDIO_OUT_ROUTE_BUFFER, s_ping_pang * play_size, play_size); // 双声道播放时，偏移地址和数据量依然按单声道计算
        s_ping_pang = s_ping_pang ? 0 : 1;
# endif
#endif
    }
    return 0;
}


static int uac_playback_cbk(unsigned int w_pos)
{
    static unsigned int w_pos_before;
    unsigned int buff_size;

    if (w_pos_before == w_pos)
        return -1;

    buff_size = uac_data_info.playback_buff_len;
    if (w_pos > buff_size)
        return -1;

    if (w_pos == 0)
        uac_data_cycle++;

    uac_data_playback_pos_w = w_pos;
    w_pos_before = w_pos;

    // 在中断内获取uac数据
    unsigned int pos_w = uac_data_playback_pos_w;
    unsigned char *buff = (unsigned char *)uac_data_info.playback_buff_addr;

    if (pos_w < DEINTERLACE_BUFF_LEN) {
        uac_data_buffer =  ((unsigned char *)buff) + DEINTERLACE_BUFF_LEN;
    } else {
        uac_data_buffer =  (unsigned char *)buff;
    }
    return 0;
}

static int _AudioPlayCallback(unsigned int read_addr, void *priv)
{
    AudioOutPlay(AUDIO_OUT_ROUTE_BUFFER, 0, AUDIO_OUT_BUFFER_SIZE);
    return 0;
}

static unsigned int s_audio_out_handle;

int HookProcessInit(void)
{
    // 用于获取uac下行数据
    static int init = 0;
    if (!init) {
        ucd_cbk.playback = uac_playback_cbk;
        uac_core_data_update_get_info(&uac_data_info);
        uac_core_data_update_callback_register(&ucd_cbk);
        init = 1;
        printf("pos [%d] %d/%d\n", uac_data_cycle, uac_data_playback_pos_w, uac_data_info.playback_buff_len);
    }


    AUDIO_OUT_BUFFER_CONFIG buffer_config;
    memset((void *)&buffer_config, 0, sizeof(AUDIO_OUT_BUFFER_CONFIG));
    if (CONFIG_FUNCTION_CODEC_SAMPLE_RATE == 48000)
        buffer_config.sample_rate = AUDIO_OUT_SAMPLE_RATE_48000;
    else if (CONFIG_FUNCTION_CODEC_SAMPLE_RATE == 16000)
        buffer_config.sample_rate = AUDIO_OUT_SAMPLE_RATE_16000;

    buffer_config.channel_type = _CHANNEL_NUMBER == 2;
    VSP_CONTEXT_HEADER *ctx_header = VspGetSRAMContextHeader();

#if __uac
    memset((void *)&buffer_config, 0, sizeof(AUDIO_OUT_BUFFER_CONFIG));

    buffer_config.buffer_addr = (const short *)((unsigned int)uac_data_info.playback_buff_addr - 0x40000000);
    buffer_config.buffer_size = AUDIO_OUT_BUFFER_SIZE;

    buffer_config.channel_type = AUDIO_OUT_CHANNEL_MONO;
    buffer_config.sample_rate = AUDIO_OUT_SAMPLE_RATE_16000;
    buffer_config.play_callback = _AudioPlayCallback;

    AudioOutInit(NULL, &buffer_config);

    AudioOutPlay(AUDIO_OUT_ROUTE_BUFFER, 0, AUDIO_OUT_BUFFER_SIZE);

    return 0;
#endif

#ifdef __uac_out
    memset((void *)&buffer_config, 0, sizeof(AUDIO_OUT_BUFFER_CONFIG));

    buffer_config.buffer_addr = (const short *)((unsigned int)s_audio_out_buffer - 0x40000000);
    buffer_config.buffer_size = AUDIO_OUT_BUFFER_SIZE / _CHANNEL_NUMBER; //此处应是单个声道对应的buffer长度

    buffer_config.channel_type = AUDIO_OUT_CHANNEL_STEREO;
    buffer_config.sample_rate = AUDIO_OUT_SAMPLE_RATE_48000;

    AudioOutInit(NULL, &buffer_config);

    AudioOutSetStoreMode(AUDIO_OUT_STORE_UNINTERLACED);

    memset((void *)uac_data_info.playback_buff_addr, 0, AUDIO_OUT_BUFFER_SIZE / _CHANNEL_NUMBER);
    return 0;
#endif

#ifdef CONFIG_CODEC_CHANNEL0_NULL
    return 0;
#elif (_CHANNEL_NUMBER == 1)
# if (defined CONFIG_CODEC_CHANNEL0_MIC0 || defined CONFIG_CODEC_CHANNEL0_MIC1 || defined CONFIG_CODEC_CHANNEL0_MIC2 || defined CONFIG_CODEC_CHANNEL0_MIC3)
    s_handle.ch0_src_addr = ctx_header->mic_buffer;
    s_handle.ch0_src_size = (ctx_header->mic_buffer_size + 1023) / 1024 * 1024;
# endif
# if (defined CONFIG_CODEC_CHANNEL0_REF0 || defined CONFIG_CODEC_CHANNEL0_REF1)
    s_handle.ch0_src_addr = ctx_header->ref_buffer;
    s_handle.ch0_src_size = (ctx_header->ref_buffer_size + 1023) / 1024 * 1024;
# endif
# if (defined CONFIG_CODEC_CHANNEL0_OUT0 || defined CONFIG_CODEC_CHANNEL0_OUT1 || defined CONFIG_CODEC_CHANNEL0_OUT2 || defined CONFIG_CODEC_CHANNEL0_OUT3 || defined CONFIG_CODEC_CHANNEL0_OUT4 || defined CONFIG_CODEC_CHANNEL0_OUT5)
    s_handle.ch0_src_addr = ctx_header->ctx_buffer;
    s_handle.ch0_src_size = (ctx_header->ctx_size * ctx_header->ctx_num + 1023) / 1024 * 1024;
# endif

    buffer_config.buffer_addr = (const short *)s_handle.ch0_src_addr;
    buffer_config.buffer_size = s_handle.ch0_src_size; //此处应是单个声道对应的buffer长度

    AudioOutInit(NULL, &buffer_config);
    AudioOutSetStoreMode(AUDIO_OUT_STORE_UNINTERLACED);
//    AudioOutSetVolume(AUDIO_OUT_ROUTE_BUFFER, 16);
#else
    buffer_config.buffer_addr = (const short *)((unsigned int)s_audio_out_buffer - 0x40000000);
    buffer_config.buffer_size = AUDIO_OUT_BUFFER_SIZE / _CHANNEL_NUMBER; //此处应是单个声道对应的buffer长度

    AudioOutInit(NULL, &buffer_config);
    AudioOutSetStoreMode(AUDIO_OUT_STORE_UNINTERLACED);
#endif

    return 0;
}

int HookProcessTick(void)
{
    //_GetUacPlaybackData(NULL);

    return 0;
}

