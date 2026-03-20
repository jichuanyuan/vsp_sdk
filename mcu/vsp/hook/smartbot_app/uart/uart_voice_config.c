#include <autoconf.h>
#include <stdio.h>

#include <driver/audio_mic.h>

#include <smartbot_vad.h>
#include <smartbot_settings.h>
#include <uart_audio_upload.h>

#include "uart_voice_config.h"

#define LOG_TAG "[VC]"

#define  VAD_DEACTIVATE_THRESHOLD 150
#define  SPL_DEACTIVATE_THRESHOLD 150
#define  MIC_PICKUP_TIMEOUT_S 3
#define  CONFIG_AEC_VAD_THRESHOLD 150
#define  CONFIG_NON_AEC_VAD_THRESHOLD 150

static OfflineVoiceConfigHandle g_offline_voice_config_handle = {
    .awake_switch              = FUNCTION_OPEN,
    .mic_switch                = FUNCTION_OPEN,
    .spk_switch                = FUNCTION_CLOSE,
    .transport_type            = UART_CHANNEL,
    .vad_config.vad_switch     = FUNCTION_CLOSE,
    .vad_config.vad_timeout_ms = VAD_DEACTIVATE_THRESHOLD,
    .pickup_tmo                = MIC_PICKUP_TIMEOUT_S,
    .vad_aec_thd               = CONFIG_AEC_VAD_THRESHOLD,
    .vad_no_aec_thd            = CONFIG_NON_AEC_VAD_THRESHOLD,
    .spl_thd                   = SPL_DEACTIVATE_THRESHOLD,
};

OfflineVoiceConfigHandle *uart_voice_config_get(void)
{
    return &g_offline_voice_config_handle;
}

/**
 * @brief 处理离线语音芯片设置数据命令
 * @param frame UART命令帧
 * @return 0成功，非0失败
 */
int32_t uart_voice_config_cmd(SMARTBOT_FRAME *frame)
{
    if (frame->data_len < 2) {
        printf(LOG_TAG "Voice config data length is insufficient: %u, expected at least 2\n", frame->data_len);
        return -1;
    }

    static uint8_t result[3] = {0};
    OfflineVoiceConfigHandle *handle = &g_offline_voice_config_handle;
    uint8_t config_cmd = frame->data[1];
    int32_t need_send_response = 1; // 标记是否需要发送应答

    result[0] = SET_OFFLINE_VOICE_CMD;
    result[1] = config_cmd;
    result[2] = OPERATION_FAILURE;

    switch (config_cmd) {
        case TRANSPORT_CHANNEL_TYPE_SET: {
            handle->transport_type = frame->data[2];

            // todo 后续若支持i2s，这里需要增加切换接口
            switch (handle->transport_type) {
                case UART_CHANNEL: {
                    printf(LOG_TAG "Use Uart\n");
                    result[2] = OPERATION_SUCCESS;
                    break;
                }
                case I2S_CHANNEL: {
                    printf(LOG_TAG "I2S is not currently supported\n");
                    result[2] = OPERATION_FAILURE;
                    break;
                }
                default:
                    printf(LOG_TAG "error, unsupported transport type: %d\n", handle->transport_type);
                    break;
            }
            break;
        }
        case MIC_SWITCH_CTRL: {
            handle->mic_switch = frame->data[2];
            printf(LOG_TAG "recv mic_switch: %d\n", handle->mic_switch);
            result[2] = OPERATION_SUCCESS;

            uart_protocol_send(VOICE_CMD_WORD, sizeof(result), &result[0]);
            need_send_response = 0;

#ifdef CONFIG_SMARTBOT_APP_ENABLE_MIC_HARDWARE_CONTROL
            if (handle->mic_switch == FUNCTION_CLOSE) {
                AudioInSetMicEnable(0x00); // 关闭麦克风采集
            } else {
                AudioInSetMicEnable(0xFF); // 打开麦克风采集
            }
#endif

            break;
        }
        case PICKUP_TIMEOUT_SET: {
            if (frame->data_len == 3) {
                handle->pickup_tmo = frame->data[2];
            } else if (frame->data_len == 6) {
                handle->pickup_tmo =  (uint32_t)frame->data[2] << 24 |
                                      (uint32_t)frame->data[3] << 16 |
                                      (uint32_t)frame->data[4] << 8  |
                                      (uint32_t)frame->data[5];
            } else {
                printf(LOG_TAG "error, pickup timeout data length is invalid: %u, expected 3 or 6\n", frame->data_len);
                break;
            }
            if (handle->pickup_tmo > 4000000 || handle->pickup_tmo == 0) {
                printf(LOG_TAG "error, pickup timeout expected > 0 and <= 4000000\n");
                break;
            }

            printf(LOG_TAG "recv pickup_tmo set: %d\n", handle->pickup_tmo);
            uart_audio_upload_set_timeout_s(handle->pickup_tmo);
            result[2] = OPERATION_SUCCESS;
            break;
        }
        case SPK_SWITCH_CTRL: {
            handle->spk_switch = frame->data[2];
            printf(LOG_TAG "recv spk_switch: %d\n", handle->spk_switch);
            result[2] = OPERATION_SUCCESS;
            break;
        }
        case WAKEUP_SWITCH_CTRL: {
            handle->awake_switch = frame->data[2];
            printf(LOG_TAG "recv awake_switch: %d\n", handle->awake_switch);
            result[2] = OPERATION_SUCCESS;
            break;
        }
        case VAD_PARAM_SET: {
            uint8_t vad_config_data = frame->data[2];
            if (vad_config_data == 0) {
                handle->vad_config.vad_switch = FUNCTION_CLOSE;
                PLC_EVENT event = {0};
                event.event_id = EVENT_STOP_UPLOAD_AUDIO_DATA;
                VspTriggerPlcEvent(event);
            } else {
                handle->vad_config.vad_switch = FUNCTION_OPEN;
                smartbot_vad_reset();
                AudioUploadHandle *audio_upload_handle = uart_audio_upload_get_config();
                if (audio_upload_handle->send_audio_flag == 1) {
                    smartbot_vad_set_state(VAD_STATE_ACTIVE);
                }
                // 设置VAD超时时间
                if (vad_config_data == 1) {  // 使用 SDK 默认值
                    handle->vad_config.vad_timeout_ms = VAD_DEACTIVATE_THRESHOLD;
                } else {
                    handle->vad_config.vad_timeout_ms = vad_config_data;
                }
                smartbot_vad_set_inactive_threshold(handle->vad_config.vad_timeout_ms);
            }
            printf(LOG_TAG "recv vad_switch:%d, data_len:%d, tmo_ms:%d\n",
                            handle->vad_config.vad_switch,
                            frame->data_len,
                            handle->vad_config.vad_timeout_ms * 40);
            result[2] = OPERATION_SUCCESS;
            break;
        }
        case MODULE_AWAKE_SET: {
            uint8_t module_awake_data = frame->data[2];
            printf(LOG_TAG "recv module_awake event: %d\n", module_awake_data);
            // if (module_awake_data == 1) {
            //     APP_EVENT event = {0};
            //     event.event_id = EVENT_MODULE_AWAKE;
            //     ovp_trigger_app_event(&event);
            //     result[2] = OPERATION_SUCCESS;
            // }
            break;
        }
        case MODULE_TIMEOUT_SET: {
#ifdef CONFIG_DISABLE_WAKE_TIMEOUT
            printf(LOG_TAG "disable_wake_timeout, set module timeout invalid!!!\n");
            result[2] = OPERATION_SUCCESS;
            break;
#endif
            uint8_t module_timeout_data = frame->data[2];
            printf(LOG_TAG "recv module_tmo event: %d\n", module_timeout_data);
            // if (module_timeout_data == 1) {
            //     APP_EVENT event = {0};
            //     event.event_id = EVENT_MODULE_TIMEOUT;
            //     ovp_trigger_app_event(&event);
            //     result[2] = OPERATION_SUCCESS;
            // }
            break;
        }
        case AWAKEN_TIMEOUT_SET: {
            uint32_t awaken_timeout_data = 0;
            if (frame->data_len == 3) {
                awaken_timeout_data = frame->data[2];
            } else if (frame->data_len == 6) {
                awaken_timeout_data = (uint32_t)frame->data[2] << 24 |
                                      (uint32_t)frame->data[3] << 16 |
                                      (uint32_t)frame->data[4] << 8  |
                                      (uint32_t)frame->data[5];
            } else {
                printf(LOG_TAG "error, awaken timeout data length is invalid: %u, expected 3 or 6\n", frame->data_len);
                break;
            }
            if (awaken_timeout_data > 4000000 || awaken_timeout_data == 0) {
                printf(LOG_TAG "error, awaken timeout expected > 0 and <= 4000000\n");
                break;
            }

            printf(LOG_TAG "recv awaken_tmo set: %d\n", awaken_timeout_data);
            // extern void app_set_awaken_timeout_s(uint32_t timeout_s);
            // app_set_awaken_timeout_s(awaken_timeout_data);
            // result[2] = OPERATION_SUCCESS;
            break;
        }
        case VAD_THRESHOLD_SET: {
            if (frame->data_len == 3) {
                handle->vad_aec_thd = frame->data[2];
                handle->vad_no_aec_thd = handle->vad_aec_thd / 2;
            } else if (frame->data_len == 4) {
                handle->vad_aec_thd = frame->data[2];
                handle->vad_no_aec_thd = frame->data[3];
            } else {
                printf(LOG_TAG "error, vad threshold data length is invalid: %u, expected 3 or 4\n", frame->data_len);
                break;
            }

            printf(LOG_TAG "recv vad_thd set: aec:%d, non_aec:%d\n", handle->vad_aec_thd, handle->vad_no_aec_thd);
            smartbot_set_vad_aec_thd(handle->vad_aec_thd*10);
            smartbot_set_vad_no_aec_thd(handle->vad_no_aec_thd*10);

            result[2] = OPERATION_SUCCESS;
            break;
        }
        case DENOISE_SET: {
            int32_t denoise_data = frame->data[2];
            printf(LOG_TAG "recv denoise set: %d\n", denoise_data);
            if ((denoise_data >= 0 && denoise_data <= 3) || (denoise_data == 0xFF)) {
                // vpa_set_process_mode(VPA_PROCESS_MODE_DENOISE, &denoise_data);
                result[2] = OPERATION_SUCCESS;
            } else {
                printf(LOG_TAG "error, denoise data is invalid: %d, expected 0-3 or 0xFF\n", denoise_data);
            }
            break;
        }
        case UPLOAD_AUDIO_GAIN_SET: {
            uint8_t upload_gain_data = frame->data[2];
            printf(LOG_TAG "recv upload_gain set: %d\n", upload_gain_data);
            if (upload_gain_data >= 0) {
                smartbot_set_asr_out_gain(upload_gain_data);
                result[2] = OPERATION_SUCCESS;
            } else {
                printf(LOG_TAG "error, upload gain data is invalid: %d, expected >= 0\n", upload_gain_data);
            }
            break;
        }
        case RESET_VAD_SET: {
            uint8_t vad_reset_data = frame->data[2];
            printf(LOG_TAG "recv vad_reset set: %d\n", vad_reset_data);

            break;
        }
        case SPL_THD_SET: {
            if (frame->data_len == 3) {
                handle->spl_thd = frame->data[2];
                if (handle->spl_thd > 0) {
                    printf(LOG_TAG "recv spl_thd set: %d\n", handle->spl_thd);
                    // vad_set_db_spl_threshold(handle->spl_thd);
                    result[2] = OPERATION_SUCCESS;
                } else {
                    printf(LOG_TAG "error, spl threshold data is invalid: %d, expected > 0\n", handle->spl_thd);
                }
            } else {
                printf(LOG_TAG "error, spl threshold data length is invalid: %u, expected 3\n", frame->data_len);
            }
            break;
        }
        case FLOW_CTRL_GPIO_SET: {
#ifdef CONFIG_ENABLE_GPIO_FLOW_CTRL
            uint8_t fc_io_data = frame->data[2];
            printf(LOG_TAG "recv set_fc_io set: %d\n", fc_io_data);
            spk_io_fc_set_io(fc_io_data);
            if (spk_io_fc_init() == 0) {
                result[2] = OPERATION_SUCCESS;
            }
#else
            result[2] = OPERATION_FAILURE;
#endif
            break;
        }
        default: {
            result[2] = OPERATION_FAILURE;
            break;
        }
    }

    if (need_send_response == 1)
        uart_protocol_send(VOICE_CMD_WORD, sizeof(result), &result[0]);

    printf(LOG_TAG "========= vad{sw:%d,tmo:%d,th:%d,%d} awk{%d} mic{%d} spk{%d} spl_thd{%d} ========\n"
                , handle->vad_config.vad_switch
                , handle->vad_config.vad_timeout_ms
                , handle->vad_aec_thd
                , handle->vad_no_aec_thd
                , handle->awake_switch
                , handle->mic_switch
                , handle->spk_switch
                , handle->spl_thd);

    return 0;
}