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


#define _CTX_NUM_OF_CHANNEL (CONFIG_VSP_SRAM_FRAME_NUM_PER_CHANNEL / CONFIG_VSP_FRAME_NUM_PER_CONTEXT)
#define _CTX_SINGLE_SIZE (VSP_FRAME_SIZE * CONFIG_VSP_FRAME_NUM_PER_CONTEXT * sizeof(SAMPLE))  // 一个context周期单通道数据量
#define _CTX_SINGLE_NUM  (VSP_FRAME_SIZE * CONFIG_VSP_FRAME_NUM_PER_CONTEXT)                   // 一个context周期单通道样点数

#define _MIC_BUFFER_SIZE (VSP_FRAME_SIZE * CONFIG_VSP_SRAM_FRAME_NUM_PER_CHANNEL * CONFIG_MIC_ARRAY_MIC_NUM * sizeof(SAMPLE))
#define _REF_BUFFER_SIZE (VSP_FRAME_SIZE * CONFIG_VSP_SRAM_FRAME_NUM_PER_CHANNEL * CONFIG_MIC_ARRAY_REF_NUM * sizeof(SAMPLE))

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

static unsigned char play_queue_event_buffer[sizeof(PLAY_QUEUE)* PLAY_COUNT] ;
static VSP_QUEUE play_queue_event;
static unsigned int sample_rate = 0;
static LVP_AUDIO_OUT_FREQ_ADJUST freq_adjust = {0};
static volatile unsigned int start_play = 0;
static volatile int fisrt_play = 1;
static volatile int re_init = 0;
static AUDIO_OUT_BUFFER_CONFIG buffer_config;

static int _freq_adjust(void)
{
    freq_adjust.queue_cur_num = VspQueueGetDataNum(&play_queue_event);

    if (fisrt_play == 1) {
        fisrt_play = 0;
        return 0;
    }

    freq_adjust.t1_us = get_time_us();
    freq_adjust.t1_ain_addr = AudioInGetRefSdcAddr(); // 获取ain写指针offset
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

    VSP_CONTEXT_HEADER *ctx_header = VspGetSRAMContextHeader();
    freq_adjust.aout_addr_dis = ((ctx_header->mic_buffer_size / _CHANNEL_NUMBER + freq_adjust.t1_aout_addr - freq_adjust.t0_aout_addr) % (ctx_header->mic_buffer_size / _CHANNEL_NUMBER));
    freq_adjust.ain_addr_dis  = (freq_adjust.ain_buffer_size + freq_adjust.t1_ain_addr - freq_adjust.t0_ain_addr) % freq_adjust.ain_buffer_size;
    int cur_dis = freq_adjust.ain_addr_dis - freq_adjust.aout_addr_dis; // 计算生产与消费的数据量误差

    int total_dis = freq_adjust.ignored_dis + cur_dis; // 累计误差


    int bias = 1;

//    printf("%d %d %d %d %d\n", freq_adjust.aout_addr_dis, freq_adjust.ain_addr_dis, cur_dis, total_dis, T_us);
    if((ABS(total_dis)) <= 128) { // 累计误差比较小,无需调整
        freq_adjust.ignored_dis += cur_dis;
    } else {
        int byte_dis_per_second = total_dis * 1000000 / T_us; // 平均每秒数据量误差
        if(ABS(byte_dis_per_second/2) > 10000) {
            printf("Play Error!\n");
            while(1);
        }
        sample_rate = (sample_rate*sizeof(short) + byte_dis_per_second + ABS(cur_dis)/cur_dis * bias * sizeof(short))/sizeof(short); // 修正平均采样率
//        printf("%d %d %d %d %d\n", sample_rate, byte_dis_per_second, total_dis, T_us, cur_dis);
        // 256 是计算Aout参数的固定倍数
        unsigned int dto_step = DTO_STEP_FROM_FREQ((sample_rate*256)); // 根据修正的采样率获取频率参数
        DtoSetStep(DTO_AUDIO_OUT, dto_step); // 重设频率

        freq_adjust.t0_us = freq_adjust.t1_us; // 重新计时
//        freq_adjust.ignored_dis = 0; // 重新累计误差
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
    if (plc_event.event_id == DSP_PROCESS_DONE_EVENT_ID) {
        int   current_context_index     = plc_event.ctx_index % _CTX_NUM_OF_CHANNEL;
        freq_adjust.ain_buffer_size     = _CTX_NUM_OF_CHANNEL * _CTX_SINGLE_SIZE;

        e_queue.offset = _CTX_SINGLE_SIZE * current_context_index;
        VspQueuePut(&play_queue_event, (const unsigned char *)&e_queue);

        if (start_play == 0){
            int num = VspQueueGetDataNum(&play_queue_event);
            if(num>= START_PLAY_QUEUE_NUM){
                if(VspQueueGet(&play_queue_event, (unsigned char *)&e_queue)) {
                    freq_adjust.t0_ain_addr = freq_adjust.t1_ain_addr = AudioInGetRefSdcAddr();
                    freq_adjust.t0_aout_addr = e_queue.offset; // 获取aout读指针offset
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
    VSP_CONTEXT *ctx_addr;
    unsigned int ctx_size;
    unsigned context_index = 0;

    VspGetSRAMContext(context_index, &ctx_addr, &ctx_size);

    VSP_CONTEXT_HEADER *ctx_header = VspGetSRAMContextHeader();

    // 用于获取uac下行数据
    memset((void *)&buffer_config, 0, sizeof(AUDIO_OUT_BUFFER_CONFIG));
    buffer_config.sample_rate = AUDIO_OUT_SAMPLE_RATE_48000;
    buffer_config.channel_type = (_CHANNEL_NUMBER == 2);
    buffer_config.buffer_addr = (const short *)ctx_header->mic_buffer;
//    buffer_config.buffer_addr = (const short *)ctx_header->ref_buffer;
    buffer_config.buffer_size = ctx_header->mic_buffer_size / ctx_header->mic_num; //此处应是单个声道对应的buffer长度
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
        while(VspQueueGetDataNum(&play_queue_event)) {
            VspQueueGet(&play_queue_event, (unsigned char *)&e_queue);
        }
        re_init = 0;
    }
    return 0;
}


