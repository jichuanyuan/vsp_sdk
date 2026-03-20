/**
 * @file smartbot_vad_config.h
 * @brief VAD滑动窗口配置文件
 * @author SmartBot Team
 * @date 2025-11-27
 */

#ifndef __SMARTBOT_VAD_CONFIG_H__
#define __SMARTBOT_VAD_CONFIG_H__

//=================================================================================================
// VAD 滑动窗口参数配置
//=================================================================================================

/**
 * @brief 滑动窗口大小(单位: 帧)
 *
 * 说明: 用于VAD状态过滤的窗口大小
 * 范围: 建议 5-20 帧
 * 默认: 10 帧
 */
#ifndef VAD_WINDOW_SIZE
#define VAD_WINDOW_SIZE         8
#endif

/**
 * @brief 激活阈值(单位: 帧)
 *
 * 说明: 窗口内VAD=1的帧数达到此阈值时,触发激活事件
 * 范围: 1 ~ VAD_WINDOW_SIZE
 * 默认: 7 帧 (即10帧中有7帧为1)
 *
 * 示例:
 *   - 设置为 7: 需要 70% 的帧为激活状态
 *   - 设置为 8: 需要 80% 的帧为激活状态
 */
#ifndef VAD_ACTIVE_THRESHOLD
#define VAD_ACTIVE_THRESHOLD    5
#endif

/**
 * @brief 非激活连续帧阈值(单位: 帧)
 *
 * 说明: 连续N帧VAD=0时,触发非激活事件
 * 范围: 1 ~ VAD_WINDOW_SIZE
 * 默认: 8 帧 (即连续8帧为0)
 *
 * 示例:
 *   - 设置为 8: 需要连续8帧为非激活状态
 *   - 设置为 10: 需要连续10帧为非激活状态
 *
 * 注意: 这是连续帧检测,不是窗口统计!
 *       例如: [0,1,0,0,0,0,0,0,0,0] 最长连续0只有8个
 *            [0,0,0,0,0,0,0,0,0,0] 连续10个0
 */
#ifndef VAD_INACTIVE_THRESHOLD
#define VAD_INACTIVE_THRESHOLD  8
#endif

//=================================================================================================
// 调试配置
//=================================================================================================

/**
 * @brief 启用详细日志输出
 *
 * 说明: 开启后会打印每帧的VAD状态和窗口详情
 * 0: 关闭详细日志
 * 1: 开启详细日志
 */
#ifndef VAD_DEBUG_VERBOSE
#define VAD_DEBUG_VERBOSE       0
#endif

/**
 * @brief 启用状态变化日志
 *
 * 说明: 开启后仅在VAD状态变化时打印日志
 * 0: 关闭
 * 1: 开启
 */
#ifndef VAD_DEBUG_STATE_CHANGE
#define VAD_DEBUG_STATE_CHANGE  0
#endif

//=================================================================================================
// 运行时配置
//=================================================================================================

/**
 * @brief 非激活连续帧阈值的最大值
 *
 * 说明: 运行时配置的上限,防止配置过大导致内存问题
 */
#ifndef VAD_INACTIVE_THRESHOLD_MAX
#define VAD_INACTIVE_THRESHOLD_MAX  10000
#endif

//=================================================================================================
// 参数校验
//=================================================================================================

#if VAD_ACTIVE_THRESHOLD > VAD_WINDOW_SIZE
#error "VAD_ACTIVE_THRESHOLD 不能大于 VAD_WINDOW_SIZE"
#endif

#if VAD_INACTIVE_THRESHOLD > VAD_INACTIVE_THRESHOLD_MAX
#error "VAD_INACTIVE_THRESHOLD 不能大于 VAD_INACTIVE_THRESHOLD_MAX"
#endif

#if VAD_ACTIVE_THRESHOLD < 1
#error "VAD_ACTIVE_THRESHOLD 必须大于等于 1"
#endif

#if VAD_INACTIVE_THRESHOLD < 1
#error "VAD_INACTIVE_THRESHOLD 必须大于等于 1"
#endif

//=================================================================================================
// 预设配置方案
//=================================================================================================

/**
 * 方案1: 保守模式 (不易触发,稳定性高)
 * #define VAD_WINDOW_SIZE         10
 * #define VAD_ACTIVE_THRESHOLD    8
 * #define VAD_INACTIVE_THRESHOLD  9
 */

/**
 * 方案2: 平衡模式 (默认配置)
 * #define VAD_WINDOW_SIZE         10
 * #define VAD_ACTIVE_THRESHOLD    7
 * #define VAD_INACTIVE_THRESHOLD  8   // 连续8帧为0
 */

/**
 * 方案3: 灵敏模式 (易触发,响应快)
 * #define VAD_WINDOW_SIZE         10
 * #define VAD_ACTIVE_THRESHOLD    6
 * #define VAD_INACTIVE_THRESHOLD  5   // 连续5帧为0
 */

/**
 * 方案4: 快速响应模式 (小窗口)
 * #define VAD_WINDOW_SIZE         5
 * #define VAD_ACTIVE_THRESHOLD    4
 * #define VAD_INACTIVE_THRESHOLD  3   // 连续3帧为0
 */

/**
 * 方案5: 超长非激活检测 (适合长时间静音判断)
 * #define VAD_WINDOW_SIZE         10
 * #define VAD_ACTIVE_THRESHOLD    7
 * #define VAD_INACTIVE_THRESHOLD  20  // 连续20帧为0
 */

#endif  // __SMARTBOT_VAD_CONFIG_H__

