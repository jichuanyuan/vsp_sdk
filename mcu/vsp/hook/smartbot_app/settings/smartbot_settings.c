#include <autoconf.h>
#include <stdio.h>

#include <vsp_context.h>
#include <vsp_param.h>
#include <base_addr.h>

#include "../../vsp_buffer.h"

#include "smartbot_settings.h"

#define LOG_TAG "[SMB_SET]"

#define CACHE_LINE_SIZE 128

#define CACHE_ALIGNED_VAR(type, name) \
    static struct __attribute__((aligned(CACHE_LINE_SIZE))) { \
        type data; \
        uint8_t _pad[(CACHE_LINE_SIZE - sizeof(type) % CACHE_LINE_SIZE) % CACHE_LINE_SIZE]; \
    } _cached_##name; \
    static type * const name = &_cached_##name.data

#define CACHE_ALIGNED_SIZE(name)  (sizeof(_cached_##name))
#define CACHE_ALIGNED_ADDR(name)  ((void*)&_cached_##name)

// s_olab_op_param 是指向静态分配内存的常量指针，不会为NULL
CACHE_ALIGNED_VAR(VSP_VPA_OLAB_OP_PARAM, s_olab_op_param);

// 初始化标志，用于检查模块是否已初始化
static int s_settings_initialized = 0;

int smartbot_settings_init(void)
{
    VSP_CONTEXT_HEADER *ctx_header = VspGetSRAMContextHeader();

    ctx_header->share_buffer = (void *)MCU_TO_DEV(s_olab_op_param);
    ctx_header->share_buffer_size = CACHE_ALIGNED_SIZE(s_olab_op_param);

    s_olab_op_param->spk_status  = 0;
    s_olab_op_param->vad_aec_thd = 600;
    s_olab_op_param->vad_no_aec_thd = 300;
    s_olab_op_param->asr_out_gain = 6;

    s_settings_initialized = 1;

    printf(LOG_TAG "Init Share buffer %p size %d\n", ctx_header->share_buffer, ctx_header->share_buffer_size);

    return 0;
}

int smartbot_set_spk_status(int status)
{
    // 检查模块是否已初始化
    if (!s_settings_initialized) {
        printf(LOG_TAG "ERROR: Settings not initialized\n");
        return -1;
    }

    // 参数校验：speaker status 应该是 0 或 1
    if (status < 0 || status > 1) {
        printf(LOG_TAG "ERROR: Invalid speaker status %d (expected 0 or 1)\n", status);
        return -2;
    }

    // s_olab_op_param 是静态分配的常量指针，不需要检查NULL
    s_olab_op_param->spk_status = status;
    printf(LOG_TAG "Set speaker status to %d\n", status);

    return 0;
}

int smartbot_set_vad_aec_thd(int thd)
{
    // 检查模块是否已初始化
    if (!s_settings_initialized) {
        printf(LOG_TAG "ERROR: Settings not initialized\n");
        return -1;
    }

    // 参数校验：阈值应该在合理范围内
    if (thd < 0 || thd > 1000) {
        printf(LOG_TAG "ERROR: Invalid VAD AEC threshold %d (expected 0-1000)\n", thd);
        return -2;
    }

    s_olab_op_param->vad_aec_thd = thd;
    printf(LOG_TAG "Set VAD AEC threshold to %d\n", thd);

    return 0;
}

int smartbot_set_vad_no_aec_thd(int thd)
{
    // 检查模块是否已初始化
    if (!s_settings_initialized) {
        printf(LOG_TAG "ERROR: Settings not initialized\n");
        return -1;
    }

    // 参数校验：阈值应该在合理范围内
    if (thd < 0 || thd > 1000) {
        printf(LOG_TAG "ERROR: Invalid VAD no AEC threshold %d (expected 0-1000)\n", thd);
        return -2;
    }

    s_olab_op_param->vad_no_aec_thd = thd;
    printf(LOG_TAG "Set VAD no AEC threshold to %d\n", thd);

    return 0;
}

int smartbot_set_asr_out_gain(int gain)
{
    // 检查模块是否已初始化
    if (!s_settings_initialized) {
        printf(LOG_TAG "ERROR: Settings not initialized\n");
        return -1;
    }

    s_olab_op_param->asr_out_gain = gain;
    printf(LOG_TAG "Set ASR output gain to %d\n", gain);

    return 0;
}

//-----------------------------------------------------------------------------------
#ifdef CONFIG_SMARTBOT_APP_ENABLE_ONLY_ONE_KWS
static int s_major_kws = 0;
int smartbot_set_major_kws(int major_kws)
{
    s_major_kws = major_kws;
    printf(LOG_TAG "Set major KWS to %d\n", major_kws);
    return 0;
}

int smartbot_get_major_kws(void)
{
    return s_major_kws;
}
#endif

