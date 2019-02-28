/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * oem.c: MCU OEM partition read
 *
 */

#include <common.h>
#include <stdio.h>
#include <string.h>

#include <driver/spi_flash.h>

#define LOG_TAG "[OEM]"

#define OEM_MAGIC       0x4F454D48 // "OEMH"
#define OEM_INFO_OFFSET 0xF0000    // 1M-64k
#define OEM_CRC32_LEN   4
#define OEM_SN_LEN      8

typedef struct {
    unsigned int   magic:32;
    unsigned int   oem_version:32;
    unsigned int   hawdware_version:32;
    unsigned short vender_id:16;
    unsigned short product_id:16;
    unsigned char  sn[OEM_SN_LEN];
    unsigned int   software_version:32;
    unsigned int   software_crc32:32;
    unsigned int   oem_crc32:32;
} OEM_INFO;

static OEM_INFO oem_info;

int OEMGetHardwareVersion(unsigned int *hawdware_version)
{
    *hawdware_version = oem_info.hawdware_version;
    return 0;
}

int OEMGetSoftwareVersion(unsigned int *software_version)
{
    *software_version = oem_info.software_version;
    return 0;
}

int OEMGetVenderId(unsigned short *vender_id)
{
    *vender_id = oem_info.vender_id;
    return 0;
}

int OEMGetProductId(unsigned short *product_id)
{
    *product_id = oem_info.product_id;
    return 0;
}

int OEMGetSN(unsigned char *sn)
{
    strncpy((char *)sn, (char *)oem_info.sn, OEM_SN_LEN);
    return 0;
}

int OEMGetSoftwareCRC32(unsigned int *crc32)
{
    *crc32 = oem_info.software_crc32;
    return 0;
}

int OEMInit(void)
{
    unsigned int oem_crc32 = 0;

    if (SpiFlashInit(NULL, 0) != 0) {
        printf(LOG_TAG"Failed to initialize SPI Flash Driver!\n");
        return -1;
    }

    SpiFlashRead(OEM_INFO_OFFSET, (unsigned char *)&oem_info, sizeof(OEM_INFO));
    if (oem_info.magic != OEM_MAGIC) {
        printf(LOG_TAG"OEM partition magic error! oem magic 0x%x, read 0x%x\n",
                OEM_MAGIC, oem_info.magic);
        return -1;
    }
    oem_crc32 = crc32(0, (unsigned char *)&oem_info, sizeof(OEM_INFO)-OEM_CRC32_LEN);
    if (oem_crc32 != oem_info.oem_crc32) {
        printf(LOG_TAG"OEM partition damaged! read crc 0x%x, calc crc 0x%x\n",
                oem_info.oem_crc32, oem_crc32);
        return -1;
    }

    printf(LOG_TAG"hardware version 0x%x\n", oem_info.hawdware_version);
    printf(LOG_TAG"vender_id        0x%x\n", oem_info.vender_id);
    printf(LOG_TAG"product_id       0x%x\n", oem_info.product_id);
    printf(LOG_TAG"software version 0x%x\n", oem_info.software_version);
    printf(LOG_TAG"software crc32   0x%x\n", oem_info.software_crc32);

    return 0;
}

void OEMDone(void)
{
    return;
}
