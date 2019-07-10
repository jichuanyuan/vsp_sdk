/* Voice Signal Preprocess
 * Copyright (C) 1991-2019 Nationalchip Co., Ltd
 *
 * mkota.c: make ota bin
 *
 */
#include <stdio.h>
#include <getopt.h>
#include <string.h>
#include <stdlib.h>

#include "../libs/crc.h"
#include "../imageinfo/imageinfo.h"
#include "ota.h"

#define MKOTA_VERSION "0.1.0"
#define IMAGEINFO_OFFSET_DEFAULT 0xF0000 // 1M-64k

static const struct option longopts[] = {
    {"chipid",           required_argument, NULL, 't'},
    {"imageinfo-offset", required_argument, NULL, 's'},
    {"firmwall",         required_argument, NULL, 'f'},
    {"output",           required_argument, NULL, 'o'},
    {"help",             no_argument,       NULL, 'h'},
    {"version",          no_argument,       NULL, 'v'},
    {NULL, 0, NULL, 0}
};

static void usage(FILE *out)
{
    fputs("\nUsage: mkota [OPTION]...\n", out);
    fputs("make binary fot ota upgrade.\n", out);

    fputs("\nOptions:\n", out);
    fputs("  -t, --chipid <chipid>            compatible chip id\n", out);
    fputs("  -s, --imageinfo-offset <offset>  imageinfo offset in firmwall\n", out);
    fputs("  -f, --firmwall <file>            firmwall bin file\n", out);
    fputs("  -o, --output <file>              place the output into <file>\n", out);
    fputs("  -h, --help                       display this help and exit\n", out);
    fputs("  -v, --version                    output version information and exit\n", out);
}

static size_t GetFileSize(FILE *fp)
{
    size_t filesize = 0;
    fseek(fp, 0L, SEEK_END);
    filesize = ftell(fp);
    fseek(fp, 0L, SEEK_SET);

    return filesize;
}

int main(int argc, char *argv[])
{
    int c, ret = -1;
    FILE *ota_fp;
    FILE *fw_fp;
    int optarg_len;
    char *fw_path = "vsp.bin";
    char *ota_path = "vsp.ota";
    char *fw = NULL;
    uint32_t chipid = 0;
    uint32_t fw_version = 0;
    uint32_t fw_size = 0;
    uint32_t imageinfo_offset = IMAGEINFO_OFFSET_DEFAULT;
    uint32_t ota_crc32 = 0;
    IMAGE_INFO imageinfo;
    OTA_INFO ota_info;

    if (argc < 2) {
        usage(stderr);
        return -1;
    }

    memset(&ota_info, 0xFF, sizeof(ota_info));

    while ((c = getopt_long(argc, argv, "t:s:f:o:hv",
                    longopts, NULL)) != -1) {
        switch (c) {
        case 't':
            chipid = strtoul(optarg, NULL, 0);
            break;
        case 's':
            imageinfo_offset = strtoul(optarg, NULL, 0);
            break;
        case 'f':
            fw_path = optarg;
            break;
        case 'o':
            ota_path = optarg;
            break;
        case 'h':
            usage(stdout);
            return 0;
        case 'v':
            printf("V%s\n", MKOTA_VERSION);
            return 0;
        default:
            usage(stderr);
            return -1;
        }
    }

    if (chipid == 0) {
        printf("Please specify chipid by -t\n");
        goto error4;
    }

    if (readimageinfo(fw_path, imageinfo_offset, &imageinfo) < 0) {
        printf("read image info fail!\n");
        goto error4;
    }

    if ((ota_fp = fopen(ota_path, "w")) == NULL) {
        printf("open ota file fail!\n");
        goto error4;
    }

    if ((fw_fp = fopen(fw_path, "r")) == NULL) {
        printf("open firmware fail!\n");
        goto error3;
    }

    fw_size = GetFileSize(fw_fp);

    fw = malloc(fw_size);
    if (!fw) {
        printf("malloc error!\n");
        goto error2;
    }

    if (fread(fw, fw_size, 1, fw_fp) != 1) {
        printf("read firmware error!\n");
        goto error1;
    }

    ota_info.magic = OTA_MAGIC;
    ota_info.chipid = chipid;
    ota_info.fw_version = imageinfo.image_version;
    ota_info.fw_length = fw_size;

    ota_crc32 = crc32(0, (unsigned char *)&ota_info, sizeof(OTA_INFO));
    ota_crc32 = crc32(ota_crc32, (unsigned char *)fw, fw_size);

    if (fwrite(&ota_info, sizeof(OTA_INFO), 1, ota_fp) != 1) {
        printf("write ota info error!\n");
        goto error1;
    }

    if (fwrite(fw, fw_size, 1, ota_fp) != 1) {
        printf("write firmware error!\n");
        goto error1;
    }

    if (fwrite(&ota_crc32, sizeof(ota_crc32), 1, ota_fp) != 1) {
        printf("write crc32 error!\n");
        goto error1;
    }

    ret = 0;

error1:
    free(fw);
error2:
    fclose(fw_fp);
error3:
    fclose(ota_fp);
error4:
    return ret;
}
