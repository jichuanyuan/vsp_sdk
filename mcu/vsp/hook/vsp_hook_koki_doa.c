/* Voice Signal Preprocess
 * Copyright (C) 2001-2022 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_hook_koki_doa.c
 *
 */
#include <stdio.h>
#include <string.h>

#include <autoconf.h>
#include <vsp_message.h>
#include <vsp_context.h>
#include <base_addr.h>

#include <driver/uart.h>

#include "vsp_hook.h"

#define LOG_TAG "[HOOK_KOKI]"

#define UART_PORT 0

#define VAD_THRESHOLD 200000

static int g_doa;
static int g_vad;

//=================================================================================================
// Hook Event Process
int HookProcessInit(void)
{
    UartInit(UART_PORT0, 115200);
    printf(LOG_TAG"HOOK_PROCESS_INIT\n");
    return 0;
}

int HookEventResponse(PLC_EVENT plc_event)
{
    VSP_CONTEXT *ctx_buffer;
    unsigned int ctx_size;
    unsigned int index = plc_event.ctx_index;
    VspGetSRAMContext(index, &ctx_buffer, &ctx_size);

    // printf(LOG_TAG"doa %d\r\n", ctx_buffer->direction);

#ifdef CONFIG_VSP_VPA_OLAB_KOKI
    int vad = *((int *)DEV_TO_MCU(ctx_buffer->ext_buffer));

    if (ctx_buffer->direction != g_doa && vad > VAD_THRESHOLD) {
        g_doa = ctx_buffer->direction;
        char tx_buf[50] = {0};
        sprintf(tx_buf, "vad: %d doa: %d\r\n", vad, g_doa);
        UartSyncSendBuffer(UART_PORT0, tx_buf, sizeof(tx_buf));
        printf(LOG_TAG"vad: %d doa: %d\r\n", vad, g_doa);
    }
    else if (vad < VAD_THRESHOLD && g_vad > VAD_THRESHOLD) {
        g_doa = 1000;
        char tx_buf[50] = {0};
        sprintf(tx_buf, "vad: %d doa: %d\r\n", vad, g_doa);
        UartSyncSendBuffer(UART_PORT0, tx_buf, sizeof(tx_buf));
        printf(LOG_TAG"vad: %d doa: %d\r\n", vad, g_doa);
    }
    g_vad = vad;
#endif

#ifdef CONFIG_VPA_OLAB_TIGER
    int vad = ctx_buffer->vad;

    if ((ctx_buffer->direction < 85) && (ctx_buffer->direction != 1000)) {
        ctx_buffer->direction = ctx_buffer->direction - 10;
    }
    // else if ((ctx_buffer->direction > 90) && (ctx_buffer->direction != 1000)) {
    //     ctx_buffer->direction = ctx_buffer->direction + 10;
    // }

    if (ctx_buffer->direction != g_doa && vad == 1) {
        g_doa = ctx_buffer->direction;
        char tx_buf[50] = {0};
        sprintf(tx_buf, "vad: %d doa: %d\r\n", vad, g_doa);
        UartSyncSendBuffer(UART_PORT0, tx_buf, sizeof(tx_buf));
        printf(LOG_TAG"vad: %d doa: %d\r\n", vad, g_doa);
    } else if (vad == 0 && g_vad == 1) {
        g_doa = 1000;
        char tx_buf[50] = {0};
        sprintf(tx_buf, "vad: %d doa: %d\r\n", vad, g_doa);
        UartSyncSendBuffer(UART_PORT0, tx_buf, sizeof(tx_buf));
        printf(LOG_TAG"vad: %d doa: %d\r\n", vad, g_doa);
    }
    g_vad = vad;
#endif

    return 0;
}

int HookProcessTick(void) { return 0;}
