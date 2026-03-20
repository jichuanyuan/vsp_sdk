#include <stdio.h>
#include <string.h>

#include <vsp_param.h>
#include <vsp_message.h>
#include <base_addr.h>
#include <driver/audio_mic.h>
#include <driver/delay.h>
#include <smartbot_settings.h>

#include "../../common/vsp_vpa.h"
#include "../../vsp_buffer.h"

#include "uart_user_kws.h"

#define LOG_TAG "[USER_KWS]"

#define MAX_KWS_COUNT       5
#define MAX_KWS_WORD_LEN    40
#define MAX_LABEL_LEN       32

static int32_t _user_kws_set_result(EXECUTION_RESULT_CODE result)
{
    static uint8_t data[2] = {0};

    data[0] = SET_USER_KWS;
    data[1] = result;

    uart_protocol_send(VOICE_CMD_WORD, sizeof(data), data);
    printf(LOG_TAG "set result: %d\n", result);

    return 0;
}

#ifdef CONFIG_SMARTBOT_APP_FUNC_ENABLE_USER_KWS
static int g_user_kws_count = 1;

static VSP_KWS_SOURCE user_kws_list[MAX_KWS_COUNT] = {
    {"xiao pang xiao pang",{14, 38, 2, 56, 14, 38, 2, 56},8,850,850,100,1},
};

static void _PrintUserKwsList(void)
{
    printf (LOG_TAG"User Kws List [Total:%d]:\n", g_user_kws_count);
    for (int i = 0; i < g_user_kws_count; i++) {
        printf(LOG_TAG"KWS: %s | ", user_kws_list[i].kws_words);
        printf("KV: %02d | ", user_kws_list[i].kws_value);
        printf("TRH: %02d-%02d | ", user_kws_list[i].threshold, user_kws_list[i].aec_threshold);
        printf("Major: %d | ", user_kws_list[i].major);
        printf("L: [");
        for (int j = 0; j < user_kws_list[i].label_length; j++) {
            printf("%d ", user_kws_list[i].labels[j]);
        }
        printf("]\n");
    }
}

static int _set_kws_param_list(void)
{
    VSP_PARAM vsp_param;
    vsp_param.type = VSP_PARAM_TYPE_KWS_CONFIG;
    vsp_param.param.kws_config.buff_addr = (unsigned int)MCU_TO_DEV(user_kws_list);
    vsp_param.param.kws_config.buff_size = sizeof(VSP_KWS_SOURCE)*g_user_kws_count;

    VSP_MSG_MCU_DSP message;
    message.header.type  = VMT_MD_SET_PARAM;
    message.header.param = 0;
    message.header.magic = 0;
    message.header.size  = sizeof(VMB_CM_SET_PARAM) / sizeof(unsigned int);
    message.set_param.param_addr = (void *)MCU_TO_DEV(&vsp_param);
    message.set_param.param_size = sizeof(vsp_param);

    DspPostVspMessage((unsigned int *)&message, message.header.size + 1);
    return 0;
}

// #define DEFAULT_SWITCH_DSP_FW_FLASH_ADDR   (0x20000)
#define DEFAULT_SWITCH_DSP_FW_FLASH_ADDR (DSP_FW_OFFSET)
#ifndef CONFIG_SMARTBOT_APP_USER_KWS_DSP_FW_FLASH_ADDR
#define USER_KWS_SWITCH_DSP_FW_FLASH_ADDR   (0x120000)
#else
#define USER_KWS_SWITCH_DSP_FW_FLASH_ADDR   (CONFIG_SMARTBOT_APP_USER_KWS_DSP_FW_FLASH_ADDR)
#endif

static int s_cur_dsp_fw_addr = DEFAULT_SWITCH_DSP_FW_FLASH_ADDR;
static int32_t _user_kws_switch_dsp_fw(uint32_t dsp_fw_flash_addr)
{
    if (s_cur_dsp_fw_addr == dsp_fw_flash_addr) {
        printf(LOG_TAG "dsp fw addr not change: 0x%08x\n", dsp_fw_flash_addr);
        return 0;
    }

    VspCleanupVpa();
    if (VspLoadVpa(dsp_fw_flash_addr, NULL, 0)) {
        printf(LOG_TAG"LoadDSP Failed !\n");
        return -1;
    }
    mdelay(2);
    DSP_VSP_CALLBACK dsp_callback = VspVpaGetDspCallback();
    if (VspInitializeVpa(VspGetSRAMContextHeader(), dsp_callback, NULL)) {
        printf(LOG_TAG"Failed to initialize VPA for SRAM!\n");
    }
    s_cur_dsp_fw_addr = dsp_fw_flash_addr;
    return 0;
}
#endif

//===================================================================================================

int32_t uart_user_kws_cmd(SMARTBOT_FRAME* frame)
{
#ifdef CONFIG_SMARTBOT_APP_FUNC_ENABLE_USER_KWS
    uint8_t*      data     = &frame->data[1];
    uint16_t      offset   = 0;

    // 获取是否增加默认的指令词
    uint8_t default_enable  = data[offset];
    offset += 1;
    printf(LOG_TAG "default_enable:%d\n", default_enable);
    if (default_enable) {
        g_user_kws_count = 1;
    }
    else {
        g_user_kws_count = 0;
    }

    // 跳过预留位
    offset += 4;

    // 设置个数
    uint16_t user_kws_num = data[offset] << 8 | data[offset + 1];
    offset += 2;
    printf(LOG_TAG "set user_kws_num:%d\n", user_kws_num);

    if (user_kws_num == 0) {
        AudioInDisableIrq(); // 关闭ain中断
        mdelay(10);
        _user_kws_switch_dsp_fw(DEFAULT_SWITCH_DSP_FW_FLASH_ADDR);
        AudioInEnableIrq(); // 打开ain中断

        _user_kws_set_result(OPERATION_SUCCESS);
        printf(LOG_TAG "Set 0 kws, switch to default dsp fw\n");
        return 0;
    }

    for (int32_t i = 0; i < user_kws_num; i++) {
        // 解析事件ID
        user_kws_list[g_user_kws_count].kws_value = (data[offset + 0] << 24) | (data[offset + 1] << 16) |
                             (data[offset + 2] << 8) | data[offset + 3];
        offset += 4;

        // 解析唤醒词非aec下阈值
        user_kws_list[g_user_kws_count].threshold = (data[offset + 0] << 24) | (data[offset + 1] << 16) |
                             (data[offset + 2] << 8) | data[offset + 3];
        offset += 4;

        // 解析唤醒词aec阈值
        user_kws_list[g_user_kws_count].aec_threshold = (data[offset + 0] << 24) | (data[offset + 1] << 16) |
                                 (data[offset + 2] << 8) | data[offset + 3];
        offset += 4;

        // 解析类型（1：主唤醒词，0：指令词）
        user_kws_list[g_user_kws_count].major = (data[offset + 0] << 24) | (data[offset + 1] << 16) |
                         (data[offset + 2] << 8) | data[offset + 3];
        offset += 4;

        // 解析唤醒词长度
        uint8_t kws_word_len = data[offset];
        offset += 1;
        if (kws_word_len > MAX_KWS_WORD_LEN) {
            printf(LOG_TAG "error, word_len > %d\n", MAX_KWS_WORD_LEN);
            _user_kws_set_result(OPERATION_FAILURE);
            return -1;
        }

        // 解析唤醒词
        memcpy(user_kws_list[g_user_kws_count].kws_words, &data[offset], kws_word_len);
        user_kws_list[g_user_kws_count].kws_words[kws_word_len] = '\0';
        offset += kws_word_len;

        // 解析标签长度
        uint8_t label_len = data[offset];
        offset += 1;
        if (label_len > MAX_LABEL_LEN) {
            printf(LOG_TAG "error, label_len > %d\n", MAX_LABEL_LEN);
            _user_kws_set_result(OPERATION_FAILURE);
            return -1;
        }
        user_kws_list[g_user_kws_count].label_length = label_len / 2;

        // 解析标签内容（每个标签2字节）
        for (int32_t i = 0; i < user_kws_list[g_user_kws_count].label_length; i++) {
            user_kws_list[g_user_kws_count].labels[i] = (data[offset + (2 * i)] << 8) | data[offset + (2 * i) + 1];
        }
        offset += label_len;

        g_user_kws_count++;

        if (g_user_kws_count >= MAX_KWS_COUNT) {
            printf(LOG_TAG "error, kws_count > %d\n", MAX_KWS_COUNT);
            break;
        }
    }

#ifdef CONFIG_SMARTBOT_APP_ENABLE_ONLY_ONE_KWS
    smartbot_set_major_kws(user_kws_list[0].kws_value-100);
#endif

    AudioInDisableIrq(); // 关闭ain中断
    mdelay(10);
#if 1
    // 切换自定义 kws DSP 固件
    unsigned int s_us = get_time_us();
    _user_kws_switch_dsp_fw(USER_KWS_SWITCH_DSP_FW_FLASH_ADDR);
    mdelay(200);
    unsigned int e_us = get_time_us();
    printf(LOG_TAG "Switch DSP FW time: %d us\n", (e_us - s_us));
#endif

    // 设置关键词参数列表
    _set_kws_param_list();
    AudioInEnableIrq(); // 打开ain中断

#if 1
    // 打印解析结果
    _PrintUserKwsList();
#endif
    _user_kws_set_result(OPERATION_SUCCESS);
    printf(LOG_TAG "Set ok!\n");
#else
    printf(LOG_TAG "user kws not enabled\n");
    _user_kws_set_result(OPERATION_FAILURE);
#endif

    return 0;
}
