/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 Nationalchip Co., Ltd
 * All Rights Reserved!
 *
 * active_led_test
 *
 */
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <pthread.h>

#include <sys/types.h>
#include <sys/stat.h>
#include <sys/ioctl.h>

#include <vsp_ioctl.h>

#define VSP_DEV_PATH "/dev/"VSP_DEVICE_NAME

static const unsigned int pixel_queue[] = {
    0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff2b9547,
    0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff2b9547,0xff000000,
    0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff2b9547,0xff000000,0xff000000,
    0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff2b9547,0xff000000,0xff000000,0xff000000,
    0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xffff8f00,0xff000000,0xff000000,0xff000000,0xff000000,
    0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xffff8f00,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,
    0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xffff8f00,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,
    0xff000000,0xff000000,0xff000000,0xff000000,0xffff8f00,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,
    0xff000000,0xff000000,0xff000000,0xffff8f00,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,
    0xff000000,0xff000000,0xffff8f00,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,
    0xff000000,0xffff8f00,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,
    0xffff8f00,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,
    0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,
};

int main(int argc, char **argv)
{
    int result;
    VSP_IOC_LED_FRAME led_frame;
    VSP_IOC_PIXEL pixel[12] = {{0}};

    led_frame.transition = 0;
    led_frame.duration = 1;
    led_frame.pixels.addr = (void *)pixel;
    led_frame.pixels.size = 48;

    // Open Device
    int fd = open(VSP_DEV_PATH, O_RDONLY);
    if (fd < 0) {
        printf("Failed to open device\n");
        return fd;
    }

    // Switch Mode to ACTIVE
    VSP_IOC_MODE_TYPE work_mode = VSP_IOC_MODE_ACTIVE;
    result = ioctl(fd, VSP_IOC_SWITCH_MODE, work_mode);
    if (result || work_mode != VSP_IOC_MODE_ACTIVE) {
        printf("Failed to switch to ACTIVE mode!\n");
        return result;
    }

    VSP_IOC_CONTEXT context;
    memset(&context, 0, sizeof(context));

    int count = 0;
    while(1) {
        result = ioctl(fd, VSP_IOC_GET_CONTEXT, &context);
        if (result) {
            printf("Failed to Get Context!\n");
            usleep(10000);
        //    return result;
        }

        int offset = ((context.direction + 240)/30)%12;
        if (context.kws) {
            count = 0;
            memcpy(pixel, (pixel_queue + 12 * offset), led_frame.pixels.size);
        }
        else {
            if(count++ > 60)memcpy(pixel, (pixel_queue + (12 * 12)), led_frame.pixels.size);
        }
        result = ioctl(fd, VSP_IOC_PUT_LED_FRAME, &led_frame);
        if (result) {
            printf("Failed to feed LED Frame to VSP!");
            return result;
        }
    }

    return 0;
}


