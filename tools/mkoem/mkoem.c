/* Voice Signal Preprocess
 * Copyright (C) 1991-2019 Nationalchip Co., Ltd
 *
 * mkoem.c: make oem bin
 *
 */
#include <stdio.h>
#include <unistd.h>
#include <getopt.h>
#include <string.h>
#include <stddef.h>
#include <stdlib.h>

#include "crc.h"

#define MKOEM_VERSION "0.1.0"

#define OEM_SIZE       (64*1024)
#define OEM_MAGIC      0x4F454D48 // "OEMH"
#define OEM_VERSION    0x00000001
#define OEM_CRC32_LEN  4
#define OEM_SN_LEN     8
#define OEM_PAD        0xFF

#define TMP_LEN        128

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

static const struct option longopts[] = {
    {"hardware-version", required_argument, NULL, 'H'},
    {"software-version", required_argument, NULL, 'S'},
    {"sn",               required_argument, NULL, 'N'},
    {"vender-id",        required_argument, NULL, 'V'},
    {"product-id",       required_argument, NULL, 'P'},
    {"firmwall-path",    required_argument, NULL, 'f'},
    {"output",           required_argument, NULL, 'o'},
    {"help",             no_argument,       NULL, 'h'},
    {"version",          no_argument,       NULL, 'v'},
    {NULL, 0, NULL, 0}
};

static void usage(FILE *out)
{
    fputs("\nUsage: mkoem [OPTION]...\n", out);
    fputs("make oem binary.\n", out);

    fputs("\nOptions:\n", out);
    fputs("  -H, --hard-version <verison>   set hardware version\n", out);
    fputs("  -S, --soft-version <verison>   set sotfware version\n", out);
    fputs("  -N, --sn <serial number>       set serial number\n", out);
    fputs("  -V, --vender-id <vid>          set vender id\n", out);
    fputs("  -P, --product-id <pid>         set product id\n", out);
    fputs("  -f, --firmwall <file>          software bin file\n", out);
    fputs("  -o, --output <file>            place the output into <file>\n", out);
    fputs("  -h, --help                     display this help and exit\n", out);
    fputs("  -v, --version                  output version information and exit\n", out);
}

static int mkoem_get_software_crc32(char *path, uint32_t *software_crc32)
{
    FILE *fp;
    char buf[1024];
    size_t readlen;
    size_t filesize;

    fp = fopen(path, "rb");
    if (!fp) {
        printf("open file %s error\n", path);
        return -1;
    }

    fseek(fp, 0L, SEEK_END);
    filesize = ftell(fp);
    fseek(fp, 0L, SEEK_SET);

    *software_crc32 = 0;
    while (filesize > 0) {
        readlen = filesize < 1024 ? filesize : 1024;
        if (fread(buf, readlen, 1, fp) != 1) {
            printf("read error!\n");
            fclose(fp);
            return -1;
        }
        *software_crc32 = crc32(*software_crc32, buf, readlen);
        filesize -= readlen;
    }

    fclose(fp);
    return 0;

}

int main(int argc, char *argv[])
{

    int i, c;
    FILE *fp;
    OEM_INFO *oem_info;
    char oem_buf[OEM_SIZE];
    char tmp[TMP_LEN];
    int optarg_len;
    char *oem_path = "oem.bin";
    int software_version_flag = 0;
    int software_crc32_flag = 0;

    for (i = 0; i < OEM_SIZE; i++)
        oem_buf[i] = OEM_PAD;

    oem_info = (OEM_INFO *)&oem_buf;

    oem_info->magic = OEM_MAGIC;
    oem_info->oem_version = OEM_VERSION;

    while ((c = getopt_long(argc, argv, "H:S:N:V:P:o:f:hv",
                    longopts, NULL)) != -1) {
        switch (c) {
        case 'H':
            oem_info->hardware_version = strtoul(optarg, NULL, 0);
            break;
        case 'S':
            oem_info->software_version = strtoul(optarg, NULL, 0);
            software_version_flag = 1;
            break;
        case 'N':
            optarg_len = strlen(optarg);
            if (optarg_len != OEM_SN_LEN) {
                printf("SN error!\n");
                return -1;
            }
            optarg_len = optarg_len > OEM_SN_LEN ? OEM_SN_LEN : optarg_len;
            strncpy(oem_info->sn, optarg, optarg_len);
            break;
        case 'V':
            oem_info->vender_id = strtoul(optarg, NULL, 0);
            break;
        case 'P':
            oem_info->product_id = strtoul(optarg, NULL, 0);
            break;
        case 'f':
            mkoem_get_software_crc32(optarg, &oem_info->software_crc32);
            software_crc32_flag = 1;
            break;
        case 'o':
            oem_path = optarg;
            break;
        case 'h':
            usage(stdout);
            break;
        case 'v':
            printf("V%s\n", MKOEM_VERSION);
            break;
        default:
            usage(stderr);
            break;
        }
    }

    if (software_version_flag != 1) {
        printf("Please specify software version by -S\n");
        usage(stderr);
        return -1;
    }

    if (software_version_flag != 1) {
        printf("Please specify software path by -f\n");
        usage(stderr);
        return -1;
    }

    if ((fp = fopen(oem_path, "w")) == NULL) {
        printf("open faile!\n");
        return -1;
    }

    oem_info->oem_crc32 = crc32(0, (unsigned char *)oem_info, sizeof(OEM_INFO)-OEM_CRC32_LEN);

    if (fwrite(oem_buf, OEM_SIZE, 1, fp) != 1) {
        printf("write error!\n");
        fclose(fp);
        return -1;
    }

    printf("OEM info:\n");
    printf("  software version: 0x%x\n", oem_info->software_version);
    printf("  software crc32  : 0x%x\n", oem_info->software_crc32);

    fclose(fp);

    return 0;
}
