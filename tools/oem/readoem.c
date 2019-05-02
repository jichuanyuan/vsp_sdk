/* Voice Signal Preprocess
 * Copyright (C) 1991-2019 Nationalchip Co., Ltd
 *
 * readoem.c: read oem bin
 */

#include <stdio.h>
#include <stddef.h>
#include "oem.h"
#include "../libs/crc.h"

int readoem(const char *path, uint32_t offset, OEM_INFO *oem_info)
{
    FILE *fp;
    size_t filesize;
    uint32_t oem_crc32 = 0;

    if (!path || !oem_info)
        return -1;

    if ((fp = fopen(path, "r")) == NULL) {
        printf("open oem faile!\n");
        return -1;
    }

    fseek(fp, 0L, SEEK_END);
    filesize = ftell(fp);
    fseek(fp, 0L, SEEK_SET);

    if (offset > filesize || filesize < OEM_SIZE) {
        printf("not found oem!\n");
        goto error;
    }

    fseek(fp, offset, SEEK_SET);
    if (fread(oem_info, sizeof(OEM_INFO), 1, fp) != 1) {
        printf("read oem error!\n");
        goto error;
    }

    if (oem_info->magic != OEM_MAGIC) {
        printf("oem format error!\n");
        goto error;
    }

    oem_crc32 = crc32(oem_crc32, (unsigned char *)oem_info, sizeof(OEM_INFO)-OEM_CRC32_LEN);
    if (oem_crc32 != oem_info->oem_crc32) {
        printf("oem is corrupted!\n");
        goto error;
    }

    fclose(fp);
    return 0;

error:
    fclose(fp);
    return -1;
}

#ifdef BUILD_BIN
int main(int argc, char *argv[])
{
    OEM_INFO oem_info;

    if (argc < 2) {
        fputs("Usage: mkoem oemfile\n", stderr);
        return -1;
    }

    if (readoem(argv[1], 0, &oem_info) < 0)
        return -1;

    printf("OEM info:\n");
    printf("  software version: 0x%x\n", oem_info.software_version);
    printf("  hardware version: 0x%x\n", oem_info.hardware_version);
    printf("  software crc32  : 0x%x\n", oem_info.software_crc32);
    printf("  vender id       : 0x%x\n", oem_info.vender_id);
    printf("  product id      : 0x%x\n", oem_info.product_id);


    return 0;
}
#endif
