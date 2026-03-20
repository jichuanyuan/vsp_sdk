#ifndef __UART_VOICE_CONFIG_H__
#define __UART_VOICE_CONFIG_H__

#include <stdint.h>
#include <uart_protocol.h>

/**
 * @brief 离线语音配置结构体
 */
typedef struct  {
    uint8_t transport_type;     // 传输类型
    uint8_t mic_switch;         // mic数据上报开关
    uint8_t spk_switch;         // spk播放开关
    uint8_t awake_switch;       // 唤醒功能开关
    VAD_CONFIG vad_config;      // vad功能开关和配置
    uint32_t pickup_tmo;
    uint8_t vad_aec_thd;
    uint8_t vad_no_aec_thd;
    uint8_t spl_thd;
} OfflineVoiceConfigHandle;

/**
 * @brief 获取离线语音配置
 *
 * @return OfflineVoiceConfigHandle* 离线语音配置
 */
OfflineVoiceConfigHandle *uart_voice_config_get(void);

/**
 * @brief 处理离线语音芯片设置数据命令
 *
 * @param frame UART命令帧
 * @return int32_t 处理结果
 */
int32_t uart_voice_config_cmd(SMARTBOT_FRAME *frame);

#endif  // __UART_VOICE_CONFIG_H__