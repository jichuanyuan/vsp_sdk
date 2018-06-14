/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * loaddsp: Load DSP Firmware from File
 *
 */

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>

#include <sys/types.h>
#include <sys/stat.h>
#include <sys/ioctl.h>
#include <sys/mman.h>

#include <vsp_ioctl.h>
#include <vsp_firmware.h>

#define VSP_DEV_PATH "/dev/"VSP_DEVICE_NAME

//-------------------------------------------------------------------------------------------------

#define LOG_ERROR(x...) fprintf(stderr, "[E] "x)
#define LOG_INFO(x...)  fprintf(stdout, "[I] "x)

static void _PrintHeader(void)
{
    printf("===========================================================\n");
    printf(" Voice Signal Preprocess\n");
    printf(" Copyright (C) 2001-2018 NationalChip Co., Ltd\n");
    printf(" ALL RIGHTS RESERVED!\n");
    printf(" Hello APP! [IOC: %0X]\n", VSP_IOC_VERSION);
}

//=================================================================================================

// Default options
char option_firmware_path[1024] = "dsp.bin";

//-------------------------------------------------------------------------------------------------

static const char *option_string = "vh?";

int main(int argc, char **argv)
{
    int result;

    // Get option value from command line
    int opt;
    while((opt = getopt(argc, argv, option_string)) != -1)
    {
        switch(opt)
        {
            case 'v':   /* Version */
                _PrintHeader();
                LOG_INFO("loaddsp version: 1.0.0\n");
                printf("===========================================================\n");
                return 0;
            case 'h':   /* Help */
                LOG_INFO("loaddsp <dsp.fw>\n");
                return 0;
            case '?':
                if (optopt == 'd')
                    LOG_ERROR("Option -%c requires an argument.\n", optopt);
                else if (isprint (optopt))
                    LOG_ERROR("Unknown option `-%c'.\n", optopt);
                else
                    LOG_ERROR("Unknown option character `\\x%x'.\n", optopt);
                return 1;
            default:
                abort();
        }
    }

    // Get firmware file path
    if (optind < argc) {
        strncpy(option_firmware_path, argv[optind], 1024);
    }

    // ---------------------------------------------------------------------------------------
    // Open Device
    int vsp_fd = open(VSP_DEV_PATH, O_RDONLY);
    if (vsp_fd < 0) {
        LOG_ERROR("Failed to open VSP device!\n");
        return vsp_fd;
    }

    // Get Device info
    VSP_IOC_INFO info;
    result = ioctl(vsp_fd, VSP_IOC_GET_INFO, &info);
    if (result) {
        LOG_ERROR("Failed to get VSP device info!\n");
        return result;
    }

    _PrintHeader();
    printf("====================== Configuration ======================\n");
    printf(" Message Version:               %x\n", info.msg_version);
    printf(" IOCTL Version:                 %x\n", info.ioc_version);
    printf("-----------------------------------------------------------\n");

    if (info.ioc_version != VSP_IOC_VERSION) {
        LOG_ERROR("Don't support the IOCTL Version %x\n", info.ioc_version);
        return -1;
    }

    // ---------------------------------------------------------------------------------------
    // Open Firmware File and map it to memory
    int firmware_fd = open(option_firmware_path, O_RDONLY);
    if (firmware_fd == -1) {
        LOG_ERROR("Can't open file %s!\n", option_firmware_path);
        return -1;
    }

    struct stat firmware_sb;
    if (fstat(firmware_fd, &firmware_sb) == -1) {
        LOG_ERROR("Can't get file size!\n");
        return -1;
    }

    if (!S_ISREG(firmware_sb.st_mode)) {
        LOG_ERROR("%s is not a file\n", option_firmware_path);
        return -1;
    }

    void *firmware_buffer = mmap(0, firmware_sb.st_size, PROT_READ, MAP_PRIVATE, firmware_fd, 0);
    if (firmware_buffer == MAP_FAILED) {
        LOG_ERROR("Failed to map the file!\n");
        return -1;
    }

    // Check the File Info
    VSP_FIRMWARE_DSP_HEADER *firmware_header = (VSP_FIRMWARE_DSP_HEADER *)firmware_buffer;
    if (strncmp((char *)&firmware_header->magic, VSP_FIRMWARE_MAGIC_DSP, 4)) {
        LOG_ERROR("Illegal firmware format!\n");
        return -1;
    }

    printf(" Message Version:               %x\n", firmware_header->message_version);
    printf(" PTCM Size:                     %d (bytes)\n", firmware_header->ptcm_size);
    printf(" DTCM Size:                     %d (bytes)\n", firmware_header->dtcm_size);
    printf(" SRAM Size:                     %d (bytes)\n", firmware_header->sram_size);
    printf(" SRAM Base:                     %08X\n", firmware_header->sram_base);

    printf("===========================================================\n");

    // ---------------------------------------------------------------------------------------

    // Switch Mode to IDLE and Load Firmware
    VSP_IOC_MODE_TYPE work_mode = VSP_IOC_MODE_IDLE;
    result = ioctl(vsp_fd, VSP_IOC_SWITCH_MODE, work_mode);
    if (result) {
        LOG_ERROR("Failed to switch MCU to IDLE Mode\n");
        return -1;
    }

    VSP_IOC_FIRMWARE firmware;
    firmware.buffer = firmware_buffer;
    firmware.size = firmware_sb.st_size;

    result = ioctl(vsp_fd, VSP_IOC_LOAD_DSP, &firmware);
    if (result) {
        LOG_ERROR("Failed to Load DSP firmware: %s!\n", option_firmware_path);
        return -1;
    }

    LOG_INFO("Succeed to Load DSP firmware: %s!\n", option_firmware_path);
    munmap(firmware_buffer, firmware_sb.st_size);
    close(firmware_fd);
    close(vsp_fd);

    return 0;
}
