#ifndef __SMARTBOT_LED_H__
#define __SMARTBOT_LED_H__

#include "../../common/vsp_plc_event.h"

/**
 * @brief 初始化LED模块
 * @return 0: 成功, 非0: 失败
 */
int smartbot_led_init(void);

/**
 * @brief 处理LED事件响应
 * @param app_event PLC事件指针
 * @return 0: 成功, 非0: 失败
 */
int smartbot_led_response(PLC_EVENT *app_event);

#endif  // __SMARTBOT_LED_H__
