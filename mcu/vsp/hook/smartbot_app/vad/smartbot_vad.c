#include <stdio.h>
#include <string.h>

#include <uart_voice_config.h>
#include <uart_audio_upload.h>
#include "../../vsp_buffer.h"
#include "smartbot_vad.h"
#include "smartbot_vad_config.h"


#define LOG_TAG "[VAD]"

// VAD 滑动窗口结构
typedef struct {
    unsigned char window[VAD_WINDOW_SIZE];  // 滑动窗口缓冲区
    int           write_index;              // 写入位置
    int           active_count;             // 窗口内激活帧数量
    int           consecutive_inactive;     // 连续非激活帧计数
    VAD_STATE     current_state;            // 当前VAD状态
    int           initialized;              // 初始化标志
    int           inactive_threshold;       // 非激活连续帧阈值(运行时可配置)
} VAD_WINDOW;

// 全局VAD窗口实例
static VAD_WINDOW g_vad_window = {0};
static int g_inactive_threshold = VAD_INACTIVE_THRESHOLD;

/**
 * @brief 初始化VAD滑动窗口
 */
static void _vad_window_init(VAD_WINDOW *window)
{
    memset(window->window, 0, sizeof(window->window));
    window->write_index          = 0;
    window->active_count         = 0;
    window->consecutive_inactive = 0;
    window->current_state        = VAD_STATE_INACTIVE;
    window->initialized          = 1;
    window->inactive_threshold   = g_inactive_threshold;  // 使用默认值
}

/**
 * @brief 更新VAD滑动窗口
 * @param window VAD窗口指针
 * @param vad_value 当前帧的VAD值 (0或1)
 * @return 当前VAD状态 (0: 非激活, 1: 激活)
 */
static int _vad_window_update(VAD_WINDOW *window, unsigned char vad_value)
{
    // 首次使用时初始化
    if (!window->initialized) {
        _vad_window_init(window);
    }

    // 获取将被覆盖的旧值
    unsigned char old_value = window->window[window->write_index];

    // 写入新值
    unsigned char new_value = (vad_value > 0) ? 1 : 0;
    window->window[window->write_index] = new_value;

    // 更新激活帧计数(用于激活检测的窗口统计)
    if (old_value == 1 && new_value == 0) {
        window->active_count--;  // 旧值是1,新值是0,计数减1
    } else if (old_value == 0 && new_value == 1) {
        window->active_count++;  // 旧值是0,新值是1,计数加1
    }

    // 更新连续非激活帧计数(用于非激活检测的连续帧统计)
    if (new_value == 0) {
        window->consecutive_inactive++;  // 当前帧是0,连续计数+1
    } else {
        window->consecutive_inactive = 0;  // 当前帧是1,连续计数清零
    }

    // 更新写入位置(循环)
    window->write_index = (window->write_index + 1) % VAD_WINDOW_SIZE;

    // 状态转换逻辑
    PLC_EVENT event = {0};

#if VAD_DEBUG_VERBOSE
    VAD_STATE old_state = window->current_state;
#endif

    if (window->current_state == VAD_STATE_INACTIVE) {
#if VAD_DEBUG_STATE_CHANGE
        printf(LOG_TAG "非激活状态\n");
#endif
        // 当前是非激活状态,检查是否满足激活条件
        // 激活检测: 使用窗口统计 (窗口内有N帧为1)
        if (window->active_count >= VAD_ACTIVE_THRESHOLD) {
            window->current_state = VAD_STATE_ACTIVE;
            window->consecutive_inactive = 0;  // 切换到激活状态,清零连续非激活计数
            event.event_id = EVENT_START_UPLOAD_AUDIO_DATA;
            VspTriggerPlcEvent(event);
            printf(LOG_TAG "VAD状态变化: 非激活 -> 激活 (窗口内激活帧: %d/%d)\n",
                   window->active_count, VAD_WINDOW_SIZE);
        }
    } else {
#if VAD_DEBUG_STATE_CHANGE
        printf(LOG_TAG "激活状态\n");
#endif
        // 当前是激活状态,检查是否满足非激活条件
        // 非激活检测: 使用连续帧统计 (连续N帧为0)
        if (window->consecutive_inactive >= window->inactive_threshold) {
            window->current_state = VAD_STATE_INACTIVE;
            event.event_id = EVENT_STOP_UPLOAD_AUDIO_DATA;
            VspTriggerPlcEvent(event);
            printf(LOG_TAG "VAD状态变化: 激活 -> 非激活 (连续非激活帧: %d, 阈值: %d)\n",
                   window->consecutive_inactive, window->inactive_threshold);
        }
    }

    // 如果状态发生变化,打印详细信息
#if VAD_DEBUG_VERBOSE
    if (old_state != window->current_state) {
        printf(LOG_TAG "窗口详情: [");
        for (int i = 0; i < VAD_WINDOW_SIZE; i++) {
            int idx = (window->write_index + i) % VAD_WINDOW_SIZE;
            printf("%d", window->window[idx]);
            if (i < VAD_WINDOW_SIZE - 1) printf(",");
        }
        printf("] 激活帧数: %d, 连续非激活: %d\n",
               window->active_count, window->consecutive_inactive);
    }
#endif

    return window->current_state;
}

/**
 * @brief 获取当前VAD状态
 * @param window VAD窗口指针
 * @return 当前VAD状态 (0: 非激活, 1: 激活)
 */
__attribute__((unused))
static int _vad_window_get_state(VAD_WINDOW *window)
{
    return window->current_state;
}

int smartbot_vad_init(void)
{
    printf(LOG_TAG "VAD模块初始化\n");
#if VAD_DEBUG_VERBOSE
    printf(LOG_TAG "窗口大小: %d帧\n", VAD_WINDOW_SIZE);
    printf(LOG_TAG "激活阈值: 窗口内%d帧为1\n", VAD_ACTIVE_THRESHOLD);
    printf(LOG_TAG "非激活阈值: 连续%d帧为0\n", VAD_INACTIVE_THRESHOLD);
#endif

    // 初始化滑动窗口
    _vad_window_init(&g_vad_window);

    return 0;
}

int smartbot_vad_response(PLC_EVENT *app_event)
{
    if (app_event->event_id != DSP_PROCESS_DONE_EVENT_ID) { // 只处理DSP处理完成事件
        return 0;
    }

    OfflineVoiceConfigHandle *h = uart_voice_config_get();

    if (h->vad_config.vad_switch == FUNCTION_CLOSE) {
        return 0;
    }

    VSP_CONTEXT *context;
    unsigned int ctx_size;

    // 获取context
    VspGetSRAMContext(app_event->ctx_index, &context, &ctx_size);

    // 获取原始VAD值
    unsigned char raw_vad = context->vad;

    // 通过滑动窗口过滤
    _vad_window_update(&g_vad_window, raw_vad);

#if VAD_DEBUG_VERBOSE
    printf(LOG_TAG "[%d] 原始VAD: %d, 窗口激活帧: %d/%d, 连续非激活: %d\n",
           context->ctx_index,
           raw_vad,
           g_vad_window.active_count,
           VAD_WINDOW_SIZE,
           g_vad_window.consecutive_inactive);
#endif

    return 0;
}

int smartbot_vad_reset(void)
{
    _vad_window_init(&g_vad_window);
    printf(LOG_TAG "VAD模块已重置\n");
    return 0;
}

int smartbot_vad_set_inactive_threshold(int threshold)
{
    // 参数校验
    if (threshold < 1 || threshold > VAD_INACTIVE_THRESHOLD_MAX) {
        printf(LOG_TAG "错误: 非激活阈值超出范围 [1, %d], 当前值: %d\n",
               VAD_INACTIVE_THRESHOLD_MAX, threshold);
        return -1;
    }

    g_inactive_threshold = threshold;
    g_vad_window.inactive_threshold = g_inactive_threshold;

    printf(LOG_TAG "非激活连续帧阈值已设置为: %d\n", g_vad_window.inactive_threshold);

    return 0;
}

int smartbot_vad_get_inactive_threshold(void)
{
    return g_vad_window.inactive_threshold;
}

VAD_STATE smartbot_vad_get_state(void)
{
    return g_vad_window.current_state;
}

int smartbot_vad_set_state(VAD_STATE state)
{
    g_vad_window.current_state = state;
    return 0;
}
