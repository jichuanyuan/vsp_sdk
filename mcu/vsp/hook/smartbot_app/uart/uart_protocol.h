#ifndef __UART_PROTOCOL_H__
#define __UART_PROTOCOL_H__

#include <autoconf.h>
#include <stdint.h>

// mp3
#define MP3_MAX_FRAME_LENGTH                1024
#define MP3_UART_RX_QUEUE_NUM               8           // 串口数据接收队列可存储个数
#define MP3_UART_RX_PROCESS_BUF_SIZE        (MP3_MAX_FRAME_LENGTH * MP3_UART_RX_QUEUE_NUM)      // 串口数据接收处理缓存长度

// opus
#define OPUS_MAX_FRAME_LENGTH               255
#define OPUS_UART_RX_QUEUE_NUM              3           // 串口数据接收队列可存储个数
#define OPUS_UART_RX_PROCESS_BUF_SIZE       (OPUS_MAX_FRAME_LENGTH * OPUS_UART_RX_QUEUE_NUM)    // 串口数据接收处理缓存长度

// pcm
#define PCM_MAX_FRAME_LENGTH                1152
#define PCM_UART_RX_QUEUE_NUM               5           // 串口数据接收队列可存储个数
#define PCM_UART_RX_PROCESS_BUF_SIZE        (PCM_MAX_FRAME_LENGTH * PCM_UART_RX_QUEUE_NUM)      // 串口数据接收处理缓存长度

// default
#define DEFAULT_MAX_FRAME_LENGTH            256
#define DEFAULT_UART_RX_QUEUE_NUM           3           // 串口数据接收队列可存储个数
#define DEFAULT_UART_RX_PROCESS_BUF_SIZE    (PCM_MAX_FRAME_LENGTH * PCM_UART_RX_QUEUE_NUM)      // 串口数据接收处理缓存长度

#define UART_TX_QUEUE_NUM                   30          // 串口数据发送队列可存储个数

// 定义常量
#define FRAME_FIRST                         0x55        // 帧头第一字节
#define FRAME_SECOND                        0xaa        // 帧头第二字节
#define MCU_TX_VER                          0x03        // MCU->模组
#define MCU_RX_VER                          0x00        // 模组->MCU

// 命令字定义
#define VOICE_CMD_WORD                      0x92        // 语音命令字
#define UPDATE_START_CMD                    0x0a        // OTA开始命令字，启动升级流程，包含升级包大小通知
#define UPDATE_TRANS_CMD                    0x0b        // OTA数据命令字，升级包分段传输指令

// 协议头各字段偏移（总长度7字节）
#define HEAD_FIRST_OFFSET                   0           // 帧头第一字节
#define HEAD_SECOND_OFFSET                  1           // 帧头第二字节
#define PROTOCOL_VERSION_OFFSET             2           // 协议版本
#define CMD_OFFSET                          3           // 命令字
#define DATA_LEN_HIGH_OFFSET                4           // 数据长度高字节（大端）
#define DATA_LEN_LOW_OFFSET                 5           // 数据长度低字节（大端）
#define PROTOCOL_HEAD_LEN                   6           // 协议头总长度

// 其它字段偏移定义
#define SPK_DATA_OFFSET                     6           // SPK播放数据位于SPK帧的偏移 （RECV_SPK_DATA_CMD）

// 执行结果：0x00: 成功；0x01: 失败
typedef enum {
    OPERATION_SUCCESS = 0x00,
    OPERATION_FAILURE = 0x01
} EXECUTION_RESULT_CODE;

// 事件id
typedef enum {
    GET_MCU_VERSION_CMD                     = 0x01,
    SET_MIC_PARAM_CMD                       = 0x02,
    SET_SPK_PARAM_CMD                       = 0x03,
    SET_AWAKE_GPIO_CMD                      = 0x04,
    SEND_MIC_DATA_CMD                       = 0x05,
    SET_ONLY_UPLOAD_CMD                     = 0xF5, // 仅上报语音数据
    RECV_SPK_DATA_CMD                       = 0x06,
    RECV_SPK_STATUS_CMD                     = 0xF6,
    SET_OFFLINE_VOICE_CMD                   = 0x07,
    SEND_OFFLINE_VOICE_AWAKE_CMD            = 0x08,
    SET_MAJOR_KWS_CMD                       = 0xF8,
    SEND_OFFLINE_VOICE_TIMEOUT_CMD          = 0x09,
    GET_OFFLINE_VOICE_STATUS_CMD            = 0x0A,
    TEST_AUDIO_RECORD_PLAY                  = 0x0B, // 工厂测试录音播放
    TEST_AUDIO_LOOP                         = 0x0C, // 工厂测试音频回路
    TEST_GPIO                               = 0x0D, // 工厂测试GPIO
    SET_USER_KWS                            = 0x11, // 设置自定义唤醒词
    MCU_EVENT_NOTIFY                        = 0x12, // 事件通知
    SET_OFFLINE_VOICE_3A_AUDIO_CMD          = 0x13, // 离线语音3A处理后音频请求（0x13）
    SEND_OFFLINE_VOICE_DOA_CMD              = 0x14, // DOA事件通知
    MCU_DATA_QUERY                          = 0xD7, // 查询MCU数据事件
    FACTORY_TEST_AUDIO_PEAK_FREQ_CMD        = 0xEF, // 工厂测试-音频频率峰值检测
} SMARTBOT_CMD;

typedef enum {
    DATA_QUERY_SPL       = 0x00,
} DATA_QUERY;

// MCU事件通知(MCU_EVENT_NOTIFY)命令
typedef enum {
    MCU_EVENT_PLAY_START = 0x01,
    MCU_EVENT_PLAY_EMPTY = 0x02,
    MCU_EVENT_PLAY_END   = 0x03,
} MCU_EVENT;

// 离线语音芯片配置(SET_OFFLINE_VOICE_CMD)命令
typedef enum {
    TRANSPORT_CHANNEL_TYPE_SET              = 0x00, // 数据传输通道设置
    MIC_SWITCH_CTRL                         = 0x01, // MIC开关控制 (上报语音)
    SPK_SWITCH_CTRL                         = 0x02, // SPK开关控制 (语音播报)
    WAKEUP_SWITCH_CTRL                      = 0x03, // 唤醒开关控制 (唤醒事件上报)
    VAD_PARAM_SET                           = 0x04, // VAD参数设置
    MODULE_AWAKE_SET                        = 0x05, // 模组唤醒消息设置
    MODULE_TIMEOUT_SET                      = 0x06, // 模组超时消息设置
    AWAKEN_TIMEOUT_SET                      = 0x07, // 唤醒超时设置 (超时需要重新唤醒)
    PICKUP_TIMEOUT_SET                      = 0x08, // 上报语音超时设置 (最大拾音时间, 超时停止拾音)
    VAD_THRESHOLD_SET                       = 0x09, // 设置VAD阈值
    DENOISE_SET                             = 0x0A, // 设置降噪
    UPLOAD_AUDIO_GAIN_SET                   = 0x0B, // 上报音频增益设置
    RESET_VAD_SET                           = 0x0C, // 复位VAD设置
    SPL_THD_SET                             = 0x0D, // 设置环境声压阈值
    FLOW_CTRL_GPIO_SET                      = 0x0F, // 设置使用的流控GPIO
} CONFIG_TYPE;

// 开关配置：0x00: 关闭；0x01: 打开
typedef enum {
    FUNCTION_CLOSE                  = 0x00,
    FUNCTION_OPEN                   = 0x01
} FUNCTION_STATUS;

// 数据传输类型(TRANSPORT_CHANNEL_TYPE_SET)
typedef enum {
    UART_CHANNEL                    = 0x00,
    I2S_CHANNEL                     = 0x01,
} TRANSPORT_CHANNEL_TYPE;

// 0:pcm, 1:speex  2:opus 3:mp3
typedef enum {
    FORMAT_NONE                     = -1,
    FORMAT_PCM                      = 0x00,
    FORMAT_SPEEX                    = 0x01,
    FORMAT_OPUS                     = 0x02,
    FORMAT_MP3                      = 0x03,
} FORMAT_TYPE;

// SPK帧版本(RECV_SPK_DATA_CMD)
typedef enum {
  SPK_FRAME_VERSION_V1 = 1,
  SPK_FRAME_VERSION_V2,
} SpkFrameVersion;


typedef struct {
    uint32_t    sample_rate;
    uint8_t     bit;
    uint8_t     channels;
    uint8_t     mic_gain;
    uint8_t     format;
    uint32_t    max_recv_len;
} __attribute__((packed)) AUDIO_CONFIG;

typedef struct {
    uint32_t    sample_rate;
    uint8_t     bit;
    uint8_t     spk_volume;
    uint8_t     format;
    uint32_t    max_send_len;
    uint8_t     spk_version;
    uint8_t     mute_pin;
    uint8_t     mute_level;
    uint16_t    reserve;
} __attribute__((packed)) SPK_CONFIG;

typedef struct  {
    uint8_t     vad_switch;
    uint32_t    vad_timeout_ms;
} __attribute__((packed)) VAD_CONFIG;

// 帧结构定义
typedef struct {
    uint8_t     head[2];           // 帧头     2Byte, 固定 0x55aa
    uint8_t     protocol_version;  // 版本     1Byte MCU->模组:0x03 模组->MCU:0x00
    uint8_t     cmd;               // 命令字    1Byte CMD_WORD：0x92
    uint16_t    data_len;          // 数据长度(包含子命令)  2Byte 大端
    uint8_t    *data;              // 数据    (data_len - 1)Byte
    uint8_t     checksum;          // 校验和   1Byte
} __attribute__((packed)) SMARTBOT_FRAME;

/**
 * @brief 串口协议初始化
 *
 * @return int32_t 初始化结果
 */
int32_t uart_protocol_init(uint8_t port, uint32_t baudrate);

/**
 * @brief 串口发送检查
 *
 * @return int32_t 发送结果
 */
int32_t uart_protocol_send_check(void);

/**
 * @brief 串口发送
 *
 * @param cmd 命令字
 * @param data_len 数据长度
 * @param data 数据
 * @return int32_t 发送结果
 */
int32_t uart_protocol_send(uint8_t cmd, uint16_t data_len, uint8_t* data);

/**
 * @brief 串口接收
 *
 * @param smartbot_frame 帧结构指针
 * @param recv_buf 接收缓冲区
 * @param recv_buf_len 接收缓冲区长度
 * @return int32_t 接收结果
 */
int32_t uart_protocol_recv(SMARTBOT_FRAME **smartbot_frame, uint8_t *recv_buf, int32_t recv_buf_len);

/**
 * @brief 打印帧结构
 *
 * @param smartbot_frame 帧结构指针
 */
void uart_protocol_frame_printf(SMARTBOT_FRAME *smartbot_frame);

/**
 * @brief 检查接收缓冲区是否已满
 *
 * @param format_type 音频格式类型
 * @return int32_t -1:已满 0:未满
 */
int32_t check_uart_rx_process_buf_is_full(FORMAT_TYPE format_type);

/**
 * @brief 检查接收缓冲区是否为空
 *
 * @param format_type 音频格式类型
 * @return int32_t -1:已空 0:未空
 */
int32_t check_uart_rx_process_buf_is_empty(FORMAT_TYPE format_type);

/**
 * @brief 重置接收缓冲区
 */
void uart_protocol_recv_reset(void);

/**
 * @brief 更新接收缓冲区偏移量
 *
 * @return int32_t 更新结果
 */
int32_t uart_protocol_update_recv_buf_offset(void);

/**
 * @brief 打印接收缓冲区信息
 *
 * @return int32_t 打印结果
 */
int32_t print_uart_rx_process_buf_info(void);

/**
 * @brief 打印接收缓冲区最大值
 *
 * @return int32_t 打印结果
 */
int32_t print_uart_rx_process_buf_max_value(void);

/**
 * @brief 串口协议结束
 *
 * @return int32_t 结果
 */
int32_t uart_protocol_done(void);

/**
 * @brief 获取发送队列长度
 *
 * @return int32_t 队列长度
 */
int32_t uart_protocol_get_tx_queue_num(void);

/**
 * @brief 获取接收缓冲区大小
 *
 * @return int32_t 缓冲区大小
 */
int32_t uart_protocol_get_recv_buf_size(void);

#endif // __UART_H__
