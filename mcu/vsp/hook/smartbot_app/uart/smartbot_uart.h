#ifndef __SMARTBOT_UART_H__
#define __SMARTBOT_UART_H__

#include <stdint.h>
#include "../../common/vsp_plc_event.h"

typedef enum {
    VAD_SWITCH,      /**< VAD开关 */
    AWAKEN_SWITCH,   /**< 唤醒开关 */
} SWITCH_TYPE;

/**
 * @brief 初始化UART协议模块
 *
 * @return int32_t 初始化结果，0表示成功，负值表示失败
 */
int32_t smartbot_uart_init(void);

/**
 * @brief 处理UART协议响应事件
 *
 * @param app_event 应用事件指针，包含事件相关信息
 * @return int32_t 处理结果，0表示成功，负值表示失败
 */
int32_t smartbot_uart_response(PLC_EVENT *app_event);

/**
 * @brief UART协议主循环处理函数
 *
 * @return int32_t 处理结果，0表示成功，负值表示失败
 */
int32_t smartbot_uart_loop(void);

/**
 * @brief 获取指定开关的状态
 *
 * @param type 开关类型，参考SWITCH_TYPE枚举定义
 * @return int32_t 开关状态，0表示关闭，1表示开启，负值表示获取失败
 */
int32_t smartbot_uart_get_switch_status(SWITCH_TYPE type);

/**
 * @brief 获取传输类型
 *
 * @return int32_t 传输类型
 */
int32_t smartbot_uart_get_transport_type(void);

#endif // __UART_PROTOCOL_H__