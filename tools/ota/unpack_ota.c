/* Voice Signal Preprocess
 * Copyright (C) 1991-2019 Nationalchip Co., Ltd
 *
 * unpack_ota.c: unpack ota bin
 *
 */
#include <stdio.h>
#include <getopt.h>
#include <string.h>
#include <stdlib.h>

#include "../libs/crc.h"
#include "ota.h"

#define UNPACK_OTA_VERSION "0.1.0"

#define OTA_TABLE_MAX 4

typedef struct {
    uint32_t chipid;
    uint32_t fw_version;
    uint32_t fw_length;
    uint32_t offset;
} OTA_TABLE;

static const struct option longopts[] = {
    {"chipid",       required_argument, NULL, 't'},
    {"firmware",     required_argument, NULL, 'f'},
    {"output",       required_argument, NULL, 'o'},
    {"dump-all",     required_argument, NULL, 'd'},
    {"dump-version", required_argument, NULL, 'V'},
    {"help",         no_argument,       NULL, 'h'},
    {"version",      no_argument,       NULL, 'v'},
    {NULL,           0,                 NULL,  0 }
};

static void usage(FILE *out)
{
    fputs("\nUsage: unpackota [OPTION]...\n", out);
    fputs("unpack ota binary.\n", out);

    fputs("\nOptions:\n", out);
    fputs("  -t, --chipid <chipid>  compatible chip id\n", out);
    fputs("  -f, --firmware <file>  ota binary\n", out);
    fputs("  -o, --output <file>    place the output into <file>\n", out);
    fputs("  -d, --dump-all         dump ota binary info\n", out);
    fputs("  -V, --dump-version     dump ota binary version by chipid\n", out);
    fputs("  -h, --help             display this help and exit\n", out);
    fputs("  -v, --version          output version information and exit\n", out);
}

static size_t GetFileSize(FILE *fp)
{
    size_t filesize = 0;
    fseek(fp, 0L, SEEK_END);
    filesize = ftell(fp);
    fseek(fp, 0L, SEEK_SET);

    return filesize;
}

static int ParseOTAFile(const char *path, OTA_TABLE *ota_table, int table_len)
{
    FILE *fp;
    int cnt = 0;
    size_t filesize;
    size_t readlen = 0;
    OTA_INFO ota_info;

    if ((fp = fopen(path, "r")) == NULL) {
        printf("open ota file fail!\n");
        return -1;
    }

    filesize = GetFileSize(fp);
    while ((readlen < filesize) && (cnt < table_len)) {
        if (filesize - readlen < sizeof(OTA_INFO)) {
            printf("ota file format error\n");
            goto error;
        }

        if (fread(&ota_info, sizeof(OTA_INFO), 1, fp) != 1) {
            printf("read ota info error!\n");
            goto error;
        }

        if (ota_info.magic != OTA_MAGIC) {
            printf("ota file format error!\n");
            goto error;
        }

        ota_table[cnt].chipid = ota_info.chipid;
        ota_table[cnt].fw_version = ota_info.fw_version;
        ota_table[cnt].offset = readlen;
        ota_table[cnt].fw_length = ota_info.fw_length;

        readlen += sizeof(OTA_INFO);
        fseek(fp, ota_info.fw_length+OTA_CRC32_SIZE, SEEK_CUR);
        readlen += ota_info.fw_length + OTA_CRC32_SIZE;
        cnt++;
    }

    fclose(fp);
    return 0;

error:
    fclose(fp);
    return -1;
}

static OTA_TABLE *GetTargetOTA(OTA_TABLE *ota_table, int table_len, uint32_t chipid)
{
    int i;
    int len = table_len < OTA_TABLE_MAX ? table_len : OTA_TABLE_MAX;

    for (i = 0;i < len; i++) {
        if (ota_table[i].chipid == chipid) {
            return &ota_table[i];
        }
    }
    return NULL;
}

static void DumpOTATable(OTA_TABLE *ota_table, int table_len)
{
    int i;
    int len = table_len < OTA_TABLE_MAX ? table_len : OTA_TABLE_MAX;

    for (i = 0; i < len; i++) {
        if (ota_table[i].chipid != 0) {
            printf("firmware %d:\n", i+1);
            printf("  chipid  : 0x%x\n", ota_table[i].chipid);
            printf("  version : 0x%x\n", ota_table[i].fw_version);
            printf("  size    : 0x%x\n", ota_table[i].fw_length);
        }
    }
}

static int Unpack(const char *infile, const char *outfile, OTA_TABLE *target_ota)
{
    char *fw;
    FILE *infp, *outfp;
    uint32_t old_crc32;
    uint32_t new_crc32;
    int ret = -1;
    OTA_INFO ota_info;

    if ((infp = fopen(infile, "r")) == NULL) {
        printf("open ota file fail!\n");
        goto error4;
    }

    if ((outfp = fopen(outfile, "w")) == NULL) {
        printf("open output file fail!\n");
        goto error3;
    }

    fseek(infp, target_ota->offset, SEEK_SET);
    if (fread(&ota_info, sizeof(OTA_INFO), 1, infp) != 1) {
        printf("read ota info error!\n");
        goto error2;
    }

    fw = malloc(ota_info.fw_length);
    if (!fw) {
        printf("malloc error!\n");
        goto error2;
    }

    if (fread(fw, ota_info.fw_length, 1, infp) != 1) {
        printf("read firmware error!\n");
        goto error1;
    }

    if (fread(&old_crc32, sizeof(old_crc32), 1, infp) != 1) {
        printf("read firmware crc32 error!\n");
        goto error1;
    }

    new_crc32 = crc32(0, (unsigned char *)&ota_info, sizeof(OTA_INFO));
    new_crc32 = crc32(new_crc32, fw, ota_info.fw_length);

    if (old_crc32 != new_crc32) {
        printf("firmware is crashed!\n");
        goto error1;
    }

    if (fwrite(fw, ota_info.fw_length, 1, outfp) != 1) {
        printf("write firmware error!\n");
        goto error1;
    }
    ret = 0;

error1:
    free(fw);
error2:
    fclose(outfp);
error3:
    fclose(infp);
error4:
    return ret;
}

static int OTADumpVersion(const OTA_TABLE *target_ota)
{
    uint32_t fw_version = target_ota->fw_version;
    uint8_t version     = (fw_version & 0x00FF0000) >> 16;
    uint8_t patchlevel  = (fw_version & 0x0000FF00) >> 8;
    uint8_t sublevel    = (fw_version & 0x000000FF);

    printf("%d.%d.%d\n", version, patchlevel, sublevel);

    return 0;
}

int main(int argc, char *argv[])
{
    int c, i;
    OTA_TABLE ota_table[OTA_TABLE_MAX] = {0};
    OTA_TABLE *target_ota = NULL;
    uint32_t chipid = 0;
    char *ota_path = NULL;
    char *output_path = "./vsp.bin";
    OTA_INFO ota_info;
    int dump_all = 0;
    int dump_version = 0;

    if (argc < 2) {
        usage(stderr);
        return -1;
    }

    while ((c = getopt_long(argc, argv, "dVt:f:o:hv",
                    longopts, NULL)) != -1) {
        switch (c) {
        case 't':
            chipid = strtoul(optarg, NULL, 0);
            break;
        case 'd':
            dump_all = 1;
            break;
        case 'V':
            dump_version = 1;
            break;
        case 'f':
            ota_path = optarg;
            break;
        case 'o':
            output_path = optarg;
            break;
        case 'h':
            usage(stdout);
            return 0;
        case 'v':
            printf("V%s\n", UNPACK_OTA_VERSION);
            return 0;
        default:
            usage(stderr);
            return -1;
        }
    }

    if (!ota_path) {
        printf("Please specify ota binary by -f\n");
        return -1;
    }

    if (ParseOTAFile(ota_path, ota_table, OTA_TABLE_MAX) < 0) {
        printf("Parse ota binary fail!\n");
        return -1;
    }

    if (dump_all) {
        DumpOTATable(ota_table, OTA_TABLE_MAX);
        return 0;
    }

    if (chipid == 0) {
        printf("Please specify chipid by -t\n");
        return -1;
    }

    target_ota = GetTargetOTA(ota_table, OTA_TABLE_MAX, chipid);
    if (!target_ota) {
        return -1;
    }

    if (dump_version) {
        OTADumpVersion(target_ota);
        return 0;
    }

    if (Unpack(ota_path, output_path, target_ota) < 0) {
        printf("unpack error!\n");
        return -1;
    }

    return 0;
}

