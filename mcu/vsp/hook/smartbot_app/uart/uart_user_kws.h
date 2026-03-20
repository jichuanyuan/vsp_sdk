#ifndef __UART_USER_KWS_H__
#define __UART_USER_KWS_H__

#include <uart_protocol.h>

/**
 * @brief 处理自定义唤醒词命令
 *
 * @param frame UART命令帧
 * @return int32_t 处理结果
 */
int32_t uart_user_kws_cmd(SMARTBOT_FRAME *frame);

#endif  // __UART_USER_KWS_H__