#include <stdio.h>
#include <string.h>
#include <autoconf.h>
#include <vsp_context.h>
#include "../common/vsp_vpa.h"
#include "../vsp_buffer.h"
#include "vsp_plc_event.h"
#include <driver/audio_out.h>
#include <driver/gpio.h>
#include <driver/dto.h>
#include "vsp_queue.h"
#include <driver/timer.h>
#include <base_addr.h>
#include <driver/delay.h>

#define _BIT_WIDTH                (sizeof(SAMPLE)*8)
#define _CHANNEL_NUMBER           2
#define AUDIO_BUFF_STORE_TIME_MS   (VSP_FRAME_LENGTH * CONFIG_VSP_FRAME_NUM_PER_CONTEXT)
#define CONTEXT_AOUT_BUFFER_SIZE (VSP_SAMPLE_RATE / 1000 * (_BIT_WIDTH / 8) * AUDIO_BUFF_STORE_TIME_MS)
#define PLAY_COUNT                6
#define AUDIO_IN_FRAME_SZIE (VSP_FRAME_LENGTH * VSP_SAMPLE_RATE* CONFIG_VSP_FRAME_NUM_PER_CONTEXT * sizeof(SAMPLE) / 1000)
#define START_PLAY_QUEUE_NUM       3

typedef struct PLAY_QUEUE
{
    unsigned int offset;
    unsigned char* buffer_addr;
}PLAY_QUEUE;

typedef struct {
    unsigned long long t0_us;
    unsigned long long t1_us;
    unsigned int t0_ain_addr;
    unsigned int t1_ain_addr;
    unsigned int ain_addr_dis;
    unsigned int ain_buffer_size;
    unsigned int t0_aout_addr;
    unsigned int t1_aout_addr;
    unsigned int aout_addr_dis;
    int ignored_dis;
    unsigned int queue_cur_num;
} LVP_AUDIO_OUT_FREQ_ADJUST;

static unsigned char play_buffer[_CHANNEL_NUMBER * PLAY_COUNT * CONTEXT_AOUT_BUFFER_SIZE]__attribute__((aligned(1024))) = {0};
static unsigned char play_queue_event_buffer[sizeof(PLAY_QUEUE)* PLAY_COUNT] ;
static VSP_QUEUE play_queue_event;
static unsigned int sample_rate = 0;
static LVP_AUDIO_OUT_FREQ_ADJUST freq_adjust = {0};
static volatile unsigned int start_play = 0;
static volatile int fisrt_play = 1;
static volatile int re_init = 0;
static volatile int index = 0;
static AUDIO_OUT_BUFFER_CONFIG buffer_config;

static int _freq_adjust(void)
{
    freq_adjust.queue_cur_num = VspQueueGetDataNum(&play_queue_event);

    if (fisrt_play == 1) {
        fisrt_play = 0;
        return 0;
    }

    freq_adjust.t1_us = get_time_us();
    freq_adjust.t1_ain_addr = AudioInGetRefSdcAddr(); // 获取ain写指正offset
    freq_adjust.t1_aout_addr = AudioOutGetSdcAddr(); // 获取aout读指针offset
    //printf("Ain Sdc:%d\n", freq_adjust.t1_ain_addr);

    if (freq_adjust.queue_cur_num <= 1){
        freq_adjust.ain_addr_dis  = (freq_adjust.ain_buffer_size + freq_adjust.t1_ain_addr - freq_adjust.t0_ain_addr) % freq_adjust.ain_buffer_size;
        if (freq_adjust.ain_addr_dis == AUDIO_IN_FRAME_SZIE) {
            freq_adjust.t0_ain_addr = freq_adjust.t1_ain_addr;
            freq_adjust.t0_aout_addr = freq_adjust.t1_aout_addr;
            return  0;
        }
    } else if (freq_adjust.queue_cur_num > 1) {

    }


    int T_us = freq_adjust.t1_us - freq_adjust.t0_us;

    freq_adjust.aout_addr_dis = (sizeof(play_buffer) / _CHANNEL_NUMBER + freq_adjust.t1_aout_addr - freq_adjust.t0_aout_addr) % (sizeof(play_buffer) / _CHANNEL_NUMBER);
    freq_adjust.ain_addr_dis  = (freq_adjust.ain_buffer_size + freq_adjust.t1_ain_addr - freq_adjust.t0_ain_addr) % freq_adjust.ain_buffer_size;
    int cur_dis = freq_adjust.ain_addr_dis - freq_adjust.aout_addr_dis; // 计算生产与消费的数据量误差

    int total_dis = freq_adjust.ignored_dis + cur_dis; // 累计误差

    if((ABS(total_dis)) <= 128) { // 累计误差比较小,无需调整
        freq_adjust.ignored_dis += cur_dis;
    } else {
        int byte_dis_per_second = total_dis * 1000000 / T_us; // 平均每秒数据量误差
        if(ABS(byte_dis_per_second/2) > 10000) {
            printf("Play Error!\n");
            while(1);
        }
        sample_rate = (sample_rate*sizeof(short) + byte_dis_per_second)/sizeof(short); // 修正平均采样率
        // 256 是计算Aout参数的固定倍数
        unsigned int dto_step = DTO_STEP_FROM_FREQ((sample_rate*256)); // 根据修正的采样率获取频率参数
        DtoSetStep(DTO_AUDIO_OUT, dto_step); // 重设频率

        freq_adjust.t0_us = freq_adjust.t1_us; // 重新计时
        freq_adjust.ignored_dis = 0; // 重新累计误差
    }

    freq_adjust.t0_ain_addr = freq_adjust.t1_ain_addr; // 更新指针
    freq_adjust.t0_aout_addr = freq_adjust.t1_aout_addr;

    return 0;
}

int VspI2sInSlavePlayerResponse(PLC_EVENT plc_event)
{
    if(re_init) {
        return -1;
    }
    PLAY_QUEUE e_queue;
    if (plc_event.event_id == DSP_PROCESS_DONE_EVENT_ID && plc_event.ctx_index > 20) {
        VSP_CONTEXT *ctx_addr;
        unsigned int ctx_size;
        unsigned context_index = plc_event.ctx_index;

        VspGetSRAMContext(context_index, &ctx_addr, &ctx_size);

        VSP_CONTEXT_HEADER *ctx_header = VspGetSRAMContextHeader();
        int frame_length       = ctx_header->frame_length * ctx_header->sample_rate / 1000;
        int context_sample_num = frame_length * ctx_header->frame_num_per_context;
        // int context_sample_size = frame_length * ctx_header->frame_num_per_context * sizeof(SAMPLE);
        int context_num_per_channel = ctx_header->frame_num_per_channel / ctx_header->frame_num_per_context;
        int channel_sample_size = frame_length * ctx_header->frame_num_per_channel * sizeof(SAMPLE);
        int current_context_index = ctx_addr->ctx_index % context_num_per_channel;
        void *current_ref_addr = ctx_header->ref_buffer + context_sample_num * current_context_index;
        void *current_out_addr = ctx_addr->out_buffer;
        freq_adjust.ain_buffer_size = channel_sample_size;

        int context_size = (ctx_header->out_buffer_size / ctx_header->out_num) / 8 * 8; // 一个通道一个context周期对应数据长度
//        void *ch0_addr = current_ref_addr + channel_sample_size * 1;
        void *ch0_addr = current_out_addr + context_size * 2;

        e_queue.offset = index * context_size;
        e_queue.buffer_addr = play_buffer + e_queue.offset;
        memcpy(e_queue.buffer_addr, DEV_TO_MCU(ch0_addr), context_size);
        if (_CHANNEL_NUMBER == 2)
            memcpy(e_queue.buffer_addr + PLAY_COUNT * CONTEXT_AOUT_BUFFER_SIZE, DEV_TO_MCU(ch0_addr + context_size), context_size);
        VspQueuePut(&play_queue_event, (const unsigned char *)&e_queue);
        index = (++index) % PLAY_COUNT;

        if (start_play == 0){
            int num = VspQueueGetDataNum(&play_queue_event);
            if(num>= 3){
                if(VspQueueGet(&play_queue_event, (unsigned char *)&e_queue)) {
                    freq_adjust.t0_ain_addr = freq_adjust.t1_ain_addr = AudioInGetRefSdcAddr();
                    printf("Fist Sdc:%d\n", AudioInGetRefSdcAddr());
                    freq_adjust.t0_us = freq_adjust.t1_us = get_time_us();
                    AudioOutPlay(AUDIO_OUT_ROUTE_BUFFER, (const short *)e_queue.offset, CONTEXT_AOUT_BUFFER_SIZE);
                }
                start_play = 1;
            }
        }
    }
    return 0;
}

static int _AudioPlayCallback(unsigned int read_addr, void *priv)
{

    unsigned long long ssss = get_time_us();
    PLAY_QUEUE e_queue;

    if(VspQueueIsEmpty(&play_queue_event)){
        printf("------------Empty\n");
        start_play = 0;
        re_init = 1;
        fisrt_play = 1;
        unsigned int dto_step = DTO_STEP_FROM_FREQ((VSP_SAMPLE_RATE*256));
        DtoSetStep(DTO_AUDIO_OUT, dto_step);
        memset(&freq_adjust, 0 ,sizeof(LVP_AUDIO_OUT_FREQ_ADJUST));
        return 0;
    }

    if(VspQueueGet(&play_queue_event, (unsigned char *)&e_queue)){
        _freq_adjust();

        AudioOutPlay(AUDIO_OUT_ROUTE_BUFFER, (const short *)e_queue.offset, CONTEXT_AOUT_BUFFER_SIZE);
    }
//    printf("%d\n", get_time_us() - ssss);
    return 0;
}

int VspI2sInSlavePlayerInit(void)
{
    // 用于获取uac下行数据
    memset((void *)&buffer_config, 0, sizeof(AUDIO_OUT_BUFFER_CONFIG));
    buffer_config.sample_rate = AUDIO_OUT_SAMPLE_RATE_48000;
    buffer_config.channel_type = (_CHANNEL_NUMBER == 2);
    buffer_config.buffer_addr = (const short *)MCU_TO_DEV(play_buffer);
    buffer_config.buffer_size = PLAY_COUNT * CONTEXT_AOUT_BUFFER_SIZE; //此处应是单个声道对应的buffer长度
    buffer_config.play_callback = _AudioPlayCallback;

    AudioOutInit(NULL, &buffer_config);
    AudioOutSetStoreMode(AUDIO_OUT_STORE_UNINTERLACED);
    VspQueueInit(&play_queue_event, play_queue_event_buffer, sizeof(PLAY_QUEUE)*PLAY_COUNT, sizeof(PLAY_QUEUE));
    sample_rate = DTO_FREQ_FROM_STEP(DtoGetStep(DTO_AUDIO_OUT)) / 256;
    printf("Audio Out Sample Rate: %d\n", sample_rate);
    printf("AUDIO_IN_FRAME_SZIE = %d\n", AUDIO_IN_FRAME_SZIE);
    return 0;
}

int VspI2sInSlavePlayerTick(void)
{
    PLAY_QUEUE e_queue;
    if(re_init) {
        printf("aout re_init\n");
        AudioOutDone();
        AudioOutInit(NULL, &buffer_config);
        AudioOutSetStoreMode(AUDIO_OUT_STORE_UNINTERLACED);
        index = 0;
        while(VspQueueGetDataNum(&play_queue_event)) {
            VspQueueGet(&play_queue_event, (unsigned char *)&e_queue);
        }
        re_init = 0;
    }
    return 0;
}


