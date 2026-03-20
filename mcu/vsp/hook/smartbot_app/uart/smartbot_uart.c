
#include <autoconf.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <driver/timer.h>
#include <vsp_context.h>
#include <smartbot_uart.h>
#include <uart_protocol.h>
#include <uart_voice_config.h>
#include <utility.h>
#include <uart_audio_upload.h>
#include <uart_user_kws.h>
#include <uart_factory_test.h>
#include <uart_spk.h>
#include <smartbot_settings.h>

#include "../../vsp_buffer.h"

#ifdef CONFIG_ENABLE_GPIO_FLOW_CTRL
#include "spk_io_fc.h"
#endif

/* 日志标签定义 */
#define LOG_TAG                     "[SMB_UART]"

#define CONFIG_SMARTBOT_UART 0
#define CONFIG_SMARTBOT_UART_BAUDRATE 1500000

/* 版本信息定义 */
#ifndef CONFIG_SMARTBOT_APP_SOFT_VERSION
#define CONFIG_SOFT_VERSTION "0.1.0"
#define VSP_MCU_VERSION          CONFIG_SOFT_VERSTION    /**< MCU版本号，格式为x.x.x，每个x取值范围0-99 */
#else
#define VSP_MCU_VERSION          CONFIG_SMARTBOT_APP_SOFT_VERSION
#endif
#define MAX_VERSION_LENGTH          20

/* 串口接收检查定时器参数 */
#define UART_RECV_CHECK_TIME_MS     5                       /**< 串口接收检查间隔(ms) */

/* 控制MIC上传逻辑 */
typedef struct {
    uint8_t  awake_status;                                  /**< 唤醒标识, 1:唤醒 0:超时 */
    uint32_t vad_status;                                    /**< vad标识, EVENT_VAD_1:有声音 EVENT_VAD_0:无声音 */
} MicUploadCtrl;

/* 全局变量 */
static int8_t        g_smartbot_init_flag              = 0;
static uint32_t      g_uart_recv_check_timer           = -1;
static uint8_t       g_mcu_version[MAX_VERSION_LENGTH] = {0};
// static MicUploadCtrl g_mic_upload_ctrl                 = {0};

// 接收数据的临时buf
uint8_t g_smb_uart_share_buf[1920] = {0};

// ====================================================================================================================

/**
 * @brief UART接收数据检查定时器回调
 * @param priv 回调私有数据
 * @return 0
 */
static int _uart_recv_check_timer(void *priv)
{
    uart_protocol_update_recv_buf_offset();

#ifdef CONFIG_ENABLE_GPIO_FLOW_CTRL
    spk_io_fc_check();
#endif

    return 0;
}

/**
 * @brief 发送MCU版本信息
 * @param flag 0-主动发送 1-查询被动返回
 * @return 0成功
 */
static int32_t _send_version(uint8_t flag)
{
    g_mcu_version[0] = GET_MCU_VERSION_CMD;
    g_mcu_version[1] = flag;
    g_mcu_version[2] = 0xFF;
    g_mcu_version[3] = 0xFF;
    memcpy(&g_mcu_version[4], VSP_MCU_VERSION, sizeof(VSP_MCU_VERSION) - 1);

    uart_protocol_send(VOICE_CMD_WORD, 4 + sizeof(VSP_MCU_VERSION) - 1, g_mcu_version);
    printf(LOG_TAG "Send MCU version: %s\n", &g_mcu_version[4]);

    return 0;
}

// static int32_t _uart_vad_event(int32_t vad_status)
// {
//     OfflineVoiceConfigHandle *handle = uart_voice_config_get();

//     if (g_mic_upload_ctrl.vad_status == vad_status)
//         return 0;

//     g_mic_upload_ctrl.vad_status = vad_status;

//     if (handle->vad_config.vad_switch == FUNCTION_CLOSE || handle->mic_switch == FUNCTION_CLOSE)
//         return 0;

//     int32_t   fallback_frames = MIC_CACHE_TIMS_NUM - 1;
//     APP_EVENT event = {0};
//     if (vad_status == EVENT_VAD_1) {
//         event.event_id = EVENT_START_UPLOAD_MIC_DATA;
//     } else if (vad_status == EVENT_VAD_0) {
//         event.event_id = EVENT_STOP_UPLOAD_MIC_DATA;
//     } else {
//         printf(LOG_TAG "error, vad_status is invalid: %d\n", vad_status == EVENT_VAD_1 ? 1 : 0);
//         return -1;
//     }

//     if (handle->awake_switch == FUNCTION_OPEN) {
//         if (g_mic_upload_ctrl.awake_status == 1) {
//             printf(LOG_TAG "SW_AWAKE OPEN, VAD %d\n", vad_status == EVENT_VAD_1 ? 1 : 0);
//             uart_mic_upload_response(&event, fallback_frames);
//         } else {
//             printf(LOG_TAG "awake_status is 0, VAD %d\n", vad_status == EVENT_VAD_1 ? 1 : 0);
//         }
//     } else {
//         printf(LOG_TAG "SW_AWAKE CLOSE, VAD %d\n", vad_status == EVENT_VAD_1 ? 1 : 0);
//         uart_mic_upload_response(&event, fallback_frames);
//     }

//     return 0;
// }

// --------------------------------------------------------------------------------------------------------------------

int32_t smartbot_uart_init(void)
{
    int32_t ret = 0;

    ret = uart_protocol_init(CONFIG_SMARTBOT_UART, CONFIG_SMARTBOT_UART_BAUDRATE);
    if (ret != 0) {
        printf(LOG_TAG "error, UART initialization failed: %d\n", ret);
        return -1;
    }
    printf(LOG_TAG "UART init port:%d, baudrate:%d\n", CONFIG_SMARTBOT_UART, CONFIG_SMARTBOT_UART_BAUDRATE);

    // 注册UART接收检查定时器
    g_uart_recv_check_timer = TimerRegisterCallback(_uart_recv_check_timer, NULL, UART_RECV_CHECK_TIME_MS);
    if (g_uart_recv_check_timer == -1) {
        printf(LOG_TAG "error, UART gx_timer_register\n");
        return -1;
    }

#ifdef CONFIG_SMARTBOT_APP_ENABLE_UART_AUDIO_UPLOAD
    // 初始化 audio 上传配置
    ret = uart_audio_upload_init();
    if (ret != 0) {
        printf(LOG_TAG "error, Audio upload init failed: %d\n", ret);
        return -1;
    }
#endif

    // 发送版本信息
    _send_version(0);

    return 0;
}

int32_t smartbot_uart_get_switch_status(SWITCH_TYPE type)
{
    OfflineVoiceConfigHandle *handle = uart_voice_config_get();

    switch (type) {
        case VAD_SWITCH:
            return handle->vad_config.vad_switch;
        case AWAKEN_SWITCH:
            return handle->awake_switch;
        default:
            return -1;
    }

    return 0;
}

int32_t uart_protocal_get_transport_type(void)
{
    OfflineVoiceConfigHandle *handle = uart_voice_config_get();

    return handle->transport_type;
}

int32_t smartbot_uart_response(PLC_EVENT *app_event)
{
    static uint8_t  wakeup_result[5] = {SEND_OFFLINE_VOICE_AWAKE_CMD, 0};
    static uint8_t  doa_result[5] = {SEND_OFFLINE_VOICE_DOA_CMD, 0};
    OfflineVoiceConfigHandle *handle    = uart_voice_config_get();

    // 唤醒事件
#ifdef CONFIG_SMARTBOT_APP_ENABLE_AWAKE_EVENT_REPORT
# ifdef CONFIG_SMARTBOT_APP_ENABLE_ONLY_ONE_KWS
    if (app_event->event_id >= 100 && app_event->event_id == smartbot_get_major_kws()+100) {
# else
    if (app_event->event_id >= 100) {
# endif
        printf(LOG_TAG "awake event_id: %d\n", app_event->event_id);

        if (handle->awake_switch == FUNCTION_CLOSE) {
            printf(LOG_TAG "awake_switch close break moudel awk\n");
            return 0;
        }
        int_to_big_endian(app_event->event_id, &wakeup_result[1]);
        uart_protocol_send(VOICE_CMD_WORD, sizeof(wakeup_result), &wakeup_result[0]);


        VSP_CONTEXT *context;
        unsigned int ctx_size;
        VspGetSRAMContext(app_event->ctx_index, &context, &ctx_size);
        int_to_big_endian(context->direction, &doa_result[1]);
        uart_protocol_send(VOICE_CMD_WORD, sizeof(doa_result), &doa_result[0]);
        printf(LOG_TAG "awake doa: %d\n", context->direction);
        return 0;
    }
#endif

    // 音频上传事件
#ifdef CONFIG_SMARTBOT_APP_ENABLE_UART_AUDIO_UPLOAD
    uart_audio_upload_response(app_event, CONFIG_SMARTBOT_APP_UART_AUDIO_UPLOAD_FALLBACK_NUM);
#else
    uart_audio_upload_response(app_event, 0);
#endif

    // 工厂测试事件
#ifdef CONFIG_SMARTBOT_APP_FUNC_ENABLE_FACTORY_TEST
    uart_factory_test_response(app_event);
#endif
    return 0;
}

static int32_t uart_voice_cmd_frame(SMARTBOT_FRAME *smartbot_frame)
{
    uint8_t sub_cmd = smartbot_frame->data[0];
    printf(LOG_TAG "voice_cmd: 0x%02X\n", sub_cmd);
    switch (sub_cmd) {
        case SET_AWAKE_GPIO_CMD:
            // 唤醒GPIO设置命令处理
            break;

        case SEND_MIC_DATA_CMD:
            // MIC数据发送命令处理
            break;

        case GET_MCU_VERSION_CMD:
            // 获取MCU版本命令处理
            if (smartbot_frame->data_len == 0x1) {
                printf(LOG_TAG "Received version request\n");
                _send_version(1);
                g_smartbot_init_flag = 1;
            } else if (smartbot_frame->data_len == 0x2) {
                printf(LOG_TAG "The module return success\n");
                g_smartbot_init_flag = 1;
            }
            break;

        case SET_MIC_PARAM_CMD:
            // MIC参数设置命令处理
            uart_audio_upload_param_cmd(smartbot_frame);
            break;

        case SET_SPK_PARAM_CMD:
            // SPK参数设置命令处理
            uart_spk_param_cmd(smartbot_frame);
            break;

        case RECV_SPK_STATUS_CMD:
            // 模组通知MCU当前SPK播放状态
            uart_spk_status_cmd(smartbot_frame);
            break;

        case RECV_SPK_DATA_CMD:
        {
            // SPK数据接收命令处理
            OfflineVoiceConfigHandle *handle = uart_voice_config_get();
            if (handle->spk_switch == FUNCTION_CLOSE) break;
            uart_spk_data_cmd(smartbot_frame);
            break;
        }

        case SET_OFFLINE_VOICE_CMD:
            uart_voice_config_cmd(smartbot_frame);
            break;

        case SEND_OFFLINE_VOICE_AWAKE_CMD:
            break;

        case MCU_DATA_QUERY:
    //         uart_data_query(smartbot_frame);
            break;

#ifdef CONFIG_SMARTBOT_APP_ENABLE_ONLY_ONE_KWS
        case SET_MAJOR_KWS_CMD:
            smartbot_set_major_kws(smartbot_frame->data[1]);
            break;
#endif

        case SET_OFFLINE_VOICE_3A_AUDIO_CMD:
        {
            // printf(LOG_TAG "SET_OFFLINE_VOICE_3A_AUDIO_CMD: %d\n", smartbot_frame->data[1]);
            // AudioUploadHandle *handle = uart_audio_upload_get_config();
            PLC_EVENT event = {0};
            if (smartbot_frame->data[1] == 0) {
                event.event_id = EVENT_START_UPLOAD_AUDIO_DATA;
                VspTriggerPlcEvent(event);
            }
            else {
                event.event_id = EVENT_STOP_UPLOAD_AUDIO_DATA;
                VspTriggerPlcEvent(event);
            }
            break;
        }
        case TEST_AUDIO_RECORD_PLAY:
        case TEST_AUDIO_LOOP:
        case TEST_GPIO:
    //         uart_factory_test_execute(smartbot_frame);
            break;
        case SET_USER_KWS:
            uart_user_kws_cmd(smartbot_frame);
            break;
        case FACTORY_TEST_AUDIO_PEAK_FREQ_CMD:
            uart_factory_test_start(smartbot_frame);
            break;
        default:
            printf(LOG_TAG "Unknown voice_cmd: 0x%02X\n", sub_cmd);
            break;
    }

    return 0;
}

int32_t smartbot_uart_loop(void)
{
    uart_protocol_send_check();

    SMARTBOT_FRAME *smartbot_frame = NULL;
    int32_t         ret            = -1;

    ret = uart_protocol_recv(&smartbot_frame, g_smb_uart_share_buf, sizeof(g_smb_uart_share_buf));

    // 处理接收到的命令
    if (ret >= 0) {
        switch (smartbot_frame->cmd) {
            case VOICE_CMD_WORD:
                uart_voice_cmd_frame(smartbot_frame);
                break;

            default:
                printf(LOG_TAG "Unknown command: 0x%02X\n", smartbot_frame->cmd);
                break;
        }
    }

    return 0;
}
