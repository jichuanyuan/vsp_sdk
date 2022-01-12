/* Voice Signal Preprocess
 * Copyright (C) 1991-2019 Nationalchip Co., Ltd
 * All Rights Reserved!
 *
 * factory_test: Set KWS list demo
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

#include <vsp_param.h>
#include <vsp_ioctl.h>

#define VSP_DEV_PATH "/dev/"VSP_DEVICE_NAME

const static VSP_KWS_SOURCE g_kws_param_list[] = {
    {"xiao K xiao K",       {14, 38, 10, 33, 14, 38, 10, 33},   8, 830, 830, 100, KWS_TYPE_DEALY2DECODE},
    {"xiao du xiao du",     {14, 38, 5, 22, 14, 38, 5, 22},     8, 870, 860, 102, 1},
    {"xiao yi xiao yi",     {14, 38, 20, 21, 14, 38, 20, 21},   8, 890, 890, 103, 1},
    {"xiao ming xiao ming", {14, 38, 3, 40, 14, 38, 3, 40},     8, 895, 895, 104, 1},
    {"jie ting dian hua",   {12, 30, 6, 40, 5, 42, 11, 26},     8, 810, 810, 105, 0},
    {"gua duan dian hua",   {9, 26, 5, 43, 5, 42, 11, 26},      8, 805, 805, 106, 0},
    {"shang yi qu",         {60, 56, 20, 21, 13, 23},           6, 890, 890, 107, 0},
    {"xia yi qu",           {14, 25, 20, 21, 13, 23},           6, 885, 885, 108, 0},
};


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

    // Switch Mode to FACTORY
    VSP_IOC_MODE_TYPE work_mode = VSP_IOC_MODE_ACTIVE;
    result = ioctl(fd, VSP_IOC_SWITCH_MODE, work_mode);
    if (result || work_mode != VSP_IOC_MODE_ACTIVE) {
        printf("Failed to switch to ACTIVE mode!\n");
        return -1;
    }

    VSP_PARAM vsp_param;
    vsp_param.type = VSP_PARAM_TYPE_KWS_CONFIG;
    vsp_param.param.cmd.buff_addr = (unsigned int)g_kws_param_list;
    vsp_param.param.cmd.buff_size = sizeof(g_kws_param_list);

    VSP_IOC_PARAM param;
    param.addr = &vsp_param;
    param.size = sizeof(vsp_param);
    result = ioctl(fd, VSP_IOC_SET_PARAM, &param);
    if (result) {
        printf("Idle Failed to put opt buffer!\n");
        return result;
    }

    return 0;
}
