/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * udc_uac2.h: USB Device Audio Class Device API
 *
 */

#ifndef __UDC_UAC2_H__
#define __UDC_UAC2_H__

//=================================================================================================

typedef enum {
    UAC2_CHANNEL_MONO   = 0x01,
    UAC2_CHANNEL_STEREO = 0x03,
    UAC2_CHANNEL_THREE  = 0x07,
    UAC2_CHANNEL_FOUR   = 0x0F,
    UAC2_CHANNEL_FIVE   = 0x1F,
    UAC2_CHANNEL_SIX    = 0x3F,
    UAC2_CHANNEL_SEVEN  = 0x7F,
    UAC2_CHANNEL_EIGHT  = 0xFF,
} UAC2_CHANNEL_NUM;

#define UAC2_CONNECT_STATE_BIT    0
#define UAC2_PLAYBACK_STATE_BIT   1
#define UAC2_RECORD_STATE_BIT     2
#define UAC2_HID_STATE_BIT        3

typedef struct {
    UAC2_CHANNEL_NUM channel_mask;
    int sample_rate;        // 48000, 16000
} UAC2_CHANNEL_CONFIG;

typedef struct  {
    const char *manufacturer_name;  //
    const char *product_name;       //
    const char *serial_number;      //
} UAC2_DEVICE_DESCRIPTION;

typedef void *(*UAC2_DATA_CALLBACK)(int size, void *private_data);
typedef int (*UAC2_VOLUME_CALLBACK)(unsigned int volume, void *private_data);
typedef int (*UAC2_MUTE_CALLBACK)(unsigned int mute, void *private_data);
typedef int (*UAC2_ERROR_CALLBACK)(void);
typedef int (*UAC2_NOTIFY_CALLBACK)(unsigned int/*UAC2_STATE*/ state);
typedef unsigned int (*UAC2_AOUTGETSDCADDR_CALLBACK)(void);


typedef struct {
    // UAC2_DATA_CALLBACK audio_in_data_callback;
    // UAC2_DATA_CALLBACK audio_out_data_callback;
    unsigned int aout_buff_handle;
    unsigned int ain_buff_handle;
    UAC2_VOLUME_CALLBACK audio_out_volume_callback;
    UAC2_MUTE_CALLBACK audio_out_mute_callback;
    UAC2_ERROR_CALLBACK error_callback;
    UAC2_NOTIFY_CALLBACK notify_callback;
    UAC2_AOUTGETSDCADDR_CALLBACK audio_out_get_sdc_addr_callback;
} UAC2_CALLBACKS;

int Uac2Init(const UAC2_CHANNEL_CONFIG *audio_in_config,
             const UAC2_CHANNEL_CONFIG *audio_out_config,
             const UAC2_DEVICE_DESCRIPTION *device_description,
             const UAC2_CALLBACKS *callbacks,
             void *private_data);
int Uac2Done(void);
unsigned int Uac2GetState(void);

unsigned int/*UAC2_STATE*/ Uac2HidGetState(void);

int HidOpen(void);
int HidClose(int handle);
unsigned int HidWrite(int handle, const char *buffer, unsigned int count);

// ------------------------------ gadget Serial --------------------------------------

int GsOpen(void);
void GsClose(int handle);
int GsWrite(int handle, const char *buf, int count);
int GsRead(int handle, char *buf, int count);

// ------------------------------ Mass Storage --------------------------------------

/*
 * 作用：用于初始化 mass storage 所操作的 flash 空间
 *
 * partition_start             : 分区起始地址
 * partition_size              : 分区总长度
 * reserved_size_for_badblocks : 允许坏块占用的空间，nor flash 配置为 0, nand 根据需要分区大小进行配置
 *
 * 实际可用空间为 partition_size - reserved_size_for_badblocks
 *
 * return : 0 for success, other for faild
 */
int MassstorageInit(int partition_start, int partition_size, int reserved_size_for_badblocks);

/*
 * 释放 MassstorageInit 时创建的资源
 */
int MassstorageDone(void);

/**
 * 作用：处理 mass storage 的命令的交互
 *
 * 用法：可用于不能阻塞的上下文，但是需要经常调用该接口以完成命令交互
 *
 * 该函数在没有收到主机发送的命令时会立即返回，在收到命令时会在命令处理完返回
 */
void MassstorageProcess(void);

//=================================================================================================

#endif  // __UDC_UAC2_H__
