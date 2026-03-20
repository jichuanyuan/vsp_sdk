#ifndef __UART_AUDIO_UPLOAD_H__
#define __UART_AUDIO_UPLOAD_H__

#include <autoconf.h>
#include <ringbuf.h>
#include <uart_protocol.h>

#include "../../common/vsp_plc_event.h"

#define EVENT_AUDIO_IN_RECORD_DONE      (DSP_PROCESS_DONE_EVENT_ID)
#define EVENT_START_UPLOAD_AUDIO_DATA   (96)
#define EVENT_STOP_UPLOAD_AUDIO_DATA    (95)


#define SMARTBOT_APP_MIC_GAIN     (26)

/* audio配置参数 */
#define AUDIO_PICKUP_TIMEOUT_S        30                                              /**< audio 数据上报默认超时时间(秒) */

// #define EABLE_AUDIO_SEQ
#ifdef EABLE_AUDIO_SEQ
# define AUDIO_STATUS_LEN             (2 + 4)                                         /**< 子命令 + 上报audio编码状态字节长度 + 包序号 */
#else
# define AUDIO_STATUS_LEN             2                                               /**< 子命令 + 上报audio编码状态字节长度 */
#endif

#ifdef CONFIG_VSP_VPA_OLAB_OP_ENCODER_FRAME_SIZE
#  define OPUS_CODEC_FRAME_MS     CONFIG_VSP_VPA_OLAB_OP_ENCODER_FRAME_SIZE
# else
#  define OPUS_CODEC_FRAME_MS     40
# endif
#define AUDIO_ENCODE_SIZE   (OPUS_CODEC_FRAME_MS == 20 ? 40 : 80)                   /**< audio 数据长度(opus编码) */
#define AUDIO_CACHE_FRAME_NUM         (CONFIG_SMARTBOT_APP_UART_AUDIO_CACHE_FRAME_NUM)                      /**< 音频缓存时间(40ms的个数) */
#define AUDIO_UPLOAD_FRAME_SIZE       (AUDIO_ENCODE_SIZE + AUDIO_STATUS_LEN)              /**< mic 上报单个帧长度 */
#define AUDIO_RINGBUF_SIZE            (AUDIO_CACHE_FRAME_NUM * AUDIO_UPLOAD_FRAME_SIZE)
#define AUDIO_DATA_DEFAULT_SEND_LEN   (AUDIO_UPLOAD_FRAME_SIZE)                           /**< mic 数据上报默认发送长度(默认一帧) */

/**
 * @brief 音频上传处理结构
 */
typedef struct {
    AUDIO_CONFIG    audio_config;           /**< 音频配置参数 */
    RINGBUFF_T      ringbuf;                /**< 环形缓冲区 */
    uint8_t         send_audio_flag;          /**< 发送MIC数据标志 */
} AudioUploadHandle;

/**
 * @brief 处理音频上传完成事件
 *
 * @return int32_t 0
 */
int32_t uart_audio_upload_done(void);

/**
 * @brief 初始化音频上传处理模块
 *
 * @return int32_t 初始化结果
 */
int32_t uart_audio_upload_init(void);


/**
 * @brief 处理音频上传事件响应
 *
 * @param app_event 应用事件
 * @param fallback_frames 回退帧数, EVENT_START_UPLOAD_AUDIO_DATA 事件时有效
 * @return int32_t 处理结果
 */
int32_t uart_audio_upload_response(PLC_EVENT *app_event, int32_t fallback_frames);

/**
 * @brief 处理音频参数设置命令
 *
 * @param frame UART命令帧
 * @return int32_t 处理结果
 */
int32_t uart_audio_upload_param_cmd(SMARTBOT_FRAME *frame);

/**
 * @brief 设置音频上传超时时间
 *
 * @param timeout_s 超时时间(秒)
 */
void uart_audio_upload_set_timeout_s(uint32_t timeout_s);


/**
 * @brief 清空音频上传缓冲区
 */
void uart_audio_upload_clear_buf(void);

/**
 * @brief 获取音频上传配置
 *
 * @return AudioUploadHandle* 音频上传配置
 */
AudioUploadHandle *uart_audio_upload_get_config(void);

#endif  // __UART_AUDIO_UPLOAD_H__