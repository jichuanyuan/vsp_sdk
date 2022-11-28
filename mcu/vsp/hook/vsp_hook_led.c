/* Voice Signal Preprocess
 * Copyright (C) 2001-2022 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_hook_led.c
 *
 */

#include "vsp_hook.h"

#include <autoconf.h>
#include "../common/vsp_led_player.h"

#define LOG_TAG "[HOOK]"

#ifdef CONFIG_VSP_LED_LIGHTING_EFFECT_1

#define LED_HOLD_DURATION  100
#define LED_SETUP_DURATION 400
#define LED_FRAME_DURATION (LED_SETUP_DURATION << 16) | (LED_HOLD_DURATION & 0xFFFF)

/* 绿色呼吸灯 */
static const unsigned int vsp_mode_test_led_buffer[][2] = {
    {LED_FRAME_DURATION, 0xff00ff00},
    {LED_FRAME_DURATION, 0xff000000},
};

static const VSP_LED_TASK s_test_led_task = {
    .mode       = VSP_LED_MODE_MASTER,
    .origin     = 0,
    .frame_num  = sizeof(vsp_mode_test_led_buffer) / sizeof(vsp_mode_test_led_buffer[0]),
    .pixel_num  = 1,
    .frames     = (void *)vsp_mode_test_led_buffer,
};
#endif // CONFIG_VSP_LED_LIGHTING_EFFECT_1

#ifdef CONFIG_VSP_LED_LIGHTING_EFFECT_2

#define LED_HOLD_DURATION  300
#define LED_SETUP_DURATION 0
#define LED_FRAME_DURATION (LED_SETUP_DURATION << 16) | (LED_HOLD_DURATION & 0xFFFF)

/* 绿色灯闪烁 */
static const unsigned int vsp_mode_test_led_buffer[][2] = {
    {LED_FRAME_DURATION, 0xff00ff00},
    {LED_FRAME_DURATION, 0xff000000},
};

static const VSP_LED_TASK s_test_led_task = {
    .mode       = VSP_LED_MODE_MASTER,
    .origin     = 0,
    .frame_num  = sizeof(vsp_mode_test_led_buffer) / sizeof(vsp_mode_test_led_buffer[0]),
    .pixel_num  = 1,
    .frames     = (void *)vsp_mode_test_led_buffer,
};
#endif // CONFIG_VSP_LED_LIGHTING_EFFECT_2

#ifdef CONFIG_VSP_LED_LIGHTING_EFFECT_3
#define LED_HOLD_DURATION  100
#define LED_SETUP_DURATION 400
#define LED_FRAME_DURATION (LED_SETUP_DURATION << 16) | (LED_HOLD_DURATION & 0xFFFF)

/* 蓝色呼吸灯 */
static const unsigned int vsp_mode_test_led_buffer[][2] = {
    {LED_FRAME_DURATION, 0xffff0000},
    {LED_FRAME_DURATION, 0xff000000},
};

static const VSP_LED_TASK s_test_led_task = {
    .mode       = VSP_LED_MODE_MASTER,
    .origin     = 0,
    .frame_num  = sizeof(vsp_mode_test_led_buffer) / sizeof(vsp_mode_test_led_buffer[0]),
    .pixel_num  = 1,
    .frames     = (void *)vsp_mode_test_led_buffer,
};
#endif // CONFIG_VSP_LED_LIGHTING_EFFECT_3

#ifdef CONFIG_VSP_LED_LIGHTING_EFFECT_4

#define LED_HOLD_DURATION  300
#define LED_SETUP_DURATION 0
#define LED_FRAME_DURATION (LED_SETUP_DURATION << 16) | (LED_HOLD_DURATION & 0xFFFF)

/* 蓝色灯闪烁 */
static const unsigned int vsp_mode_test_led_buffer[][2] = {
    {LED_FRAME_DURATION, 0xffff0000},
    {LED_FRAME_DURATION, 0xff000000},
};

static const VSP_LED_TASK s_test_led_task = {
    .mode       = VSP_LED_MODE_MASTER,
    .origin     = 0,
    .frame_num  = sizeof(vsp_mode_test_led_buffer) / sizeof(vsp_mode_test_led_buffer[0]),
    .pixel_num  = 1,
    .frames     = (void *)vsp_mode_test_led_buffer,
};
#endif // CONFIG_VSP_LED_LIGHTING_EFFECT_4

#ifdef CONFIG_VSP_LED_LIGHTING_EFFECT_5

#define LED_HOLD_DURATION  0
#define LED_SETUP_DURATION 400
#define LED_FRAME_DURATION (LED_SETUP_DURATION << 16) | (LED_HOLD_DURATION & 0xFFFF)

/* 绿蓝呼吸灯交替点亮 */
static const unsigned int vsp_mode_test_led_buffer[][2] = {
    {LED_FRAME_DURATION, 0xff00ff00},
    {LED_FRAME_DURATION, 0xff000000},
    {LED_FRAME_DURATION, 0xffff0000},
    {LED_FRAME_DURATION, 0xff000000},
};

static const VSP_LED_TASK s_test_led_task = {
    .mode       = VSP_LED_MODE_MASTER,
    .origin     = 0,
    .frame_num  = sizeof(vsp_mode_test_led_buffer) / sizeof(vsp_mode_test_led_buffer[0]),
    .pixel_num  = 1,
    .frames     = (void *)vsp_mode_test_led_buffer,
};
#endif // CONFIG_VSP_LED_LIGHTING_EFFECT_5

#ifdef CONFIG_VSP_LED_LIGHTING_EFFECT_6

#define LED_HOLD_DURATION  100
#define LED_SETUP_DURATION 400
#define LED_FRAME_DURATION (LED_SETUP_DURATION << 16) | (LED_HOLD_DURATION & 0xFFFF)

/* 绿色和蓝色呼吸灯同时亮起熄灭 */
static const unsigned int vsp_mode_test_led_buffer[][2] = {
    {LED_FRAME_DURATION, 0xffffff00},
    {LED_FRAME_DURATION, 0xff000000},
};

static const VSP_LED_TASK s_test_led_task = {
    .mode       = VSP_LED_MODE_MASTER,
    .origin     = 0,
    .frame_num  = sizeof(vsp_mode_test_led_buffer) / sizeof(vsp_mode_test_led_buffer[0]),
    .pixel_num  = 1,
    .frames     = (void *)vsp_mode_test_led_buffer,
};
#endif // CONFIG_VSP_LED_LIGHTING_EFFECT_6

#ifdef CONFIG_VSP_LED_LIGHTING_EFFECT_7

#define LED_HOLD_DURATION  400
#define LED_SETUP_DURATION 0
#define LED_FRAME_DURATION (LED_SETUP_DURATION << 16) | (LED_HOLD_DURATION & 0xFFFF)

/* 绿蓝灯交替点亮熄灭 */
static const unsigned int vsp_mode_test_led_buffer[][2] = {
    {LED_FRAME_DURATION, 0xff00ff00},
    {LED_FRAME_DURATION, 0xffff0000},
};

static const VSP_LED_TASK s_test_led_task = {
    .mode       = VSP_LED_MODE_MASTER,
    .origin     = 0,
    .frame_num  = sizeof(vsp_mode_test_led_buffer) / sizeof(vsp_mode_test_led_buffer[0]),
    .pixel_num  = 1,
    .frames     = (void *)vsp_mode_test_led_buffer,
};
#endif // CONFIG_VSP_LED_LIGHTING_EFFECT_7

#ifdef CONFIG_VSP_LED_LIGHTING_EFFECT_8

#define LED_HOLD_DURATION  400
#define LED_SETUP_DURATION 0
#define LED_FRAME_DURATION (LED_SETUP_DURATION << 16) | (LED_HOLD_DURATION & 0xFFFF)

/* 绿色和蓝色灯同时亮起熄灭 */
static const unsigned int vsp_mode_test_led_buffer[][2] = {
    {LED_FRAME_DURATION, 0xffffff00},
    {LED_FRAME_DURATION, 0xff000000},
};

static const VSP_LED_TASK s_test_led_task = {
    .mode       = VSP_LED_MODE_MASTER,
    .origin     = 0,
    .frame_num  = sizeof(vsp_mode_test_led_buffer) / sizeof(vsp_mode_test_led_buffer[0]),
    .pixel_num  = 1,
    .frames     = (void *)vsp_mode_test_led_buffer,
};
#endif // CONFIG_VSP_8008C_LED_LIGHTING_EFFECT_8

#ifdef CONFIG_VSP_LED_LIGHTING_EFFECT_9

#define LED_HOLD_DURATION  0
#define LED_SETUP_DURATION 400
#define LED_FRAME_DURATION (LED_SETUP_DURATION << 16) | (LED_HOLD_DURATION & 0xFFFF)

/* 三色呼吸灯 */
static const unsigned int vsp_mode_test_led_buffer[][2] = {
    {LED_FRAME_DURATION, 0xffff0000},
    {LED_FRAME_DURATION, 0xff000000},
    {LED_FRAME_DURATION, 0xff00ff00},
    {LED_FRAME_DURATION, 0xff000000},
    {LED_FRAME_DURATION, 0xff0000ff},
    {LED_FRAME_DURATION, 0xff000000},
};

static const VSP_LED_TASK s_test_led_task = {
    .mode       = VSP_LED_MODE_MASTER,
    .origin     = 0,
    .frame_num  = sizeof(vsp_mode_test_led_buffer) / sizeof(vsp_mode_test_led_buffer[0]),
    .pixel_num  = 1,
    .loop_times = 0,
    .frames     = (void *)vsp_mode_test_led_buffer,
};

#endif // CONFIG_VSP_LED_LIGHTING_EFFECT_9

#ifdef CONFIG_VSP_LED_LIGHTING_EFFECT_10

#define LED_HOLD_DURATION  300
#define LED_SETUP_DURATION 0
#define LED_FRAME_DURATION (LED_SETUP_DURATION << 16) | (LED_HOLD_DURATION & 0xFFFF)

/* 三色流水灯 */
static const unsigned int vsp_mode_test_led_buffer[][2] = {
    {LED_FRAME_DURATION, 0xffff0000},
    {LED_FRAME_DURATION, 0xff00ff00},
    {LED_FRAME_DURATION, 0xff0000ff},
};

static const VSP_LED_TASK s_test_led_task = {
    .mode       = VSP_LED_MODE_MASTER,
    .origin     = 0,
    .frame_num  = sizeof(vsp_mode_test_led_buffer) / sizeof(vsp_mode_test_led_buffer[0]),
    .pixel_num  = 1,
    .loop_times = 0,
    .frames     = (void *)vsp_mode_test_led_buffer,
};

#endif // CONFIG_VSP_LED_LIGHTING_EFFECT_10

#ifdef CONFIG_VSP_LED_LIGHTING_EFFECT_11

#define LED_HOLD_DURATION  300
#define LED_SETUP_DURATION 0
#define LED_FRAME_DURATION (LED_SETUP_DURATION << 16) | (LED_HOLD_DURATION & 0xFFFF)

/* 多彩流水灯 */
static const unsigned int vsp_mode_test_led_buffer[][2] = {
    {LED_FRAME_DURATION, 0xffff0000},
    {LED_FRAME_DURATION, 0xffffff00},
    {LED_FRAME_DURATION, 0xff00ff00},
    {LED_FRAME_DURATION, 0xff00ffff},
    {LED_FRAME_DURATION, 0xff0000ff},
    {LED_FRAME_DURATION, 0xffff00ff},
};

static const VSP_LED_TASK s_test_led_task = {
    .mode       = VSP_LED_MODE_MASTER,
    .origin     = 0,
    .frame_num  = sizeof(vsp_mode_test_led_buffer) / sizeof(vsp_mode_test_led_buffer[0]),
    .pixel_num  = 1,
    .loop_times = 0,
    .frames     = (void *)vsp_mode_test_led_buffer,
};

#endif // CONFIG_VSP_LED_LIGHTING_EFFECT_11

#ifdef CONFIG_VSP_LED_LIGHTING_EFFECT_12

#define LED_HOLD_DURATION  0
#define LED_SETUP_DURATION 400
#define LED_FRAME_DURATION (LED_SETUP_DURATION << 16) | (LED_HOLD_DURATION & 0xFFFF)

/* 多彩呼吸灯 */
static const unsigned int vsp_mode_test_led_buffer[][2] = {
    {LED_FRAME_DURATION, 0xffff0000},
    {LED_FRAME_DURATION, 0xff000000},
    {LED_FRAME_DURATION, 0xffffff00},
    {LED_FRAME_DURATION, 0xff000000},
    {LED_FRAME_DURATION, 0xff00ff00},
    {LED_FRAME_DURATION, 0xff000000},
    {LED_FRAME_DURATION, 0xff00ffff},
    {LED_FRAME_DURATION, 0xff000000},
    {LED_FRAME_DURATION, 0xff0000ff},
    {LED_FRAME_DURATION, 0xff000000},
    {LED_FRAME_DURATION, 0xffff00ff},
    {LED_FRAME_DURATION, 0xff000000},
};

static const VSP_LED_TASK s_test_led_task = {
    .mode       = VSP_LED_MODE_MASTER,
    .origin     = 0,
    .frame_num  = sizeof(vsp_mode_test_led_buffer) / sizeof(vsp_mode_test_led_buffer[0]),
    .pixel_num  = 1,
    .loop_times = 3,
    .frames     = (void *)vsp_mode_test_led_buffer,
};

#endif // CONFIG_VSP_LED_LIGHTING_EFFECT_12



//=================================================================================================
// Hook Event Proces
int HookProcessInit(void)
{
    VspLedPlay(&s_test_led_task);

    return 0;
}

int HookEventResponse(PLC_EVENT plc_event)
{
    return 0;
}

int HookProcessTick(void)
{
    VspLedFlush();

    return 0;
}
