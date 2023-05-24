/* Voice Signal Preprocess
 * Copyright (C) 2001-2023 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_hook_easylogger.c
 *
 */

#define LOG_TAG "[HOOK]"

#undef LOG_LVL
#define HOOK_LOG_LVL ELOG_LVL_VERBOSE /* range: from ELOG_LVL_ASSERT to ELOG_LVL_VERBOSE */
#if defined(HOOK_LOG_LVL)
#define LOG_LVL HOOK_LOG_LVL
#endif

#include <autoconf.h>
#include <stdio.h>

#ifdef CONFIG_MCU_ENABLE_EASY_LOGGER
#include "../common/vsp_easylog.h"
#endif

#include "vsp_hook.h"

static void test_elog(void)
{
    /* 测试各个等级的日志输出 */
    log_a("hello 1");
    log_e("hello 2");
    log_w("hello 3");
    log_i("hello 4");
    log_d("hello 5");
    log_v("hello 6");
    /* elog_raw() 想要换行需要自己添加,而 log_x() 不需要 */
    elog_raw("hello 7\n");
    /* 触发断言。将运行 elog_user_assert_hook。所有日志信息将保存到flash中。 */
    ELOG_ASSERT(0);
}

//=================================================================================================
// Hook Event Process
int HookProcessInit(void)
{

#ifdef CONFIG_MCU_ENABLE_EASY_LOGGER
    /* 输出先前保存在flash中所有日志(首次运行时flash中无日志保存，会没有输出) */
    elog_flash_output_all();
    /* 输出先前保存在flash中最新保存的内容 */
    // elog_flash_output_recent(256);
    /* 清空保存的日志 */
    // elog_flash_clean();
    /* 测试日志的各种输出 */
    test_elog();
#endif

    return 0;
}

int HookEventResponse(PLC_EVENT plc_event)
{
    return 0;
}

int HookProcessTick(void)
{
    return 0;
}
