/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_exit.c: vsp exit test case
 *
 */

#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>

#include <vsp_ioctl.h>

#define VSP_DEV_PATH "/dev/"VSP_DEVICE_NAME

int main(void)
{
    int result;

    // Open Device
    printf("vsp exit!\n");
    int vsp_fd = open(VSP_DEV_PATH, O_RDONLY);
    if (vsp_fd < 0) {
        printf("Failed to open VSP device!\n");
        return vsp_fd;
    }

    // Switch to Idle Mode
    result = ioctl(vsp_fd, VSP_IOC_SWITCH_MODE, VSP_IOC_MODE_IDLE);
    if (result) {
        printf("Failed to switch MCU to Idle Mode!");
        return -1;
    }

    // Exit VSP
    result = ioctl(vsp_fd, VSP_IOC_EXIT_VSP);
    if (result) {
        printf("Failed to exit vsp\n");
        return -1;
    }

    close(vsp_fd);

    return 0;
}
