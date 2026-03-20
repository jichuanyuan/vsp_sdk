#ifndef __SMARTBOT_VAD_H__
#define __SMARTBOT_VAD_H__

#include "../../common/vsp_plc_event.h"

// VAD 状态定义
typedef enum {
    VAD_STATE_INACTIVE = 0,     // 非激活状态
    VAD_STATE_ACTIVE   = 1      // 激活状态
} VAD_STATE;

/**
 * @brief 初始化VAD模块
 * @return 0: 成功, 非0: 失败
 */
int smartbot_vad_init(void);

/**
 * @brief 处理VAD事件响应
 * @param app_event PLC事件指针
 * @return 0: 成功, 非0: 失败
 */
int smartbot_vad_response(PLC_EVENT *app_event);

/**
 * @brief 重置VAD模块
 * @return 0: 成功, 非0: 失败
 */
int smartbot_vad_reset(void);

/**
 * @brief 设置非激活连续帧阈值
 * @param threshold 连续帧阈值 (1 ~ VAD_INACTIVE_THRESHOLD_MAX)
 * @return 0: 成功, -1: 参数错误
 *
 * 说明: 设置连续N帧VAD=0时触发非激活事件
 * 示例: smartbot_vad_set_inactive_threshold(10); // 连续10帧为0触发非激活
 */
int smartbot_vad_set_inactive_threshold(int threshold);

/**
 * @brief 获取当前非激活连续帧阈值
 * @return 当前阈值
 */
int smartbot_vad_get_inactive_threshold(void);

/**
 * @brief 获取当前VAD状态
 * @return 当前VAD状态 (0: 非激活, 1: 激活)
 */
VAD_STATE smartbot_vad_get_state(void);

/**
 * @brief 设置VAD状态
 * @param state 要设置的状态 (0: 非激活, 1: 激活)
 * @return 0: 成功, -1: 参数错误
 *
 * 说明: 强制设置VAD状态,会触发相应的事件
 * 注意: 此接口会重置连续非激活帧计数
 */
int smartbot_vad_set_state(VAD_STATE state);

#endif  // __SMARTBOT_VAD_H__
