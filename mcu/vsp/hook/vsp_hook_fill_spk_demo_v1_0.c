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

//=================================================================================================

#define CTX_SINGLE_SIZE (VSP_FRAME_SIZE * CONFIG_VSP_FRAME_NUM_PER_CONTEXT * sizeof(SAMPLE))  // 一个context周期单通道数据量

static unsigned char *uac_data_buffer = NULL;

int HookEventResponse(PLC_EVENT plc_event)
{

    if (plc_event.event_id == DSP_PROCESS_DONE_EVENT_ID && plc_event.ctx_index > 20) {
        VSP_CONTEXT *ctx_addr;
        unsigned int ctx_size;
        unsigned context_index = plc_event.ctx_index;

#ifdef CONFIG_VSP_BUFFER_HAS_SRAM_CTX
        VspGetSRAMContext(context_index, &ctx_addr, &ctx_size);
        VSP_CONTEXT_HEADER *ctx_header = VspGetSRAMContextHeader();
#else
        VspGetDDRContext(context_index, &ctx_addr, &ctx_size);
        VSP_CONTEXT_HEADER *ctx_header = VspGetDDRContextHeader();
#endif
        int frame_length            = ctx_header->frame_length * ctx_header->sample_rate / 1000;
        int context_sample_num      = frame_length * ctx_header->frame_num_per_context;
        int context_sample_size     = frame_length * ctx_header->frame_num_per_context * sizeof(SAMPLE);
        int context_num_per_channel = ctx_header->frame_num_per_channel / ctx_header->frame_num_per_context;
        int channel_sample_size     = frame_length * ctx_header->frame_num_per_channel * sizeof(SAMPLE);
        int current_context_index   = ctx_addr->ctx_index % context_num_per_channel;
        int prev_context_index      = (ctx_addr->ctx_index - 1) % context_num_per_channel;
        void *current_mic_addr      = ctx_header->mic_buffer + context_sample_num * current_context_index;
        void *current_ref_addr      = ctx_header->ref_buffer + context_sample_num * current_context_index;
        void *current_out_addr      = ctx_addr->out_buffer;
        short *current_spk_addr     = ctx_header->spk_buffer + context_sample_num * prev_context_index;
        int   play_size = (ctx_header->out_buffer_size / ctx_header->out_num) / 8 * 8; // 一个通道一个context周期对应数据长度
#ifdef CONFIG_FUNCTION_FILL_SPK_CHANNEL_0
# ifdef CONFIG_FILL_SPK_CHANNEL0_OUT0
        void *ch0_addr = current_out_addr + play_size * 0;
# endif

# ifdef CONFIG_FILL_SPK_CHANNEL0_OUT1
        void *ch0_addr = current_out_addr + play_size * 1;
# endif

# ifdef CONFIG_FILL_SPK_CHANNEL0_OUT2
        void *ch0_addr = current_out_addr + play_size * 2;
# endif

# ifdef CONFIG_FILL_SPK_CHANNEL0_OUT3
        void *ch0_addr = current_out_addr + play_size * 3;
# endif

# ifdef CONFIG_FILL_SPK_CHANNEL0_OUT4
        void *ch0_addr = current_out_addr + play_size * 4;
# endif

# ifdef CONFIG_FILL_SPK_CHANNEL0_OUT5
        void *ch0_addr = current_out_addr + play_size * 5;
# endif

# ifdef CONFIG_FILL_SPK_CHANNEL0_REF0
        void *ch0_addr = current_ref_addr + channel_sample_size * 0;
# endif
# ifdef CONFIG_FILL_SPK_CHANNEL0_REF1
        void *ch0_addr = current_ref_addr + channel_sample_size * 1;
# endif

# ifdef CONFIG_FILL_SPK_CHANNEL0_MIC0
        void *ch0_addr = current_mic_addr + channel_sample_size * 0;
# endif
# ifdef CONFIG_FILL_SPK_CHANNEL0_MIC1
        void *ch0_addr = current_mic_addr + channel_sample_size * 1;
# endif
# ifdef CONFIG_FILL_SPK_CHANNEL0_MIC2
        void *ch0_addr = current_mic_addr + channel_sample_size * 2;
# endif
# ifdef CONFIG_FILL_SPK_CHANNEL0_MIC3
        void *ch0_addr = current_mic_addr + channel_sample_size * 3;
# endif
# ifdef CONFIG_FILL_SPK_CHANNEL0_UAC
        static unsigned char *tmp_addr  = NULL;
            void *ch0_addr = NULL;
        if (tmp_addr != uac_data_buffer) {
            tmp_addr  = uac_data_buffer;
            ch0_addr = uac_data_buffer;
        }
# endif

        if (ch0_addr)
            memcpy(DEV_TO_MCU(current_spk_addr), ch0_addr, CTX_SINGLE_SIZE);
#endif

#ifdef CONFIG_FUNCTION_FILL_SPK_CHANNEL_1
# ifdef CONFIG_FILL_SPK_CHANNEL1_OUT0
        void *ch1_addr = current_out_addr + play_size * 0;
# endif

# ifdef CONFIG_FILL_SPK_CHANNEL1_OUT1
        void *ch1_addr = current_out_addr + play_size * 1;
# endif

# ifdef CONFIG_FILL_SPK_CHANNEL1_OUT2
        void *ch1_addr = current_out_addr + play_size * 2;
# endif

# ifdef CONFIG_FILL_SPK_CHANNEL1_OUT3
        void *ch1_addr = current_out_addr + play_size * 3;
# endif

# ifdef CONFIG_FILL_SPK_CHANNEL1_OUT4
        void *ch1_addr = current_out_addr + play_size * 4;
# endif

# ifdef CONFIG_FILL_SPK_CHANNEL1_OUT5
        void *ch1_addr = current_out_addr + play_size * 5;
# endif

# ifdef CONFIG_FILL_SPK_CHANNEL1_REF0
        void *ch1_addr = current_ref_addr + channel_sample_size * 0;
# endif
# ifdef CONFIG_FILL_SPK_CHANNEL1_REF1
        void *ch1_addr = current_ref_addr + channel_sample_size * 1;
# endif

# ifdef CONFIG_FILL_SPK_CHANNEL1_MIC0
        void *ch1_addr = current_mic_addr += channel_sample_size * 0;
# endif
# ifdef CONFIG_FILL_SPK_CHANNEL1_MIC1
        void *ch1_addr = current_mic_addr += channel_sample_size * 1;
# endif
# ifdef CONFIG_FILL_SPK_CHANNEL1_MIC2
        void *ch1_addr = current_mic_addr += channel_sample_size * 2;
# endif
# ifdef CONFIG_FILL_SPK_CHANNEL1_MIC3
        void *ch1_addr = current_mic_addr += channel_sample_size * 3;
# endif

        if (ch1_addr)
        memcpy(DEV_TO_MCU(current_spk_addr + CTX_SINGLE_SIZE), ch1_addr, CTX_SINGLE_SIZE);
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

    if (pos_w < CTX_SINGLE_SIZE) {
        uac_data_buffer =  ((unsigned char *)buff) + CTX_SINGLE_SIZE;
    } else {
        uac_data_buffer =  (unsigned char *)buff;
    }
    return 0;
}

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

    return 0;
}

int HookProcessTick(void)
{
    //_GetUacPlaybackData(NULL);

    return 0;
}

