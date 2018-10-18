/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_exit.c: vsp exit test case
 *
 */

#include <stdio.h>
#include <stdlib.h>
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

    // Enter Upgrade
    result = ioctl(vsp_fd, VSP_IOC_ENTER_UPGRADE);
    if (result) {
        printf("Failed to switch MCU to upgrade Mode!");
        return -1;
    }

    close(vsp_fd);
    result = system("poweroff");
    if (result) {
        printf("run poweroff error\n");
        return -1;
    }

    return 0;
}
