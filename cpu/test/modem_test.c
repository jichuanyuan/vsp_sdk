/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * modem_test: Test Voice Modem mode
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

    unsigned int frame_size = info.frame_length * info.sample_rate / 1000;
    unsigned int channel_size = frame_size * info.frame_num;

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
    printf("==========================================================\n");
    
    // Switch Mode to MODEM
    VSP_IOC_MODE_TYPE work_mode = VSP_IOC_MODE_MODEM;
    result = ioctl(fd, VSP_IOC_SWITCH_MODE, work_mode);
    if (result || work_mode != VSP_IOC_MODE_MODEM) {
        printf("Failed to switch to MODEM mode!\n");
        return -1;
    }

    // Create Context Buffer
    VSP_IOC_CONTEXT context;
    memset(&context, 0, sizeof(context));
    char *modem_buffer = (char *)malloc(channel_size * sizeof(short));
    context.out_buffer.addr = (void *)modem_buffer;
    context.out_buffer.size = channel_size * sizeof(short);

    int count = 0;
    while (1) {
        result = ioctl(fd, VSP_IOC_GET_CONTEXT, &context);
        if (result) {
            printf("Failed to Get Context!\n");
            return -1;
        }

        int length = modem_buffer[0];
        if (length) {
            modem_buffer[length + 1] = '\0';
            printf("%d | %d | %s\n", count++, length, &modem_buffer[1]);
        }
    }

    close(fd);
    return 0;
}
