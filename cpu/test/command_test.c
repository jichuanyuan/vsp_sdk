/* Voice Signal Preprocess
 * Copyright (C) 1991-2019 Nationalchip Co., Ltd
 * All Rights Reserved!
 *
 * command_test:
 *
 */
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>

#include <sys/types.h>
#include <sys/stat.h>
#include <sys/ioctl.h>

#include <vsp_ioctl.h>

#define VSP_DEV_PATH "/dev/"VSP_DEVICE_NAME

int main(int argc, char **argv)
{
    int result;

    // Open Device
    int fd = open(VSP_DEV_PATH, O_RDONLY);
    if (fd < 0) {
        printf("Failed to open device\n");
        return fd;
    }

    // Get Context size
    VSP_IOC_INFO info;
    result = ioctl(fd, VSP_IOC_GET_INFO, &info);
    if (result) {
        printf("Failed to get system info!\n");
        return result;
    }

    printf("==========================================================\n");
    printf(" Message Version:               %x\n", info.msg_version);
    printf(" Kernel's IOC Version:          %x\n", info.ioc_version);
    printf(" Our IOC Version:               %x\n", VSP_IOC_VERSION);
    printf(" Sample Rate:                   %d (Hz)\n", info.sample_rate);
    printf(" MIC Channel Number:            %d (channels)\n", info.mic_num);
    printf(" REF Channel Number:            %d (channels)\n", info.ref_num);
    printf(" OUT Channel Number:            %d (channels)\n", info.out_num);
    printf(" OUT Interlaced:                %d\n", info.out_interlaced);
    printf(" Audio Frame Length:            %d (ms)\n", info.frame_length);
    printf(" Audio Frame Num in Context:    %d (frames)\n", info.frame_num);
    printf(" Features Dimension:            %d (dims)\n", info.features_dim);
    printf(" Extra Buffer Size:             %d (bytes)\n", info.ext_buffer_size);
    printf(" LED Number:                    %d\n", info.led_num);
    printf(" CMD Number:                    %d\n", info.cmd_num);
    printf(" CMD Size:                      %d\n", info.cmd_size);
    printf(" CMD Data Size:                 %d (4KBytes)\n", info.cmd_data_size);
    printf("==========================================================\n");

    // Switch Mode to ACTIVE
    VSP_IOC_MODE_TYPE work_mode = VSP_IOC_MODE_ACTIVE;
    result = ioctl(fd, VSP_IOC_SWITCH_MODE, work_mode);
    if (result || work_mode != VSP_IOC_MODE_ACTIVE) {
        printf("Failed to switch to ACTIVE mode!\n");
        return -1;
    }

    unsigned int cmd_data_size = 0;
    void *cmd_data_buffer = NULL;
    if (info.cmd_data_size) {
        cmd_data_size   = info.cmd_data_size * 4 * 1024;
        cmd_data_buffer = malloc(cmd_data_size);
        if (!cmd_data_buffer) {
            fprintf (stderr, "Failed to allocate %d bytes for cmd data buffer!\n", cmd_data_size);
            return -1;
        }
    }

    VSP_IOC_COMMAND command;
    memset(&command, 0, sizeof(command));

    if (info.cmd_data_size) {
        command.cmd_data.addr = cmd_data_buffer;
        command.cmd_data.size = cmd_data_size;
        printf("command data    = 0x%x\n", *((unsigned int*)(command.cmd_data.addr)));
    }

    while (1) {
        result = ioctl(fd, VSP_IOC_GET_MCU_COMMAND, &command);
        if (result) {
            printf("Failed to Get Command!\n");
            continue;
        }
        if (command.cmd_id) {
            printf("command id      = %d\n", command.cmd_id);
            if (info.cmd_data_size) {
                printf("command data    = 0x%x\n", *((unsigned int*)(command.cmd_data.addr)));
            }
        }
    }

    return 0;
}

