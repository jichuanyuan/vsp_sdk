/* Voice Signal Preprocess
 * Copyright (C) 1991-2019 Nationalchip Co., Ltd
 *
 * oem.h: oem utilities header
 *
 */
#ifndef __OEM_H__
#define __OEM_H__

#include <stdint.h>

#define OEM_SIZE       (64*1024)
#define OEM_MAGIC      0x4F454D48 // "OEMH"
#define OEM_VERSION    0x00000001
#define OEM_CRC32_LEN  4
#define OEM_SN_LEN     8
#define OEM_PAD        0xFF

typedef struct {
    uint32_t magic;
    uint32_t oem_version;
    uint32_t hardware_version;
    uint16_t vender_id;
    uint16_t product_id;
    uint8_t sn[OEM_SN_LEN];
    uint32_t software_version;
    uint32_t software_crc32;
    uint32_t oem_crc32;
} OEM_INFO;

int readoem(const char *path, uint32_t offset, OEM_INFO *oem_info);

#endif
