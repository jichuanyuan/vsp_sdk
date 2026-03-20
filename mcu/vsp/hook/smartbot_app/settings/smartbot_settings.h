/**
 * @file smartbot_settings.h
 * @brief Smartbot 配置管理模块
 * @details 提供系统配置参数的设置和获取接口，包括扬声器状态、VAD阈值、关键词配置等
 * @copyright Copyright (C) 2001-2026 NationalChip Co., Ltd
 */

#ifndef __SMARTBOT_SETTINGS_H__
#define __SMARTBOT_SETTINGS_H__

/**
 * @brief 初始化配置管理模块
 * @details 初始化共享缓冲区，设置默认参数值：
 *          - spk_status = 0 (扬声器关闭)
 *          - vad_aec_thd = 600 (VAD AEC阈值)
 *          - vad_no_aec_thd = 300 (VAD无AEC阈值)
 * @return 0: 成功, -1: 失败（无法获取context header）
 * @note 必须在使用其他接口前调用此函数
 */
int smartbot_settings_init(void);

/**
 * @brief 设置扬声器状态
 * @param status 扬声器状态
 *               - 0: 扬声器关闭/静音
 *               - 1: 扬声器开启/播放中
 * @return 0: 成功
 *         -1: 模块未初始化
 *         -2: 参数无效（status不是0或1）
 * @note 此状态用于VAD算法判断是否需要进行回声消除(AEC)
 */
int smartbot_set_spk_status(int status);

/**
 * @brief 设置VAD AEC阈值
 * @param thd VAD检测阈值（有回声消除时使用）
 *            取值范围: 0-1000
 * @return 0: 成功
 *         -1: 模块未初始化
 *         -2: 参数无效（thd超出范围）
 * @note 当扬声器播放时(spk_status=1)，使用此阈值进行VAD检测
 * @see smartbot_set_spk_status
 */
int smartbot_set_vad_aec_thd(int thd);

/**
 * @brief 设置VAD无AEC阈值
 * @param thd VAD检测阈值（无回声消除时使用）
 *            取值范围: 0-1000
 * @return 0: 成功
 *         -1: 模块未初始化
 *         -2: 参数无效（thd超出范围）
 * @note 当扬声器静音时(spk_status=0)，使用此阈值进行VAD检测
 * @see smartbot_set_spk_status
 */
int smartbot_set_vad_no_aec_thd(int thd);

/**
 * @brief 设置主关键词ID
 * @param major_kws 0对应100，1对应101，依此类推
 *                  主关键词的ID值
 *                  具体取值由应用层定义，通常对应唤醒词或主要命令词
 * @return 0: 成功
 * @note 主关键词通常用于标识当前激活的唤醒词或命令词集合
 * @see smartbot_get_major_kws
 */
int smartbot_set_major_kws(int major_kws);

/**
 * @brief 获取当前主关键词ID
 * @return 当前设置的主关键词ID
 * @see smartbot_set_major_kws
 */
int smartbot_get_major_kws(void);

#endif  // __SMARTBOT_SETTINGS_H__
