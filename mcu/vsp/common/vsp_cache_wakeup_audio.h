/* Voice Signal Preprocess
 * Copyright (C) 1991-2017 Nationalchip Co., Ltd
 * All Rights Reserved!
 *
 * vsp_cache_wakeup_audio.h: VSP Cache WakeUp Audio
 *
 */

/*
    1 PACK 可自定义扩展
    | 4 header | 1 context |
*/

#ifndef CACHE_WAKEUO_AUDIO_H
#define CACHE_WAKEUO_AUDIO_H

#ifdef CONFIG_VSP_CACHE_WAKEUP_AUDIO_ENABLE

#ifdef CONFIG_UART0_SEND_WAKEUP_AUDIO
#define UART            0
#elif defined CONFIG_UART1_SEND_WAKEUP_AUDIO
#define UART            1
#elif defined CONFIG_SPI_SEND_WAKEUP_AUDIO
#define SPI             0
#endif



#define BAUDRATE        CONFIG_VSP_UART_SEND_BAUDRATE

static unsigned char header[4] = {0x42, 0x55, 0x58 ,0x58};
#define PACK_HEAD_LEN sizeof(header)

#define CACHE_WAKEUP_PACK_LEN   (VSP_SAMPLES_PER_CONTEXT * sizeof(SAMPLE) + PACK_HEAD_LEN)
#define WAKEUP_AUDIO_BUFFER_LEN ((CONFIG_VSP_WAKEUP_AUDIO_DATA_LEN * 1024) - ((CONFIG_VSP_WAKEUP_AUDIO_DATA_LEN * 1024) % CACHE_WAKEUP_PACK_LEN))

unsigned char audioData[WAKEUP_AUDIO_BUFFER_LEN];
#else
int CacheWakeUpAudioInit(void);
void CacheWakeUpAudioTick(PLC_EVENT plc_event);
int CacheWakeUpAudioSend(void);
#endif

#endif

