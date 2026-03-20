#include <stdio.h>
#include <string.h>

#include <vsp_context.h>
#include <vsp_ext.h>
#include <base_addr.h>
#include <smartbot_uart.h>

#include "../../vsp_buffer.h"

#include "uart_factory_test.h"

#define LOG_TAG     "[FACTORY_TEST]"

static struct
{
    unsigned int enable;
    unsigned int test_frame_num;
    unsigned int mic_num;
    unsigned int ref_num;
    int level[6]; // dB
    int frequency[6];
} g_factory_test_statistics = {0};

int uart_factory_test_response(PLC_EVENT *app_event)
{
#ifdef CONFIG_SMARTBOT_APP_FUNC_ENABLE_FACTORY_TEST
    if (!g_factory_test_statistics.enable) {
        return 0;
    }

    switch (app_event->event_id) {
        case DSP_PROCESS_DONE_EVENT_ID:
        {
            VSP_CONTEXT *context;
            unsigned int ctx_size;
            VspGetSRAMContext(app_event->ctx_index, &context, &ctx_size);
            VSP_EXT_BUFFER *ext_buffer = DEV_TO_MCU((context->ext_buffer));
            if (!ext_buffer || ext_buffer->type != VSP_EXT_BUFFER_TYPE_AUDIO_CHARACTERISTICS) {
                // printf(LOG_TAG "error, ext_buffer is NULL\n");
                return -1;
            }

            VSP_AUDIO_CHARACTERISTICS *audio_char = (&ext_buffer->buffer.audio_characteristics);
            g_factory_test_statistics.mic_num = audio_char->mic_num;
            g_factory_test_statistics.ref_num = audio_char->ref_num;

            for (int i = 0; i < audio_char->mic_num; i++) { // 寻找峰值频率
                if (audio_char->level[i] > g_factory_test_statistics.level[i] || g_factory_test_statistics.level[i] == 0) {
                    g_factory_test_statistics.level[i] = (int)(audio_char->level[i]);
                    g_factory_test_statistics.frequency[i] = (int)(audio_char->frequency[i]);
                }
            }

            for (int i = 0; i < audio_char->ref_num; i++) { // 寻找峰值频率
                if (audio_char->level[i] > g_factory_test_statistics.level[i + g_factory_test_statistics.mic_num] || g_factory_test_statistics.level[i + g_factory_test_statistics.mic_num] == 0) {
                    g_factory_test_statistics.level[i + g_factory_test_statistics.mic_num] = (int)(audio_char->level[i + g_factory_test_statistics.mic_num]);
                    g_factory_test_statistics.frequency[i + g_factory_test_statistics.mic_num] = (int)(audio_char->frequency[i + g_factory_test_statistics.mic_num]);
                }
            }

            g_factory_test_statistics.test_frame_num--;

            if (g_factory_test_statistics.test_frame_num == 0) {
                // 发送结果给上位机
                static uint8_t response_buf[3 + 6 * 8] = {0};
                response_buf[0] = FACTORY_TEST_AUDIO_PEAK_FREQ_CMD;
                // mic_num和ref_num
                response_buf[1] = (uint8_t)(g_factory_test_statistics.mic_num);
                response_buf[2] = (uint8_t)(g_factory_test_statistics.ref_num);
                // level和frequency
                for (int i = 0; i < (g_factory_test_statistics.mic_num + g_factory_test_statistics.ref_num); i++) {
                    // level
                    response_buf[3 + i * 8 + 0] = (uint8_t)((g_factory_test_statistics.level[i] >> 24) & 0xFF);
                    response_buf[3 + i * 8 + 1] = (uint8_t)((g_factory_test_statistics.level[i] >> 16) & 0xFF);
                    response_buf[3 + i * 8 + 2] = (uint8_t)((g_factory_test_statistics.level[i] >> 8) & 0xFF);
                    response_buf[3 + i * 8 + 3] = (uint8_t)(g_factory_test_statistics.level[i] & 0xFF);
                    // frequency
                    response_buf[3 + i * 8 + 4] = (uint8_t)((g_factory_test_statistics.frequency[i] >> 24) & 0xFF);
                    response_buf[3 + i * 8 + 5] = (uint8_t)((g_factory_test_statistics.frequency[i] >> 16) & 0xFF);
                    response_buf[3 + i * 8 + 6] = (uint8_t)((g_factory_test_statistics.frequency[i] >> 8) & 0xFF);
                    response_buf[3 + i * 8 + 7] = (uint8_t)(g_factory_test_statistics.frequency[i] & 0xFF);
                }
                uart_protocol_send(FACTORY_TEST_AUDIO_PEAK_FREQ_CMD, 3+8*(response_buf[1]+response_buf[2]), &response_buf[0]);

                #if 1
                printf(LOG_TAG "Factory Test Results:\n");
                for (int i = 0; i < g_factory_test_statistics.mic_num; i++) {
                    printf(LOG_TAG "  mic%d - Level: %d dB, Frequency: %d Hz\n",
                           i, g_factory_test_statistics.level[i], g_factory_test_statistics.frequency[i]);
                }
                for (int i = 0; i < g_factory_test_statistics.ref_num; i++) {
                    printf(LOG_TAG "  ref%d - Level: %d dB, Frequency: %d Hz\n",
                           i, g_factory_test_statistics.level[i + g_factory_test_statistics.mic_num],
                           g_factory_test_statistics.frequency[i + g_factory_test_statistics.mic_num]);
                }
                #endif

                PLC_STATUS pst_status = {.vpa_mode = PLC_STATUS_VPA_ACTIVE};
                VspSetPlcStatus(PST_SWITCH_VPA_MODE, &pst_status); // 恢复正常模式
                g_factory_test_statistics.enable = 0;
            }

            #if 0
            printf("Audio Characteristics:\n");
            printf("  Mic Num: %d\n", audio_char->mic_num);
            printf("  Ref Num: %d\n", audio_char->ref_num);
            for (int i = 0; i < audio_char->mic_num; i++) {
                printf("  Mic %d - Level: %d, Frequency: %d Hz\n",
                       i + 1, (int)audio_char->level[i], (int)audio_char->frequency[i]);
            }
            #endif
        } break;
    }
#endif
    return 0;
}

int uart_factory_test_start(SMARTBOT_FRAME* frame)
{
#ifdef CONFIG_SMARTBOT_APP_FUNC_ENABLE_FACTORY_TEST
    memset(&g_factory_test_statistics, 0, sizeof(g_factory_test_statistics));
    g_factory_test_statistics.enable = 1;
    g_factory_test_statistics.test_frame_num = frame->data[1];

    PLC_STATUS pst_status = {.vpa_mode = PLC_STATUS_VPA_TEST};
    VspSetPlcStatus(PST_SWITCH_VPA_MODE, &pst_status); // 切换到测试模式
    printf(LOG_TAG "Factory test started, frames to process: (%u)/(%dms)\n", g_factory_test_statistics.test_frame_num, g_factory_test_statistics.test_frame_num * 40);
#else
    printf(LOG_TAG "Factory test function is disabled\n");
#endif
    return 0;
}
