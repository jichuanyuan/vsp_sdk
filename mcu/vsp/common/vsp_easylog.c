#include <autoconf.h>
#include "vsp_easylog.h"

/* EasyLogger断言钩子方法 */
static void elog_user_assert_hook(const char *ex, const char *func, size_t line)
{
    /* 失能日志输出锁 */
    elog_output_lock_enabled(false);
    /* 失能 EasyLogger 的 Flash 插件自带同步锁（Flash 插件自带方法） */
    elog_flash_lock_enabled(false);
    /* 输出断言信息 */
    elog_a("elog", "(%s) has assert failed at %s:%ld.\n", ex, func, line);
    /* 将缓冲区中所有日志保存至 Flash（Flash 插件自带方法） */
#ifdef ELOG_FLASH_USING_BUF_MODE
    elog_flash_flush();
#endif
    while (1) ;
}

int easylog_init(void)
{
    /* 初始化 EasyFlash 和 EasyLogger */
    if ((easyflash_init() == EF_NO_ERR) && (elog_init() == ELOG_NO_ERR)) {
        /* 设置 EasyLogger 日志格式 */
        elog_set_fmt(ELOG_LVL_ASSERT, ELOG_FMT_ALL & ~ELOG_FMT_P_INFO & ~ELOG_FMT_TIME & ~ELOG_FMT_T_INFO);
        elog_set_fmt(ELOG_LVL_ERROR, ELOG_FMT_LVL | ELOG_FMT_TAG);
        elog_set_fmt(ELOG_LVL_WARN, ELOG_FMT_LVL | ELOG_FMT_TAG);
        elog_set_fmt(ELOG_LVL_INFO, ELOG_FMT_LVL | ELOG_FMT_TAG);
        elog_set_fmt(ELOG_LVL_DEBUG, ELOG_FMT_ALL & ~(ELOG_FMT_FUNC | ELOG_FMT_P_INFO | ELOG_FMT_T_INFO));
        elog_set_fmt(ELOG_LVL_VERBOSE, ELOG_FMT_ALL & ~(ELOG_FMT_FUNC | ELOG_FMT_P_INFO | ELOG_FMT_T_INFO));
        /* 初始化 EasyLogger Flash 插件 */
        elog_flash_init();
        /* 设置 EasyLogger 断言钩子，设置在 elog_start() 之前，因为此函数内部有断言检查，也可以不设置使用自带的 */
        elog_assert_set_hook(elog_user_assert_hook);
        /* 开始 EasyLogger */
        elog_start();

        return 0;
    } else {
        return -1;
    }
}

void easylog_deinit(void)
{
    elog_deinit();
}
