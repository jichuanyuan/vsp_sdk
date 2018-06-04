/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * standby_test.c: Test Standby Mode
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
    printf("==========================================================\n");

    // Switch Mode to ACTIVE
    VSP_IOC_MODE_TYPE work_mode = VSP_IOC_MODE_ACTIVE;
    result = ioctl(fd, VSP_IOC_SWITCH_MODE, work_mode);
    if (result || work_mode != VSP_IOC_MODE_ACTIVE) {
        printf("Failed to switch to ACTIVE mode!\n");
        return -1;
    }
#if 0
    sleep(1);

    printf("~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n");
    printf("Enter Standby Mode(%d)\n", system("echo \"mem\" > /sys/power/state"));
    printf("~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n");

    return 0;
#endif
    //
    for (int i = 0; i < 6; i++) {
        printf("==========================================================\n");
        printf(" Iteration %d:\n", i);

        VSP_IOC_CONTEXT context;
        memset(&context, 0, sizeof(context));
        result = ioctl(fd, VSP_IOC_GET_CONTEXT, &context);
        if (result) {
            printf("* Failed to Get Context!\n");
        }
        else {
            printf("* Context ID:     %d\n", context.ctx_index);
            printf("* MIC Mask:       %d\n", context.mic_mask);
            printf("* REF Mask:       %d\n", context.ref_mask);
            printf("* Frame Index:    %d\n", context.frame_index);
            printf("* Context Index:  %d\n", context.ctx_index);
            printf("* VAD Flag:       %d\n", context.vad);
            printf("* KWS Flag:       %d\n", context.kws);
            printf("* Direction:      %d\n", context.direction);
        }

        // Enter Standby mode when iteration 3
        if (i == 2) {
            printf("~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n");
            printf("Enter Standby Mode(%d)\n", system("echo \"mem\" > /sys/power/state"));
            printf("~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n");
            VSP_IOC_WAKE_UP_REASON wakeup_reason;
            result = ioctl(fd, VSP_IOC_GET_WAKEUP_REASON, &wakeup_reason);
            if (result) {
                printf("* Failed to Get Wakeup Reason!\n");
            }
            else {
                printf("* Wakeup Reason:  %d\n", wakeup_reason);
            }
            printf("~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n");
        }
    }

    return 0;
}
