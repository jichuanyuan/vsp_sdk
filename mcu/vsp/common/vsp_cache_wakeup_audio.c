/* Voice Signal Preprocess
 * Copyright (C) 2001-2019 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_cache_wakeup_audio.c
 *
 */

#include <stdio.h>
#include <stddef.h>
#include <string.h>
#include <base_addr.h>
#include <driver/uart.h>
#include <vsp_context.h>
#include <driver/device.h>
#include <driver/spi.h>
#include "../vsp_buffer.h"
#include "vsp_plc_event.h"
#include "vsp_cache_wakeup_audio.h"

#ifdef CONFIG_VSP_CACHE_WAKEUP_AUDIO_ENABLE
#ifdef CONFIG_SPI_SEND_WAKEUP_AUDIO
static struct sflash_master g_spi_master={
        .bus_num           = 0,
        .spi={
            .master        = NULL,
            .chip_select   = 0,
            .max_speed_hz  = 10*100*1000,
            .mode          = 0,
            .bits_per_word = 8,
        //    .data_format = 0,
        },
};
#endif

#if (defined (CONFIG_UART0_SEND_WAKEUP_AUDIO) || defined (CONFIG_UART1_SEND_WAKEUP_AUDIO))
int _uartCallBack(int port, void *priv)
{
    printf("Send WakeUp Audio Data Done!\n");

    return 0;
}
#endif

void CacheBufferWrite(unsigned char *data, int len)
{
    memmove((unsigned char *)audioData, audioData + len, WAKEUP_AUDIO_BUFFER_LEN - len);
    memcpy((unsigned char *)audioData + WAKEUP_AUDIO_BUFFER_LEN - len, data, len);
}

/**
 * Init WakeUp Audio
 * @param void
 * @return 0 / -1
 */
int CacheWakeUpAudioInit(void)
{
#if (defined (CONFIG_UART0_SEND_WAKEUP_AUDIO) || defined (CONFIG_UART1_SEND_WAKEUP_AUDIO))
    return UartInit(UART, BAUDRATE);
#else
    int rc = 0;
    device_list_init();
    spi_master_v3_probe();

    rc = spi_flash_register_master(&g_spi_master);
    if(g_spi_master.spi.master != NULL) {
        rc = spi_setup(&g_spi_master.spi);
    }
    else {
        printf("spi_flash_register_master error:%d\r\n",rc);
    }

    return rc;
#endif
}

void CacheWakeUpAudioTick(PLC_EVENT plc_event)
{
    VSP_CONTEXT *context;
    unsigned int ctx_size;
    unsigned char tempBuffer[CACHE_WAKEUP_PACK_LEN];

    VspGetSRAMContext(plc_event.ctx_index, &context, &ctx_size);
    short *audioData = (short *)DEV_TO_MCU(context->out_buffer);

    memcpy(tempBuffer, header, PACK_HEAD_LEN);
    memcpy(tempBuffer + PACK_HEAD_LEN, audioData, VSP_SAMPLES_PER_CONTEXT * sizeof(SAMPLE));

    CacheBufferWrite(tempBuffer, sizeof(tempBuffer));
}

/* 发送唤醒音频 */
int CacheWakeUpAudioSend(void)
{
#if (defined (CONFIG_UART0_SEND_WAKEUP_AUDIO) || defined (CONFIG_UART1_SEND_WAKEUP_AUDIO))
    /* 串口DMA异步发送wakeUp数据 */
    UartAsyncSendBuffer(UART, audioData, sizeof(audioData), _uartCallBack, NULL);
#else
    int ret = 0;
    if ((ret = spi_write(&g_spi_master.spi, audioData, sizeof(audioData))) != 0) {
        printf("spi_write faild! %d\r\n", ret);
        return -1;
    }
#endif

    return 0;
}
#endif
