/* Voice Signal Preprocess
 * Copyright (C) 2001-2019 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_hook_null.c
 *
 */

#include "vsp_hook.h"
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

#include <driver/i2c.h>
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


typedef struct {
    void *ch0_src_addr;
    void *ch1_src_addr;
    unsigned int   ch0_src_size;
    unsigned int   ch1_src_size;
} HOOK_HANDLE;

static HOOK_HANDLE s_handle;

//=================================================================================================


#define _CHANNEL_NUMBER           1
#define _SAMPLE_RATE               16000
#define _BIT_WIDTH                 16
#define _HOST_INT_PORT            9
#define CONFIG_CHANNEL0_OUT0      1

// 为方便双声道播放时对齐数据 AUDIO_BUFF_STORE_TIME_MS 应设为 AUDIO_BUFF_STORE_TIME_MS 的 1/2
// AUDIO_BUFF_STORE_TIME_MS 应设为context对应音频时长
// AUDIO_BUFF_STORE_TIME_MS 为uac模式配置，可在make menuconfig 的CONFIG_VSP_UAC_MODE_PLAYBACK_AUDIO_BUFF_STORE_TIME_MS选项配置
# define AUDIO_BUFF_STORE_TIME_MS   (VSP_FRAME_LENGTH * CONFIG_VSP_FRAME_NUM_PER_CONTEXT)//ms
# define AUDIO_OUT_BUFFER_SIZE (_CHANNEL_NUMBER * _SAMPLE_RATE / 1000 * (_BIT_WIDTH / 8) * AUDIO_BUFF_STORE_TIME_MS * 2)
static char s_audio_out_buffer[AUDIO_OUT_BUFFER_SIZE] __attribute__((aligned(1024))) = {0};
static unsigned int s_ping_pang = 1;

#define S_ADDR_1 0x64
static unsigned int s_i2c_bus = 0;
unsigned short s_i2c_chip = S_ADDR_1;

#define RING_BUFFER_SIZE 32
typedef struct {
    unsigned int read_head;
    unsigned int write_head;
    unsigned char data[RING_BUFFER_SIZE];
} RING_BUFFER;

static RING_BUFFER s_i2c_rx_buffer;
static RING_BUFFER s_i2c_tx_buffer;

static int _ring_buffer_len(RING_BUFFER *buffer)
{
    return buffer->write_head - buffer->read_head;
}

static unsigned char _ring_buffer_read(RING_BUFFER *buffer) // buffer->read_head 可能会溢出
{
    return _ring_buffer_len(buffer) ? buffer->data[buffer->read_head++ % RING_BUFFER_SIZE] : 0;
}

static int _ring_buffer_write(RING_BUFFER *buffer, char data)
{
    return _ring_buffer_len(buffer) < RING_BUFFER_SIZE ? buffer->data[buffer->write_head++ % RING_BUFFER_SIZE] = data : -1;
}

static void _ring_buffer_clear(RING_BUFFER *buffer)
{
    buffer->read_head = buffer->write_head;
}

int *slave_callback(struct i2c_slave_callback_param * callback_param)
{
    switch (callback_param->event) {
        case I2C_SLAVE_STOP:
            break;
        case I2C_SLAVE_RECEIVE_DATA:
    printf("a\n");
            _ring_buffer_write(&s_i2c_rx_buffer, callback_param->data);
            break;
        case I2C_SLAVE_REQUESTED_DATA:
    printf("b\n");
            if (_ring_buffer_len(&s_i2c_tx_buffer) >= 0)
                callback_param->data = _ring_buffer_read(&s_i2c_tx_buffer);
            break;

        default:
            break;
    }
    return 0;
}




int HookEventResponse(PLC_EVENT plc_event)
{
    if (plc_event.event_id >= 100) {
        GpioSetDirection(_HOST_INT_PORT, GPIO_DIRECTION_OUTPUT);
        GpioSetLevel(_HOST_INT_PORT, GPIO_LEVEL_LOW);
    } else {
        GpioSetDirection(_HOST_INT_PORT, GPIO_DIRECTION_OUTPUT);
        GpioSetLevel(_HOST_INT_PORT, GPIO_LEVEL_HIGH);
    }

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
        void *current_out_addr = ctx_addr->out_buffer;
        int   play_size = (ctx_header->out_buffer_size / ctx_header->out_num) / 8 * 8; // 一个通道一个context周期对应数据长度

#if (_CHANNEL_NUMBER == 1)
# ifdef CONFIG_CHANNEL0_OUT0
        void *ch0_addr = current_out_addr + play_size * 0;
# endif
# ifdef CONFIG_CHANNEL0_OUT1
        void *ch0_addr = current_out_addr + play_size * 1;
# endif

        void *ch0_offset = ch0_addr - s_handle.ch0_src_addr;
        AudioOutPlay(AUDIO_OUT_ROUTE_BUFFER, ch0_offset, play_size);
#else
# ifdef CONFIG_CHANNEL1_OUT0
        void *ch1_addr = current_out_addr + play_size * 0;
# endif
# ifdef CONFIG_CHANNEL1_OUT1
        void *ch1_addr = current_out_addr + play_size * 1;
# endif

        memcpy(s_audio_out_buffer + (s_ping_pang * play_size), DEV_TO_MCU(ch0_addr), play_size);
        memcpy(s_audio_out_buffer + (AUDIO_OUT_BUFFER_SIZE / 2) + (s_ping_pang * play_size), DEV_TO_MCU(ch1_addr), play_size);

        AudioOutPlay(AUDIO_OUT_ROUTE_BUFFER, s_ping_pang * play_size, play_size); // 双声道播放时，偏移地址和数据量依然按单声道计算
        s_ping_pang = s_ping_pang ? 0 : 1;
#endif
    }
    return 0;
}



static int _AudioPlayCallback(unsigned int read_addr, void *priv)
{
//    AudioOutPlay(AUDIO_OUT_ROUTE_BUFFER, 0, AUDIO_OUT_BUFFER_SIZE);
    return 0;
}

static unsigned int s_audio_out_handle;

int HookProcessInit(void)
{

    AUDIO_OUT_BUFFER_CONFIG buffer_config;
    memset((void *)&buffer_config, 0, sizeof(AUDIO_OUT_BUFFER_CONFIG));
    buffer_config.sample_rate = AUDIO_OUT_SAMPLE_RATE_16000;
    buffer_config.channel_type = _CHANNEL_NUMBER == 2;
    VSP_CONTEXT_HEADER *ctx_header = VspGetSRAMContextHeader();


#if (_CHANNEL_NUMBER == 1)
    s_handle.ch0_src_addr = ctx_header->ctx_buffer;
    s_handle.ch0_src_size = (ctx_header->ctx_size * ctx_header->ctx_num + 1023) / 1024 * 1024;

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


    printf("I2C Slave test1 0x%x\n", S_ADDR_1);
    gx_i2c_slave_open(s_i2c_bus, S_ADDR_1, slave_callback);

    return 0;
}

int HookProcessTick(void)
{
    while (_ring_buffer_len(&s_i2c_rx_buffer)) {
        unsigned char cc =  _ring_buffer_read(&s_i2c_rx_buffer);
        printf("%c\n", cc);

        _ring_buffer_write(&s_i2c_tx_buffer, cc);
    }

    return 0;
}

