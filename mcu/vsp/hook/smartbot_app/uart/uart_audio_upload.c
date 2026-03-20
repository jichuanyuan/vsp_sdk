#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <vsp_context.h>
#include <vsp_ext.h>
#include <base_addr.h>
#include <smartbot_uart.h>
#include <smartbot_vad.h>

#include <driver/audio_mic.h>
#include <driver/delay.h>

#include "utility.h"
#include "uart_protocol.h"
#include "uart_voice_config.h"
#include "uart_audio_upload.h"
#include "../../vsp_buffer.h"

#define LOG_TAG     "[AUDIO_UP]"

static AudioUploadHandle g_audio_upload_handle = {0};
static uint8_t start_audio_upload[2] = {SEND_MIC_DATA_CMD, 0};
static uint8_t stop_audio_upload[2] = {SEND_MIC_DATA_CMD, 2};

#ifdef CONFIG_SMARTBOT_APP_ENABLE_UART_AUDIO_UPLOAD
static uint8_t g_audio_upload_ring_buf[RING_BUFF_CALC_SIZE(AUDIO_RINGBUF_SIZE)] = {0};
#endif

typedef struct TIMEOUT_HANDLE {
    unsigned long first_time;
    unsigned long next_time;
    unsigned char timeout_flag;
    unsigned int  timeout_s;
} TIMEOUT_HANDLE;

static TIMEOUT_HANDLE s_timeout_handle = {0, 0, 1, AUDIO_PICKUP_TIMEOUT_S*1000};  // 超时标志位设置为1，初始状态为超时状态

typedef struct {
    int frame_split_num;      // 1:单帧, 2:40ms拆2帧
    int frame_size;           // 每帧编码后字节数
    int status_len;           // 状态字节长度
    int enable_seq;           // 是否带序号
    int max_continuous_send;  // 连续上传帧数
} AudioUploadConfig;

static AudioUploadConfig g_audio_upload_cfg = {0};

static void _audio_upload_config_init(void)
{
#ifdef CONFIG_CONTEXT_40MS_SPLIT_INTO_TWO_20MS_CODEC
    g_audio_upload_cfg.frame_split_num = 2;
#else
    g_audio_upload_cfg.frame_split_num = 1;
#endif
    g_audio_upload_cfg.frame_size = AUDIO_ENCODE_SIZE;

#ifdef EABLE_AUDIO_SEQ
    g_audio_upload_cfg.status_len = 6;
    g_audio_upload_cfg.enable_seq = 1;
#else
    g_audio_upload_cfg.status_len = 2;
    g_audio_upload_cfg.enable_seq = 0;
#endif
#ifdef CONFIG_AUDIO_FALLBACK_DATA_CONTINUOUS_UPLOAD_NUM
    g_audio_upload_cfg.max_continuous_send = CONFIG_AUDIO_FALLBACK_DATA_CONTINUOUS_UPLOAD_NUM;
#else
    g_audio_upload_cfg.max_continuous_send = 1; // 默认不连续上传
#endif
}

int32_t uart_audio_upload_done(void)
{
    memset(&g_audio_upload_handle, 0, sizeof(g_audio_upload_handle));
    return 0;
}

AudioUploadHandle *uart_audio_upload_get_config(void)
{
    return &g_audio_upload_handle;
}

int32_t uart_audio_upload_init(void)
{
#ifdef CONFIG_SMARTBOT_APP_ENABLE_UART_AUDIO_UPLOAD
    g_audio_upload_handle.audio_config.format = FORMAT_OPUS;
    g_audio_upload_handle.audio_config.mic_gain = SMARTBOT_APP_MIC_GAIN;
    _audio_upload_config_init();

    printf(LOG_TAG "Ring Buff Frame Num: %d\n", AUDIO_CACHE_FRAME_NUM);
    printf(LOG_TAG "Fallback Frame Num: %d\n", CONFIG_AUDIO_FALLBACK_DATA_CONTINUOUS_UPLOAD_NUM);
    printf(LOG_TAG "Max continuous send frames: %d\n", g_audio_upload_cfg.max_continuous_send);

    // 创建AUDIO环形缓冲区
    int ret = ring_buff_create(g_audio_upload_ring_buf, AUDIO_RINGBUF_SIZE, OVERFLOW_COVERAGE_TYPE, &g_audio_upload_handle.ringbuf);
    if (ret < 0) {
        printf(LOG_TAG "AUDIO ring buffer creation failed: %d\n", ret);
        return -1;
    }
#endif
    return 0;
}

void uart_audio_upload_set_timeout_s(uint32_t timeout_s)
{
    s_timeout_handle.timeout_s = timeout_s * 1000;
}

void uart_audio_upload_clear_buf(void)
{
    if (g_audio_upload_handle.ringbuf != NULL) {
        ring_buff_reset(g_audio_upload_handle.ringbuf);
        printf(LOG_TAG "AUDIO buffer reset\n");
    } else {
        printf(LOG_TAG "AUDIO ring buffer is not init\n");
    }
}

/**
 * @brief AUDIO上报数据事件处理
 * @param app_event 应用事件
 * @param fallback_frames 回退帧数, EVENT_START_UPLOAD_AUDIO_DATA 事件时有效
 * @return 0成功，非0失败
 */
int32_t uart_audio_upload_response(PLC_EVENT *app_event, int32_t fallback_frames)
{
    // 根据事件ID处理不同事件
    switch (app_event->event_id) {
#ifdef CONFIG_SMARTBOT_APP_ENABLE_UART_AUDIO_UPLOAD
        case EVENT_AUDIO_IN_RECORD_DONE: {
            // 获取音频编码数据
            VSP_CONTEXT *context;
            unsigned int ctx_size;
            VspGetSRAMContext(app_event->ctx_index, &context, &ctx_size);
            VSP_EXT_BUFFER *ext_buffer = DEV_TO_MCU((context->ext_buffer));
            if (!ext_buffer || ext_buffer->type != VSP_EXT_BUFFER_TYPE_OPUS) {
                // printf(LOG_TAG "error, ext_buffer is NULL\n");
                return -1;
            }
            uint8_t *audio_encode_buf = (uint8_t *)DEV_TO_MCU(ext_buffer->buffer.codec_data.data);
            int32_t audio_encode_buf_size = ext_buffer->buffer.codec_data.codec_size[0];
            // VSP_CODEC_DATA_HEADER *codec_header = &(ext_buffer->buffer.codec_data.codec_header);
            // int32_t codec_frame_num = codec_header->frame_num;
            // printf(LOG_TAG "audio_encode_buf_size:%d, codec_frame_num:%d\n", audio_encode_buf_size, codec_frame_num);
            // printf(LOG_TAG "frame_size:%d, frame_split_num:%d status_len: %d\n", g_audio_upload_cfg.frame_size, g_audio_upload_cfg.frame_split_num, g_audio_upload_cfg.status_len);

            #if 0
            for (int32_t i = 0; i < 10; i++) {
                printf("%#x ", audio_encode_buf[i]);
            }
            printf("\n");
            #endif

            // 写入AUDIO数据到缓冲区
            static uint32_t audio_seq = 0;
            int32_t w_audio_upload_len = 0;
            for (int32_t i = 0; i < g_audio_upload_cfg.frame_split_num; i++) {
                uint8_t temp_data[8] = {SEND_MIC_DATA_CMD, 1};
                if (g_audio_upload_cfg.enable_seq) {
                    int_to_big_endian(audio_seq++, &temp_data[2]);
                }
                w_audio_upload_len += ring_buff_write(g_audio_upload_handle.ringbuf, temp_data, g_audio_upload_cfg.status_len);
                w_audio_upload_len += ring_buff_write(g_audio_upload_handle.ringbuf, audio_encode_buf + i * g_audio_upload_cfg.frame_size, g_audio_upload_cfg.frame_size);
            }

            int32_t expect_len = audio_encode_buf_size + g_audio_upload_cfg.frame_split_num * g_audio_upload_cfg.status_len;
            if (w_audio_upload_len != expect_len) {
                printf(LOG_TAG "error, AUDIO data write incomplete: expected=%d, actual=%d, lost=%d\n",
                                expect_len, w_audio_upload_len, expect_len - w_audio_upload_len);
            }
            break;
        }
#endif
        case EVENT_START_UPLOAD_AUDIO_DATA: {
            int32_t cur_used_num = 0;
            s_timeout_handle.timeout_flag = 0;
            s_timeout_handle.first_time = get_time_ms();

            // 根据当前状态处理开始上传逻辑
            if (g_audio_upload_handle.send_audio_flag == 0) {
                // 首次上传：发送开始上传命令
                uart_protocol_send(VOICE_CMD_WORD, AUDIO_STATUS_LEN, start_audio_upload);
                g_audio_upload_handle.send_audio_flag = 1;
            } else {
                // 上次上传未结束时，先发送结束命令再发送开始命令
                uart_protocol_send(VOICE_CMD_WORD, AUDIO_STATUS_LEN, stop_audio_upload);
                uart_protocol_send(VOICE_CMD_WORD, AUDIO_STATUS_LEN, start_audio_upload);
                g_audio_upload_handle.send_audio_flag = 1;
            }

            if (g_audio_upload_handle.audio_config.max_recv_len == 0) {
                g_audio_upload_handle.audio_config.max_recv_len = AUDIO_DATA_DEFAULT_SEND_LEN * g_audio_upload_cfg.frame_split_num;
                printf(LOG_TAG "Warning: AUDIO max receive length not configured, using default: %d\n", g_audio_upload_handle.audio_config.max_recv_len);
            }

            // 丢弃不需要上传的旧帧，只保留最近的 fallback_frames 帧
            cur_used_num = ring_buff_used_size_get(g_audio_upload_handle.ringbuf) / AUDIO_UPLOAD_FRAME_SIZE;
            if (cur_used_num > fallback_frames) {
                int32_t discard_frames = cur_used_num - fallback_frames;
                int32_t discard_bytes = discard_frames * AUDIO_UPLOAD_FRAME_SIZE;
                uint8_t *discard_buf = NULL;

                // 注意：ring_buff_peek_rp 实际上会丢弃数据（移动读指针）
                int32_t discarded = ring_buff_peek_rp(g_audio_upload_handle.ringbuf, &discard_buf, discard_bytes);

                if (discarded != discard_bytes) {
                    printf(LOG_TAG "Warning: Expected to discard %d bytes, actually discarded %d bytes\n",
                           discard_bytes, discarded);
                }
            }

            // 重新计算剩余帧数（因为上面可能丢弃了数据）
            cur_used_num = ring_buff_used_size_get(g_audio_upload_handle.ringbuf) / AUDIO_UPLOAD_FRAME_SIZE;
#ifdef CONFIG_AUDIO_FALLBACK_DATA_CONTINUOUS_UPLOAD_NUM
            printf(LOG_TAG "========= Start uploading AUDIO data. fallback_num: %d =========\n", cur_used_num);

            // 检查接收缓冲区是否足够容纳至少一帧数据
            if (g_audio_upload_handle.audio_config.max_recv_len < AUDIO_UPLOAD_FRAME_SIZE) {
                printf(LOG_TAG "Error: Receive buffer too small (%d < %d), cannot upload\n",
                       g_audio_upload_handle.audio_config.max_recv_len, AUDIO_UPLOAD_FRAME_SIZE);
                return 0;
            }
            break;
#else
            printf(LOG_TAG "Fallback upload disabled by config, skipping upload\n");
            return 0;
#endif
        }
        case EVENT_STOP_UPLOAD_AUDIO_DATA: {
            if (g_audio_upload_handle.send_audio_flag == 1) {
                printf(LOG_TAG "========= Stop uploading AUDIO data =========\n");

                uart_protocol_send(VOICE_CMD_WORD, AUDIO_STATUS_LEN, stop_audio_upload);
                g_audio_upload_handle.send_audio_flag = 0;
            } else {
                printf(LOG_TAG "Stop uploading AUDIO data, but no upload in progress\n");
            }
            s_timeout_handle.timeout_flag = 1;
#if 1
            OfflineVoiceConfigHandle *h = uart_voice_config_get();
            h->vad_config.vad_switch = FUNCTION_CLOSE;
#endif
            break;
        }
        default: {
            // printf(LOG_TAG "Unknown Event\n");
            break;
        }
    }

    if (!s_timeout_handle.timeout_flag) {
        s_timeout_handle.next_time = get_time_ms();
        if (s_timeout_handle.next_time - s_timeout_handle.first_time > s_timeout_handle.timeout_s) {
            s_timeout_handle.timeout_flag = 1;
            g_audio_upload_handle.send_audio_flag = 0;
            smartbot_vad_reset();
            smartbot_vad_set_state(VAD_STATE_INACTIVE);
            printf(LOG_TAG "Stop uploading AUDIO. Voice data reporting timeout\n");
            uart_protocol_send(VOICE_CMD_WORD, AUDIO_STATUS_LEN, stop_audio_upload);
        }
    }

#ifdef CONFIG_SMARTBOT_APP_ENABLE_UART_AUDIO_UPLOAD
    // AUDIO数据上报
    if (g_audio_upload_handle.send_audio_flag == 1) {
        // 限制每次发送的最大数据量
        uint32_t max_send_size = AUDIO_UPLOAD_FRAME_SIZE * g_audio_upload_cfg.max_continuous_send;
        uint32_t module_max_recv_len = g_audio_upload_handle.audio_config.max_recv_len;
        // printf("max_send_size:%d, module_max_recv_len:%d\n", max_send_size, module_max_recv_len);

        if (module_max_recv_len < AUDIO_UPLOAD_FRAME_SIZE * g_audio_upload_cfg.frame_split_num) {
            printf(LOG_TAG "error, module_max_recv_len < %d\n", AUDIO_UPLOAD_FRAME_SIZE * g_audio_upload_cfg.frame_split_num);
            return -1;
        }

        // 如果配置的接收长度超过最大限制,则使用最大限制值
        if (module_max_recv_len > max_send_size) {
            module_max_recv_len = max_send_size;
        }

        // 计算当前缓冲区中的可用数据量
        uint32_t available_data = ring_buff_used_size_get(g_audio_upload_handle.ringbuf);
        uint32_t data_to_send = (available_data > module_max_recv_len) ? module_max_recv_len : available_data;
        printf("available_data:%d, data_to_send:%d\n", available_data, data_to_send);
        // 分帧发送数据
        uint32_t frames_sent = 0;
        while (frames_sent < data_to_send) {
            uint8_t *cur_audio_data_buf = NULL;
            int32_t read_ringbuf_len = ring_buff_peek_rp(g_audio_upload_handle.ringbuf, &cur_audio_data_buf, AUDIO_UPLOAD_FRAME_SIZE);

            if (read_ringbuf_len != AUDIO_UPLOAD_FRAME_SIZE) {
                printf(LOG_TAG "error, AUDIO ringbuf read: expected=%d, actual=%d\n", AUDIO_UPLOAD_FRAME_SIZE, read_ringbuf_len);
                return -1;
            }

            // 发送AUDIO数据
            // printf(LOG_TAG"tx_queue_num:%d\n", uart_protocol_get_tx_queue_num());
            // for(int i=0; i<10; i++) {
            //     printf("%#x ", cur_audio_data_buf[25+i]);
            // }
            // printf("\n");
            uart_protocol_send(VOICE_CMD_WORD, read_ringbuf_len, cur_audio_data_buf);
            // printf("AUDIO data:%#x, len:%d, send:%d, data_to_send:%d\n", cur_audio_data_buf, read_ringbuf_len, frames_sent, data_to_send);
            frames_sent += read_ringbuf_len;

            if (g_audio_upload_cfg.enable_seq) {
                uint32_t audio_pack_seq = (uint32_t)cur_audio_data_buf[2] << 24 | (uint32_t)cur_audio_data_buf[3] << 16 |
                                          (uint32_t)cur_audio_data_buf[4] << 8  | (uint32_t)cur_audio_data_buf[5];
                printf(LOG_TAG "send audio_pack_seq:%d, frames_sent:%d\n", audio_pack_seq, frames_sent);
            }
        }
    }
#endif

    return 0;
}

int32_t uart_audio_upload_param_cmd(SMARTBOT_FRAME *frame)
{
    // 返回结果, 0成功, 1失败
    static uint8_t result[2] = {0};
    result[0] = SET_MIC_PARAM_CMD;
    result[1] = OPERATION_SUCCESS;

    if (frame->data_len < sizeof(AUDIO_CONFIG)) {
        printf(LOG_TAG "error, AUDIO parameter length is insufficient: %u\n", frame->data_len);
        return -1;
    }

    AUDIO_CONFIG *audio_config = &g_audio_upload_handle.audio_config;
    memcpy(audio_config, &frame->data[1], sizeof(AUDIO_CONFIG));

    // 大小端转换
    uint32_t sample_rate = audio_config->sample_rate;
    audio_config->sample_rate = big_to_little_endian(&sample_rate);

    uint32_t max_recv_len = audio_config->max_recv_len;
    audio_config->max_recv_len = big_to_little_endian(&max_recv_len);

    printf(LOG_TAG "[Config_Audio] sampling:%d, bit:%d, channel:%d, gain:%ddB, format:%d, max_len:%d\n",
            audio_config->sample_rate, audio_config->bit, audio_config->channels,
            audio_config->mic_gain, audio_config->format, audio_config->max_recv_len);

    // 检查模组最大接收长度是否大于MCU上报音频的发送长度
#ifdef CONFIG_SMARTBOT_APP_ENABLE_UART_AUDIO_UPLOAD
    if (audio_config->max_recv_len < AUDIO_UPLOAD_FRAME_SIZE) {
        printf(LOG_TAG "err: module recv len:%u < mcu send len:%u\n", audio_config->max_recv_len, AUDIO_UPLOAD_FRAME_SIZE);
        result[1] = OPERATION_FAILURE;
    }
#endif

    // 检查MIC增益是否合法
    if ((audio_config->mic_gain < 0) || (audio_config->mic_gain > 32)) {
        printf(LOG_TAG "err: audio gain:%u, range:0-32\n", audio_config->mic_gain);
        result[1] = OPERATION_FAILURE;
    }
    // 检查 采样率, 通道数, 位数 是否合法
    if ((audio_config->sample_rate != 16000) && (audio_config->bit != 16) && (audio_config->channels != 1)) {
        printf(LOG_TAG "err: audio param\n");
        result[1] = OPERATION_FAILURE;
    }

    // 检查音频流格式
    if (audio_config->format != FORMAT_OPUS) {
        printf(LOG_TAG "err, current format is not opus\n");
        result[1] = OPERATION_FAILURE;
    }

    AudioInSetMicGain(audio_config->mic_gain);
    uart_protocol_send(VOICE_CMD_WORD, sizeof(result), result);

    return 0;
}
