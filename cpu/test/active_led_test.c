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
    0xffff8f00,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff0000ff,
    0xff000000,0xffff8f00,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff0000ff,
    0xff000000,0xff000000,0xffff8f00,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff0000ff,0xff000000,
    0xff000000,0xff000000,0xff000000,0xffff8f00,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff0000ff,0xff000000,
    0xff000000,0xff000000,0xff000000,0xff000000,0xffff8f00,0xff000000,0xff000000,0xff000000,0xff000000,0xff0000ff,0xff000000,0xff000000,
    0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xffff8f00,0xff000000,0xff000000,0xff000000,0xff0000ff,0xff000000,0xff000000,
    0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xffff8f00,0xff000000,0xff0000ff,0xff000000,0xff000000,0xff000000,
    0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xffff8f00,0xff0000ff,0xff000000,0xff000000,0xff000000,
    0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff0000ff,0xff2b9547,0xff040200,0xff000000,0xff000000,
    0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff0000ff,0xff000000,0xff2b9547,0xff000000,0xff000000,
    0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff0000ff,0xff000000,0xff000000,0xff000000,0xff2b9547,0xff130c05,
    0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff0000ff,0xff000000,0xff000000,0xff000000,0xff000000,0xff2b9547,
    0xff2b9547,0xff000000,0xff000000,0xff000000,0xff000000,0xff0000ff,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,
    0xff030c06,0xff288a42,0xff000000,0xff000000,0xff000100,0xff0000ff,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,
    0xff000000,0xff010302,0xff2c994a,0xff000000,0xff0000ff,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,
    0xff000000,0xff000000,0xff010301,0xff217b2f,0xff0000ff,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,
    0xff000000,0xff000000,0xff000000,0xff0000ff,0xff00f0ff,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,
    0xff000000,0xff000000,0xff02030d,0xff0000ff,0xff000000,0xff00f0ff,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,
    0xff000000,0xff000000,0xff0000ff,0xff000000,0xff000000,0xff000000,0xff00f0ff,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,
    0xff000000,0xff02040d,0xff0000ff,0xff000000,0xff000000,0xff000000,0xff000000,0xff00f0ff,0xff000000,0xff000000,0xff000000,0xff000000,
    0xff000000,0xff0000ff,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff00f0ff,0xff000000,0xff000000,0xff000000,
    0xff040615,0xff0000ff,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff00f0ff,0xff000000,0xff000000,
    0xff0000ff,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff00f0ff,0xff000000,
    0xff0000ff,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff000000,0xff00f0ff,
};


void *led_poll(void *data)
{    
    int result;
    VSP_IOC_LED_FRAME led_frame;
    VSP_IOC_PIXEL pixel[12] = {{0}};

    led_frame.transition = 100;
    led_frame.duration = 100;
    led_frame.pixels.addr = (void *)pixel;
    led_frame.pixels.size = 48;

    // Open Device
    int fd = open(VSP_DEV_PATH, O_RDONLY);
    if (fd < 0) {
        printf("Failed to open device\n");
        return NULL;
    }
    
    // Switch Mode to ACTIVE
    VSP_IOC_MODE_TYPE work_mode = VSP_IOC_MODE_ACTIVE;
    result = ioctl(fd, VSP_IOC_SWITCH_MODE, work_mode);
    if (result || work_mode != VSP_IOC_MODE_ACTIVE) {
        printf("Failed to switch to ACTIVE mode!\n");
        return NULL;
    }
    
    int i = 0;   
    while (1) {
        if (i == sizeof(pixel_queue) / led_frame.pixels.size)
            i = 0;
        
        memcpy(pixel, (pixel_queue + (i * 12)), led_frame.pixels.size);

        result = ioctl(fd, VSP_IOC_PUT_LED_FRAME, &led_frame);
        if (result) {
            printf("Failed to feed LED Frame to VSP! %d\n", i);
            return NULL;
        }
        ++i;
    }

}

void *active_test(void *data)
{
    int result;
    
    // Open Device
    int fd = open(VSP_DEV_PATH, O_RDONLY);
    if (fd < 0) {
        printf("Failed to open device\n");
        return NULL;
    }
    
    // Get Context size
    VSP_IOC_INFO info;
    result = ioctl(fd, VSP_IOC_GET_INFO, &info);
    if (result) {
        printf("Failed to get system info!\n");
        return NULL;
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
        return NULL;
    }
    
    // Create Context Buffer
    VSP_IOC_CONTEXT context;
    memset(&context, 0, sizeof(context));
    while (1) {
        result = ioctl(fd, VSP_IOC_GET_CONTEXT, &context);
        if (result) {
            //printf("Failed to Get Context!\n");
            usleep(10000);
            continue;
        }
        printf("Context ID: %d\t| VAD: %d\t| KWS: %d\t| DOA: %d\n", context.ctx_index, context.vad, context.kws, context.direction);
    }
 
}

int main(int argc, char **argv)
{
    pthread_t active_h, led_h;
    pthread_create(&active_h, NULL, active_test, 0);
    pthread_create(&led_h, NULL, led_poll, 0);
    pthread_join(active_h, NULL);
    pthread_join(led_h, NULL);
    return 0;
}
