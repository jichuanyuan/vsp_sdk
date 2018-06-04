/* Voice Signal Preprocess
 * Copyright (C) 1991-2017 Nationalchip Co., Ltd
 * All Rights Reserved!
 *
 * kws_test: Keyword Test
 *
 */

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <getopt.h>
#include <string.h>

#include <sys/types.h>
#include <sys/stat.h>
#include <sys/ioctl.h>

#include <vsp_ioctl.h>

#define VSP_DEV_PATH "/dev/"VSP_DEVICE_NAME

//=================================================================================================

// Default options
int option_mode = -1;

//-------------------------------------------------------------------------------------------------

static const char *option_string = "m:vh?";

int main(int argc, char **argv)
{
    int result;
    
    // Get option value from command line
    int opt;
    while((opt = getopt(argc, argv, option_string)) != -1)
    {
        switch(opt)
        {
            case 'm':
                if (strncmp(optarg, "active", 1) == 0) {
                    option_mode = VSP_IOC_MODE_ACTIVE;
                } else if (strncmp(optarg, "uac", 1) == 0) {
                    option_mode = VSP_IOC_MODE_UAC;
                } else {
                    printf("Unsupport VSP mode: %s\n", optarg);
                }
                break;
            case 'v':   /* Version */
                printf("vspdump version: 1.0.0\n");
                return 0;
            case 'h':   /* Help */
                printf("vspdump [-d <duration>][-b <active|uac|bypass>] <output file>\n");
                return 0;
            case '?':
                if (optopt == 'd')
                    fprintf (stderr, "Option -%c requires an argument.\n", optopt);
                else if (isprint (optopt))
                    fprintf (stderr, "Unknown option `-%c'.\n", optopt);
                else
                    fprintf (stderr, "Unknown option character `\\x%x'.\n", optopt);
                return 1;
            default:
                abort();
        }
    }
    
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
        
        if (context.kws) {
            printf("Context ID: % 8d | VAD: % 8d | KWS: % 8d\n", context.ctx_index, context.vad, context.kws);
        }
    }
    
    return 0;
}
