/* Voice Signal Preprocess
 * Copyright (C) 1991-2019 Nationalchip Co., Ltd
 *
 * ota.h: ota utilities header
 *
 */
#ifndef __OTA_H__
#define __OTA_H__

#define OTA_MAGIC  0x47584657
#define OTA_CRC32_SIZE 4

typedef struct {
    uint32_t magic;
    uint32_t chipid;
    uint32_t fw_version;
    uint32_t fw_length;
    uint32_t reserve[4];
} OTA_INFO;

#endif
