#include <autoconf.h>
#include <stdio.h>
#include <string.h>
#include <base_addr.h>
#include <driver/spi_flash.h>
#include "vsp_queue.h"
#include "vsp_mp3_player.h"

#if defined (CONFIG_VSP_ENABLE_MP3DECODER_HELIX)
#include <mp3dec.h>
#include <mp3common.h>
#define LOG_TAG "[HELIX_MP3_PLAYER]"
#elif defined (CONFIG_VSP_ENABLE_MP3DECODER_MAD)
#include <mad.h>
#define LOG_TAG "[MAD_MP3_PLAYER]"
#endif

// 调试开关：设置为 1 启用详细日志
#define MP3_DEBUG_LOG 0

#if MP3_DEBUG_LOG
#define MP3_DBG(fmt, ...) printf(LOG_TAG fmt, ##__VA_ARGS__)
#else
#define MP3_DBG(fmt, ...) do {} while(0)
#endif

PLAYER_HANDLE *s_player_handle;

typedef struct {
    unsigned int decode_pcm_size;
    unsigned int aout_play_pcm_size;
} PLAY_CONTROL;
volatile PLAY_CONTROL g_play_control={0};

//=================================================================================================
// Decode MP3
#define MP3_PLAY_BUFFER_BLOCKS  10
#define MP3_BUFFER_SIZE CONFIG_VSP_VOICE_PLAYER_MP3_FRAME_SIZE
#define PCM_BUFFER_SIZE CONFIG_VSP_VOICE_PLAYER_WAV_FRAME_SIZE
typedef struct {
#if defined (CONFIG_VSP_ENABLE_MP3DECODER_HELIX)
    unsigned char mp3_buffer[MP3_BUFFER_SIZE * 2] __attribute__((aligned(8)));
#elif defined (CONFIG_VSP_ENABLE_MP3DECODER_MAD)
    unsigned char mp3_buffer[MP3_BUFFER_SIZE * 2 + MAD_BUFFER_GUARD] __attribute__((aligned(8)));
#endif
    unsigned char pcm_buffer[PCM_BUFFER_SIZE * MP3_PLAY_BUFFER_BLOCKS] __attribute__((aligned(8)));
    unsigned int sample_rate;// The sample rate of mp3
    unsigned int mp3_size;   // The length of mp3
    unsigned int pcm_size;   // The length of pcm
    unsigned int index;      // Decode index
    unsigned int mp3_offset; // The mp3 offset address in flash
    unsigned int read_size;  // The data size that is decoded
    unsigned int frame_size; // Decode frame size
    unsigned int remain_size; // The remain size of mp3 buffer
    unsigned char *dec_ptr; // The decode pointer
} MP3_INFO;
static MP3_INFO g_mp3_info;

static void _LoadMp3Data(unsigned int flash_offset, unsigned char *mp3_buffer, unsigned int mp3_size)
{
    SpiFlashRead(flash_offset, mp3_buffer, mp3_size);
}

#if defined (CONFIG_VSP_ENABLE_MP3DECODER_HELIX)
#define TASK_QUEUE_BUFFER_SIZE  10

typedef struct {
    unsigned int offset;
} AOUT_UPDATE_DATA;
static AOUT_UPDATE_DATA s_aout_update_queue_buffer[TASK_QUEUE_BUFFER_SIZE];
static VSP_QUEUE s_aout_update_queue;

static HMP3Decoder decoder;
static unsigned int frame_page_index = 0;
static unsigned int write_ptr = 0;
static short decode_buffer[1152 * 2];  // Max samples per frame * max channels
static int g_aout_inited = 0;

static int _VspMp3PlayerAudioOutCallback(unsigned int sdc_addr, void *priv)
{
    s_player_handle->status = 1;
    g_play_control.aout_play_pcm_size += PCM_BUFFER_SIZE;

    AOUT_UPDATE_DATA aout_play_data = {0};
    if (VspQueueGet(&s_aout_update_queue, (unsigned char*)&aout_play_data)) {
        AudioOutPlay(AUDIO_OUT_ROUTE_BUFFER, (short *)aout_play_data.offset, PCM_BUFFER_SIZE);
        // printf("ppp %d %d %d\n", (short *)aout_play_data.offset, sdc_addr, VspQueueGetDataNum(&s_aout_update_queue));
    } else {
        s_player_handle->status = 0;
        MP3_DBG("play data empty!\n");
    }

    return 0;
}

static int _VspMp3PlayerAudioOutOverCallback(void *priv)
{
    s_player_handle->status = 0;
    printf(LOG_TAG"aout over!\n");
    return 0;
}

int VspVoicePlayerInitMp3(PLAYER_HANDLE *player_handle)
{
    s_player_handle = player_handle;
    memset((void *)&g_play_control, 0, sizeof(PLAY_CONTROL));
    VspQueueInit(&s_aout_update_queue, (unsigned char *)&s_aout_update_queue_buffer[0], sizeof(AOUT_UPDATE_DATA)*TASK_QUEUE_BUFFER_SIZE, sizeof(AOUT_UPDATE_DATA));

    return 0;
}

int VspVoicePlayerProcMp3(int mp3_offset, unsigned int mp3_size)
{
    if (!mp3_size) return 0;

    if (decoder) {
        MP3FreeDecoder(decoder);
        decoder = NULL;
    }

    memset(&g_mp3_info, 0, sizeof(MP3_INFO));
    g_mp3_info.mp3_size   = mp3_size;
    g_mp3_info.pcm_size   = 0;
    g_mp3_info.index      = 0;
    g_mp3_info.mp3_offset = mp3_offset;
    g_mp3_info.read_size  = 0;
    g_mp3_info.frame_size = MP3_BUFFER_SIZE;
    g_mp3_info.remain_size = 0;  // 初始化为 0
    g_mp3_info.dec_ptr = g_mp3_info.mp3_buffer;  // 初始化指针
    frame_page_index = 0;
    write_ptr = 0;
    g_aout_inited = 0;
    s_player_handle->status = 0;

    printf(LOG_TAG"Init MP3 player: offset=0x%x, size=%d, frame_size=%d\n",
           mp3_offset, mp3_size, MP3_BUFFER_SIZE);

    decoder = MP3InitDecoder();
    if (!decoder) {
        printf(LOG_TAG"MP3InitDecoder failed\n");
        return -1;
    }

    VspQueueInit(&s_aout_update_queue, (unsigned char *)&s_aout_update_queue_buffer[0], sizeof(AOUT_UPDATE_DATA)*TASK_QUEUE_BUFFER_SIZE, sizeof(AOUT_UPDATE_DATA));
    memset((void *)&g_play_control, 0, sizeof(PLAY_CONTROL));
    return 0;
}

int VspVoicePlayerPlayMp3ByFrame(void)
{
    // 计算剩余的MP3数据大小
    int remain_mp3_size = g_mp3_info.mp3_size - g_mp3_info.read_size;
    if (remain_mp3_size > 0) { // 如果还有剩余的MP3数据
        // 改进：确保缓冲区至少有足够的数据来解码一帧
        if (g_mp3_info.remain_size < MP3_BUFFER_SIZE) {
            // 将剩余数据移到缓冲区开始位置
            if (g_mp3_info.remain_size > 0 && g_mp3_info.dec_ptr != g_mp3_info.mp3_buffer) {
                MP3_DBG("Moving %d bytes to buffer start\n", g_mp3_info.remain_size);
                memmove(g_mp3_info.mp3_buffer, g_mp3_info.dec_ptr, g_mp3_info.remain_size);
            }
            g_mp3_info.dec_ptr = g_mp3_info.mp3_buffer;

            // 计算需要加载的数据量
            int load_size = MP3_BUFFER_SIZE * 2 - g_mp3_info.remain_size;
            if (load_size > remain_mp3_size) {
                load_size = remain_mp3_size;
            }

            if (load_size > 0) {
                MP3_DBG("Loading %d bytes from flash, offset=0x%x\n",
                        load_size, g_mp3_info.mp3_offset + g_mp3_info.read_size);
                _LoadMp3Data(g_mp3_info.mp3_offset + g_mp3_info.read_size,
                            g_mp3_info.mp3_buffer + g_mp3_info.remain_size,
                            load_size);
                g_mp3_info.read_size += load_size;
                g_mp3_info.remain_size += load_size;
                MP3_DBG("After load: remain_size=%d, read_size=%d/%d\n",
                        g_mp3_info.remain_size, g_mp3_info.read_size, g_mp3_info.mp3_size);
            }
        }
    }

    int remain = VspQueueGetDataNum(&s_aout_update_queue);
    if (g_mp3_info.remain_size > 0 && remain < TASK_QUEUE_BUFFER_SIZE/2) {
        // Look for sync word to find the next frame
        int offset = MP3FindSyncWord(g_mp3_info.dec_ptr, g_mp3_info.remain_size);
        if (offset < 0) {
            // 找不到同步字，可能需要更多数据
            if (remain_mp3_size > 0) {
                // 还有数据可读，继续加载
                MP3_DBG("No sync word found, need more data. remain_size=%d\n", g_mp3_info.remain_size);
                g_mp3_info.remain_size = 0; // 强制加载更多数据
                return 0;
            } else {
                // 没有更多数据了，可能是文件结束
                printf(LOG_TAG"No sync word found, end of file\n");
                return -1;
            }
        }

        // 跳过无效数据到同步字位置
        if (offset > 0) {
            MP3_DBG("Skipping %d bytes to sync word\n", offset);
            g_mp3_info.dec_ptr += offset;
            g_mp3_info.remain_size -= offset;
        }

        // 保存解码前的状态用于调试
        int remain_size_before = g_mp3_info.remain_size;

        // Decode the MP3 frame
        // 注意：useSize 参数设为 0 让解码器自动处理帧大小
        // unsigned int decode_start_time = get_time_ms();
        int err = MP3Decode(decoder, &g_mp3_info.dec_ptr, (int *)&g_mp3_info.remain_size, decode_buffer, 0);
        // unsigned int decode_time = get_time_ms() - decode_start_time;

        if (err) {
            printf(LOG_TAG"Error decoding MP3 frame: %d, remain_before=%d, remain_after=%d, consumed=%d\n",
                   err, remain_size_before, g_mp3_info.remain_size,
                   remain_size_before - g_mp3_info.remain_size);

            // 错误处理：尝试跳过当前帧继续解码
            if (g_mp3_info.remain_size > 0) {
                g_mp3_info.dec_ptr++;
                g_mp3_info.remain_size--;
            }
            return 0;  // 不返回错误，继续尝试
        }

        g_mp3_info.index++;

        #if 0
        printf("%d %d Decode: %d bytes %d ms, remain=%d\n", g_mp3_info.index, g_mp3_info.pcm_size, \
        remain_size_before - g_mp3_info.remain_size, decode_time, g_mp3_info.remain_size);
        #endif

        MP3FrameInfo frameInfo;
        // Get frame information
        MP3GetLastFrameInfo(decoder, &frameInfo);

        // 验证帧信息的有效性
        if (frameInfo.outputSamps <= 0 || frameInfo.outputSamps > MAX_NSAMP * MAX_NCHAN) {
            printf(LOG_TAG"Invalid frame info: outputSamps=%d\n", frameInfo.outputSamps);
            return 0;
        }

        if (frameInfo.nChans <= 0 || frameInfo.nChans > 2) {
            printf(LOG_TAG"Invalid frame info: nChans=%d\n", frameInfo.nChans);
            return 0;
        }

    #if 0
        printf("=====================\n");
        printf("Decode Bytes: %d\n", remain_size_before - g_mp3_info.remain_size);
        printf("bitrate: %d\n", frameInfo.bitrate);
        printf("nChans: %d\n", frameInfo.nChans);
        printf("samprate: %d\n", frameInfo.samprate);
        printf("bitsPerSample: %d\n", frameInfo.bitsPerSample);
        printf("outputSamps: %d\n", frameInfo.outputSamps);
        printf("layer: %d\n", frameInfo.layer);
        printf("version: %d\n", frameInfo.version);
        printf("read_size: %d\n", g_mp3_info.read_size);
        printf("mp3_size: %d\n", g_mp3_info.mp3_size);
        printf("mp3_offset: %d\n", g_mp3_info.mp3_offset);
        printf("index: %d\n", g_mp3_info.index);
        printf("remain_size: %d\n", g_mp3_info.remain_size);
    #endif

        unsigned int samples = frameInfo.outputSamps;
        unsigned int channels = frameInfo.nChans;
        short *decode_buffer_ptr = decode_buffer;

        short *pcm_buffer = (short *)g_mp3_info.pcm_buffer;

        if (!g_aout_inited) {
            int aout_sample_rate = 0;
            g_mp3_info.sample_rate = frameInfo.samprate;
            if (8000 == g_mp3_info.sample_rate)       aout_sample_rate = AUDIO_OUT_SAMPLE_RATE_8000;
            else if (11025 == g_mp3_info.sample_rate) aout_sample_rate = AUDIO_OUT_SAMPLE_RATE_11025;
            else if (16000 == g_mp3_info.sample_rate) aout_sample_rate = AUDIO_OUT_SAMPLE_RATE_16000;
            else if (22050 == g_mp3_info.sample_rate) aout_sample_rate = AUDIO_OUT_SAMPLE_RATE_22050;
            else if (24000 == g_mp3_info.sample_rate) aout_sample_rate = AUDIO_OUT_SAMPLE_RATE_24000;
            else if (32000 == g_mp3_info.sample_rate) aout_sample_rate = AUDIO_OUT_SAMPLE_RATE_32000;
            else if (44100 == g_mp3_info.sample_rate) aout_sample_rate = AUDIO_OUT_SAMPLE_RATE_44100;
            else if (48000 == g_mp3_info.sample_rate) aout_sample_rate = AUDIO_OUT_SAMPLE_RATE_48000;
            else {
                printf (LOG_TAG"Don't support this sample_rate:%d\n", g_mp3_info.sample_rate);
                return -1;
            }

            printf (LOG_TAG"[mp3] sample_rate:%d[%d], channels:%d, outputSamps:%d\n",
                    frameInfo.samprate, aout_sample_rate, frameInfo.nChans, frameInfo.outputSamps);
            AUDIO_OUT_BUFFER_CONFIG buffer_config = {
                .sample_rate = aout_sample_rate,
                .channel_type = channels <= 1 ? AUDIO_OUT_CHANNEL_MONO : AUDIO_OUT_CHANNEL_STEREO,
                .buffer_addr = (const short *)MCU_TO_DEV(g_mp3_info.pcm_buffer),
                .buffer_size = PCM_BUFFER_SIZE * MP3_PLAY_BUFFER_BLOCKS,
                .play_callback = _VspMp3PlayerAudioOutCallback,
                .play_over_callback = _VspMp3PlayerAudioOutOverCallback
            };
            AudioOutInit(NULL, &buffer_config);
            AudioOutSetVolume(AUDIO_OUT_ROUTE_BUFFER, s_player_handle->volume);
            AudioOutSetMute(AUDIO_OUT_ROUTE_BUFFER, s_player_handle->mute);
            g_aout_inited = 1;
        }

        // 计算缓冲区最大容量（以 short 为单位）
        int pcm_buffer_max = PCM_BUFFER_SIZE * MP3_PLAY_BUFFER_BLOCKS / 2;

        while (samples--) {
            pcm_buffer[write_ptr++] = *decode_buffer_ptr++;
            g_mp3_info.pcm_size += 2;

            if (channels == 2) {
                pcm_buffer[write_ptr++] = *decode_buffer_ptr++;
                g_mp3_info.pcm_size += 2;
            }

            if (write_ptr >= pcm_buffer_max) {
                write_ptr = 0;
            }

            if (g_mp3_info.pcm_size > (frame_page_index + 1) * PCM_BUFFER_SIZE) {
                AOUT_UPDATE_DATA aout_play_data = {
                        .offset = frame_page_index%MP3_PLAY_BUFFER_BLOCKS*PCM_BUFFER_SIZE};
                // printf("#p aout: %d %d\n", aout_play_data.offset, write_ptr);
                VspQueuePut(&s_aout_update_queue, (unsigned char*)&aout_play_data);

                if(frame_page_index >= 1) {
                    int remain = VspQueueGetDataNum(&s_aout_update_queue);
                    // printf("remain %d\n", remain);
                    if (remain > 1 && s_player_handle->status == 0) { //如果播放队列里面超过1帧，说明 aout 的数据已经播放完成，需要手动重新播放
                        AOUT_UPDATE_DATA aout_play_data = {0};
                        VspQueueGet(&s_aout_update_queue, (unsigned char *)&aout_play_data);
                        AudioOutPlay(AUDIO_OUT_ROUTE_BUFFER, (short *)aout_play_data.offset, PCM_BUFFER_SIZE);
                        s_player_handle->status = 1;
                        printf(LOG_TAG"start frame_page_index:%d %d remain %d\n", \
                            frame_page_index, g_mp3_info.pcm_size, remain);
                    }
                }
                frame_page_index++;
                // printf("frame_page_index:%d %d write_ptr:%d\n", frame_page_index, g_mp3_info.pcm_size, write_ptr);

                g_play_control.decode_pcm_size += PCM_BUFFER_SIZE;
            }

            if (g_mp3_info.read_size == g_mp3_info.mp3_size && g_mp3_info.remain_size == 0 && samples == 0) {
                // 计算当前这 1024 字节的块里，还差多少字节没填满
                int current_block_remain = PCM_BUFFER_SIZE - (g_mp3_info.pcm_size % PCM_BUFFER_SIZE);

                // 如果 current_block_remain == PCM_BUFFER_SIZE，说明上一包刚好是对齐填满的，无需补 0
                if (current_block_remain > 0 && current_block_remain < PCM_BUFFER_SIZE) {
                    MP3_DBG("#end padding: %d bytes\n", current_block_remain);
                    // 1. 安全补 0：逐个 sample 填充静音数据，兼顾环形缓冲区的回绕
                    int pad_samples = current_block_remain / 2;
                    while (pad_samples--) {
                        pcm_buffer[write_ptr++] = 0;
                        g_mp3_info.pcm_size += 2;
                        if (write_ptr >= pcm_buffer_max) {
                            write_ptr = 0; // 处理环形回绕
                        }
                    }
                }

                AOUT_UPDATE_DATA aout_play_data = {
                        .offset = frame_page_index%MP3_PLAY_BUFFER_BLOCKS*PCM_BUFFER_SIZE};
                VspQueuePut(&s_aout_update_queue, (unsigned char*)&aout_play_data);
                printf(LOG_TAG"MP3 decoding completed\n");
            }
        }
    }

    return 0;
}

void VspVoicePlayerStopMp3(void)
{
    printf (LOG_TAG"[mp3] stop\n");
    memset(&g_mp3_info, 0, sizeof(g_mp3_info));
    memset(&s_aout_update_queue_buffer, 0, sizeof(s_aout_update_queue_buffer));
    g_aout_inited = 0;
    if (decoder) {
        MP3FreeDecoder(decoder);
        decoder = NULL;
    }
    // memset(&s_aout_update_queue, 0, sizeof(s_aout_update_queue));
}

#elif defined (CONFIG_VSP_ENABLE_MP3DECODER_MAD)
int mad_init(struct mad_decoder *decoder);
enum mad_flow mad_load_input_data(struct mad_decoder *decoder);
int mad_decode(struct mad_decoder *decoder);
int mad_done(struct mad_decoder *decoder);

typedef struct {
    unsigned int data;
} MP3_INPUT_DATA;
#define TASK_QUEUE_BUFFER_SIZE 5
static MP3_INPUT_DATA s_load_input_data_queue_buffer[TASK_QUEUE_BUFFER_SIZE];
static VSP_QUEUE s_load_input_data_queue;

typedef struct {
    unsigned int data;
} MP3_DECODE_DATA;
static MP3_DECODE_DATA s_decode_queue_buffer[TASK_QUEUE_BUFFER_SIZE];
static VSP_QUEUE s_decode_data_queue;

typedef struct {
    unsigned int offset;
} AOUT_UPDATE_DATA;
static AOUT_UPDATE_DATA s_aout_update_queue_buffer[TASK_QUEUE_BUFFER_SIZE];
static VSP_QUEUE s_aout_update_queue;

typedef struct {
    unsigned int data;
} AOUT_PLAY_DATA;
static AOUT_PLAY_DATA s_aout_play_queue_buffer[TASK_QUEUE_BUFFER_SIZE];
static VSP_QUEUE s_aout_play_queue;

struct mad_decoder decoder;

static int _VspMp3PlayerAudioOutCallback(unsigned int sdc_addr, void *priv)
{
    s_player_handle->status = 1;
    g_play_control.aout_play_pcm_size += PCM_BUFFER_SIZE;

    AOUT_UPDATE_DATA aout_play_data = {0};
    if (VspQueueGet(&s_aout_update_queue, (unsigned char*)&aout_play_data)) {
        AudioOutPlay(AUDIO_OUT_ROUTE_BUFFER, (short *)aout_play_data.offset, PCM_BUFFER_SIZE);
        // printf("ppp %d %d %d\n", (short *)aout_play_data.offset, sdc_addr, VspQueueGetDataNum(&s_aout_update_queue));
    } else {
        printf(LOG_TAG"play data empty!\n");
    }

    return 0;
}

static int _VspMp3PlayerAudioOutOverCallback(void *priv)
{
    s_player_handle->status = 0;
    printf (LOG_TAG"aout over\n");
    return 0;
}


static enum mad_flow _VspVoicePlayerDecodeMp3Input(void *data, struct mad_stream *stream)
{
    int ret = 0;
    MP3_INFO *mp3_info = data;

    PLC_STATUS plc_status_result;
    VspGetPlcStatus(PST_NEW_VOICE_PLAY_TASK, &plc_status_result);
    if (plc_status_result.new_voice_play_task)
        return MAD_FLOW_STOP;

    // printf("mp3_info->read_size:%d, mp3_info->mp3_size:%d\n", mp3_info->read_size, mp3_info->mp3_size);
    // printf("mp3_info->frame_size:%d, mp3_info->pcm_size:%d\n", mp3_info->frame_size, mp3_info->pcm_size);
    // printf("mp3_info->mp3_offset:%d, index:%d\n", mp3_info->mp3_offset, mp3_info->index);
    // printf("stream->next_frame:%d, stream->bufend:%d\n", stream->next_frame, stream->bufend);
    int unproc_data_len = stream->bufend - stream->next_frame;
    if ( (mp3_info->read_size + mp3_info->frame_size - unproc_data_len) <= mp3_info->mp3_size) {
        unsigned char * mp3_buffer = &mp3_info->mp3_buffer[mp3_info->index % 2 * MP3_BUFFER_SIZE];
        _LoadMp3Data(mp3_info->mp3_offset + mp3_info->read_size - unproc_data_len, mp3_buffer, mp3_info->frame_size);
        mad_stream_buffer(stream, mp3_buffer, mp3_info->frame_size);

        mp3_info->read_size += mp3_info->frame_size - unproc_data_len;
        mp3_info->index     += 1;
        ret = MAD_FLOW_CONTINUE;
    } else if (mp3_info->read_size < mp3_info->mp3_size) { // Decode unprocessed data in the last frame
        unsigned char * mp3_buffer = &mp3_info->mp3_buffer[mp3_info->index % 2 * MP3_BUFFER_SIZE];
        _LoadMp3Data(mp3_info->mp3_offset + mp3_info->read_size - unproc_data_len, mp3_buffer, mp3_info->mp3_size - mp3_info->read_size + unproc_data_len);
        mad_stream_buffer(stream, mp3_buffer, mp3_info->mp3_size - mp3_info->read_size + unproc_data_len + MAD_BUFFER_GUARD);

        mp3_info->read_size += mp3_info->mp3_size - mp3_info->read_size;
        mp3_info->index     += 1;
        ret = MAD_FLOW_CONTINUE;
    } else {
        ret = MAD_FLOW_STOP;
    }

    return ret;
}

static inline signed int _Scale(mad_fixed_t sample)
{
    /* round */
    sample += (1L << (MAD_F_FRACBITS - 16));

    /* clip */
    if (sample >= MAD_F_ONE)
        sample = MAD_F_ONE - 1;
    else if (sample < -MAD_F_ONE)
        sample = -MAD_F_ONE;

    /* quantize */
    return sample >> (MAD_F_FRACBITS + 1 - 16);
}

static enum mad_flow _VspVoicePlayerDecodeMp3Output(void *data, struct mad_header const *header, struct mad_pcm *pcm)
{
    static int write_ptr = 0;
    static int frame_page_index = 2;
    unsigned int channels, samples, sample_rate;
    MP3_INFO *mp3_info = data;
    short *pcm_buffer = (short *)&mp3_info->pcm_buffer[0];
    static int left_samples = 0;

    mad_fixed_t *left_ch  = pcm->samples[0];
    mad_fixed_t *right_ch = pcm->samples[1];
    mp3_info->sample_rate = pcm->samplerate;
    channels = pcm->channels;
    samples  = pcm->length;

    if (left_samples){
        samples = left_samples;
        left_ch += 576 - samples;
        right_ch += 576 - samples;
    }

    if (mp3_info->pcm_size == 0) {
        write_ptr = 0;
        frame_page_index = 2;
        if (8000 == mp3_info->sample_rate)       sample_rate = AUDIO_OUT_SAMPLE_RATE_8000;
        else if (11025 == mp3_info->sample_rate) sample_rate = AUDIO_OUT_SAMPLE_RATE_11025;
        else if (16000 == mp3_info->sample_rate) sample_rate = AUDIO_OUT_SAMPLE_RATE_16000;
        else if (22050 == mp3_info->sample_rate) sample_rate = AUDIO_OUT_SAMPLE_RATE_22050;
        else if (24000 == mp3_info->sample_rate) sample_rate = AUDIO_OUT_SAMPLE_RATE_24000;
        else if (32000 == mp3_info->sample_rate) sample_rate = AUDIO_OUT_SAMPLE_RATE_32000;
        else if (44100 == mp3_info->sample_rate) sample_rate = AUDIO_OUT_SAMPLE_RATE_44100;
        else if (48000 == mp3_info->sample_rate) sample_rate = AUDIO_OUT_SAMPLE_RATE_48000;
        else {
            printf (LOG_TAG"Don't support this sample_rate:%d\n", pcm->samplerate);
            return MAD_FLOW_STOP;
        }

        printf (LOG_TAG"[mp3] sample_rate:%d[%d], channels:%d\n", mp3_info->sample_rate, sample_rate, channels);
        AUDIO_OUT_BUFFER_CONFIG buffer_config = {
            .sample_rate = sample_rate,
            .channel_type = channels <= 1 ? AUDIO_OUT_CHANNEL_MONO : AUDIO_OUT_CHANNEL_STEREO,
            .buffer_addr = (const short *)MCU_TO_DEV(mp3_info->pcm_buffer),
            .buffer_size = PCM_BUFFER_SIZE * MP3_PLAY_BUFFER_BLOCKS / 1024 * 1024,
            .play_callback = _VspMp3PlayerAudioOutCallback,
            .play_over_callback = _VspMp3PlayerAudioOutOverCallback
        };
        AudioOutInit(NULL, &buffer_config);
        AudioOutSetVolume(AUDIO_OUT_ROUTE_BUFFER, s_player_handle->volume);
        AudioOutSetMute(AUDIO_OUT_ROUTE_BUFFER,s_player_handle->mute);
    }

    while (samples--) {
        pcm_buffer[write_ptr++] = _Scale(*left_ch++);
        mp3_info->pcm_size += 2;

        if (channels == 2) {
            pcm_buffer[write_ptr++] = _Scale(*right_ch++);
            mp3_info->pcm_size += 2;
        }

        if (write_ptr >= PCM_BUFFER_SIZE * MP3_PLAY_BUFFER_BLOCKS / 2) write_ptr = 0;

        if (mp3_info->pcm_size > frame_page_index * PCM_BUFFER_SIZE) {
            AOUT_UPDATE_DATA aout_play_data = {
                    .offset = (frame_page_index - 2)%MP3_PLAY_BUFFER_BLOCKS*PCM_BUFFER_SIZE};
            VspQueuePut(&s_aout_update_queue, (unsigned char*)&aout_play_data);
            // printf(LOG_TAG"put aout data: %d, pcm_size:%d\n", aout_play_data.offset, mp3_info->pcm_size);

            if(frame_page_index == 3) {
                AOUT_UPDATE_DATA aout_play_data = {0};
                VspQueueGet(&s_aout_update_queue, (unsigned char *)&aout_play_data);
                AudioOutPlay(AUDIO_OUT_ROUTE_BUFFER, (short *)aout_play_data.offset, PCM_BUFFER_SIZE);
            } else {
                int remain = VspQueueGetDataNum(&s_aout_update_queue);
                // printf("remain:%d\n", remain);
                 if (remain > 1 && !s_player_handle->status) {
                    AOUT_UPDATE_DATA aout_play_data = {0};
                    VspQueueGet(&s_aout_update_queue, (unsigned char *)&aout_play_data);
                    AudioOutPlay(AUDIO_OUT_ROUTE_BUFFER, (short *)aout_play_data.offset, PCM_BUFFER_SIZE);
                }
            }
            frame_page_index++;

            g_play_control.decode_pcm_size += PCM_BUFFER_SIZE;
            while ((g_play_control.aout_play_pcm_size + PCM_BUFFER_SIZE) < g_play_control.decode_pcm_size) {
                AOUT_PLAY_DATA aout_play_data;
                aout_play_data.data = 0;
                VspQueuePut(&s_aout_play_queue, (unsigned char*)&aout_play_data);
                left_samples = samples;
                goto exit;
            }
        }
    }

    MP3_DECODE_DATA mp3_decode_data;
    mp3_decode_data.data = 0;
    VspQueuePut(&s_decode_data_queue, (unsigned char *)&mp3_decode_data);
    left_samples = 0;

exit:
    return MAD_FLOW_CONTINUE;
}

static enum mad_flow _VspVoicePlayerDecodeMp3Error(void *data, struct mad_stream *stream, struct mad_frame *frame)
{
    return MAD_FLOW_CONTINUE;
}

int VspVoicePlayerInitMp3(PLAYER_HANDLE *player_handle)
{
    s_player_handle = player_handle;
    memset((void *)&g_play_control, 0, sizeof(PLAY_CONTROL));
    VspQueueInit(&s_aout_update_queue, (unsigned char *)&s_aout_update_queue_buffer[0], sizeof(AOUT_UPDATE_DATA)*TASK_QUEUE_BUFFER_SIZE, sizeof(AOUT_UPDATE_DATA));
    VspQueueInit(&s_aout_play_queue, (unsigned char *)&s_aout_play_queue_buffer[0], sizeof(AOUT_PLAY_DATA)*TASK_QUEUE_BUFFER_SIZE, sizeof(AOUT_PLAY_DATA));
    return 0;
}

int VspVoicePlayerProcMp3(int mp3_offset, unsigned int mp3_size)
{
    if (!mp3_size) return 0;

    PLC_STATUS plc_status_result = {.new_voice_play_task = 0};
    VspSetPlcStatus(PST_NEW_VOICE_PLAY_TASK, &plc_status_result);

    g_mp3_info.mp3_size   = mp3_size;
    g_mp3_info.pcm_size   = 0;
    g_mp3_info.index      = 0;
    g_mp3_info.mp3_offset = mp3_offset;
    g_mp3_info.read_size  = 0;
    g_mp3_info.frame_size = MP3_BUFFER_SIZE;

    memset(&decoder, 0, sizeof(struct mad_decoder));
    mad_decoder_init(&decoder, &g_mp3_info, _VspVoicePlayerDecodeMp3Input, 0, 0, _VspVoicePlayerDecodeMp3Output, _VspVoicePlayerDecodeMp3Error, 0);
    mad_decoder_run(&decoder, MAD_DECODER_MODE_SYNC);
    mad_init(&decoder);

    VspQueueInit(&s_decode_data_queue, (unsigned char *)s_decode_queue_buffer, sizeof(MP3_DECODE_DATA)*TASK_QUEUE_BUFFER_SIZE, sizeof(MP3_DECODE_DATA));
    VspQueueInit(&s_load_input_data_queue, (unsigned char *)s_load_input_data_queue_buffer, sizeof(MP3_INPUT_DATA)*TASK_QUEUE_BUFFER_SIZE, sizeof(MP3_INPUT_DATA));
    MP3_INPUT_DATA mp3_input_data = {0};
    VspQueuePut(&s_load_input_data_queue, (unsigned char *)&mp3_input_data);
    memset((void *)&g_play_control, 0, sizeof(PLAY_CONTROL));

    return 0;
}


int VspVoicePlayerPlayMp3ByFrame(void)
{
    MP3_INPUT_DATA mp3_input_data;
    MP3_DECODE_DATA mp3_decode_data;
    AOUT_PLAY_DATA aout_play_data;

    while (VspQueueGet(&s_load_input_data_queue, (unsigned char *)&mp3_input_data)) {
        int ret = mad_load_input_data(&decoder);
        if (MAD_FLOW_STOP == ret) {
            mad_done(&decoder);
            mad_decoder_finish(&decoder);
            s_player_handle->status = 0;
            // printf ("++ s_player_handle.status:%d\n", s_player_handle->status);
        } else {
            mp3_decode_data.data = 0;
            VspQueuePut(&s_decode_data_queue, (unsigned char *)&mp3_decode_data);
        }
    }

    if (VspQueueGet(&s_decode_data_queue, (unsigned char *)&mp3_decode_data)) {
        int ret = mad_decode(&decoder);
        // printf("mad_decode ret: %x\n", ret);
        if (MAD_FLOW_STOP == ret){
            mad_done(&decoder);
            mad_decoder_finish(&decoder);
            s_player_handle->status = 0;
            // printf ("-- s_player_handle.status:%d\n", s_player_handle->status);

        } else if (!(ret&0xff00) && (ret!=0)) {
            MP3_INPUT_DATA mp3_input_data = {0};
            VspQueuePut(&s_load_input_data_queue, (unsigned char *)&mp3_input_data);
        } else {
            mad_output(&decoder);
            // aout_play_data.data = 0;
            // VspQueuePut(&s_aout_play_queue, &aout_play_data);
        }

    }

    if ((g_play_control.aout_play_pcm_size + PCM_BUFFER_SIZE) < g_play_control.decode_pcm_size) {
        // 等播放留出 buffer 放解码数据
    } else {
        if (VspQueueGet(&s_aout_play_queue, (unsigned char *)&aout_play_data)) {
            mad_output(&decoder);
        }
    }

    return 0;
}

void VspVoicePlayerStopMp3(void)
{
    VspQueueInit(&s_aout_update_queue, (unsigned char *)&s_aout_update_queue_buffer[0], sizeof(AOUT_UPDATE_DATA)*TASK_QUEUE_BUFFER_SIZE, sizeof(AOUT_UPDATE_DATA));
    VspQueueInit(&s_aout_play_queue, (unsigned char *)&s_aout_play_queue_buffer[0], sizeof(AOUT_PLAY_DATA)*TASK_QUEUE_BUFFER_SIZE, sizeof(AOUT_PLAY_DATA));
    VspQueueInit(&s_decode_data_queue, (unsigned char *)s_decode_queue_buffer, sizeof(MP3_DECODE_DATA)*TASK_QUEUE_BUFFER_SIZE, sizeof(MP3_DECODE_DATA));
    VspQueueInit(&s_load_input_data_queue, (unsigned char *)s_load_input_data_queue_buffer, sizeof(MP3_INPUT_DATA)*TASK_QUEUE_BUFFER_SIZE, sizeof(MP3_INPUT_DATA));

    mad_done(&decoder);
    mad_decoder_finish(&decoder);
}

#endif
