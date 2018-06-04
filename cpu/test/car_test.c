/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * All Rights Reserved!
 *
 * car_test: Test Toy Car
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

#define RESET         0
#define ACTIVE        22
#define FLICKER       17
#define STOP          23
#define STEP_FORWARD  20
#define STEP_BACKWARD 21
#define AROUND        18
#define TURN_RIGHT    13
#define TURN_LEFT     12

#define VSP_DEV_PATH "/dev/"VSP_DEVICE_NAME

//=================================================================================================

// Default options
int option_mode = -1;
int Ori_Send_Data = 0xff;

int Gpio_Write(int *Gpio_Device_Fd, int mask, int valid_data)
{
    int result = 0;
    for(int i = 0; i < 6; i++)
        if ( (mask >> i) & 0x01 )
        {
            if( ((Ori_Send_Data >> i) & 0x01) != ((valid_data >> i) & 0x01) )
            {
                //printf("write data %x-%x\n", mask, valid_data);
                if ((valid_data >> i) & 0x01)
                {
                    Ori_Send_Data |= (1 << i);
                    result = write(Gpio_Device_Fd[6 - i - 1], "1", 1);
                }
                else
                {
                    Ori_Send_Data &= (~(1 << i));
                    result = write(Gpio_Device_Fd[6 - i - 1], "0", 1);
                }
            }
        }
    return result;
}

//-------------------------------------------------------------------------------------------------

static const char *option_string = "m:vh?";

int main(int argc, char **argv)
{
    int fd;
    int result;
    int state = RESET;
    int play_flag = 0;
    int num = 0, flag = 0;
    int GpioFileFD[6];
    int IsNormalExitOrNot = 0;
    char play_url[40] = "/player.sh";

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

    const char *GpioPath[6] = {
        "/sys/class/gpio/gpio6/value",   //右
        "/sys/class/gpio/gpio7/value",   //左
        "/sys/class/gpio/gpio25/value",  //后
        "/sys/class/gpio/gpio26/value",  //前
        "/sys/class/gpio/gpio23/value",  //LED L
        "/sys/class/gpio/gpio24/value"   //LED R
    };

    for(int i = 0; i < 6; i++)
        GpioFileFD[i] = -1;

    // Open Gpio Device
    for(int i = 0; i < 6; i++)
    {
        fd = open(GpioPath[i], O_RDWR);
        if (fd < 0) {
            printf("Failed to open gpio %d\n", i);
            return fd;
        }
        GpioFileFD[i] = fd;
    }

    // Open Device
    fd = open(VSP_DEV_PATH, O_RDONLY);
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
            printf("previous_state: %d", state);

            if (state != context.kws)
            {
                state = context.kws;
                printf("state has changed to: %d\n", state);

                if (IsNormalExitOrNot == 2)
                {
                    num = 0;
                    sprintf(play_url, "/play.sh %s", "1");
                    system(play_url);
                    Gpio_Write(GpioFileFD, 0x3c, 0x3c);
                    Gpio_Write(GpioFileFD, 0x3f, 0x00);
                }

                if( state == STEP_FORWARD)
                    play_flag = 0;
            }
        }

        switch(state)
        {
            case RESET:
                num = 0;
                if(!play_flag)
                {   
                    sprintf(play_url, "/player.sh %s %s", "/media/tts/2.mp3", "4");
                    system(play_url);
                    play_flag = 1;
                }
                Gpio_Write(GpioFileFD, 0x3f, 0x00);
                break;
            case ACTIVE:
                num = 0;
                Gpio_Write(GpioFileFD, 0x3f, 0x03);
                break;
            case STOP:
                IsNormalExitOrNot = 1; //Normal Exit
                Gpio_Write(GpioFileFD, 0x3c, 0x3c);
                state = RESET;
                break;
            case FLICKER:
                num += 1;
                if(num == 10)
                {
                    num = 0;
                    flag = ~flag;
                    flag &= 0x01;
                }
                if (flag)
                    Gpio_Write(GpioFileFD, 0x03, 0x00);
                else
                    Gpio_Write(GpioFileFD, 0x03, 0x03);
                break;
            case STEP_FORWARD:
                num += 1;
                IsNormalExitOrNot = 2;
                if(!play_flag)
                {   
                    sprintf(play_url, "/play.sh %s %s", "/media/tts/32.mp3", "2s");
                    system(play_url);
                    play_flag = 1;
                }
                if (num < 40)
                    Gpio_Write(GpioFileFD, 0x3c, 0x1c);
                else
                    state = STOP;
                break;
            case STEP_BACKWARD:
                num += 1;
                IsNormalExitOrNot = 2;
                if (num < 45)
                    Gpio_Write(GpioFileFD, 0x3c, 0x2c);
                else
                    state = STOP;
                break;
            case TURN_LEFT:
                num += 1;
                IsNormalExitOrNot = 2;
                if (num < 4)
                    Gpio_Write(GpioFileFD, 0x3f, 0x10);
                else if (num < 8)
                    Gpio_Write(GpioFileFD, 0x3f, 0x12);
                else if (num < 50)
                    Gpio_Write(GpioFileFD, 0x3f, 0x16);
                else if (num < 60)
                    Gpio_Write(GpioFileFD, 0x3f, 0x1e);
                else
                    state = STOP;
                break;
            case TURN_RIGHT:
                num += 1;
                IsNormalExitOrNot = 2;
                if (num < 4)
                    Gpio_Write(GpioFileFD, 0x3f, 0x10);
                else if (num < 8)
                    Gpio_Write(GpioFileFD, 0x3f, 0x11);
                else if (num < 50)
                    Gpio_Write(GpioFileFD, 0x3f, 0x19);
                else if (num < 60)
                    Gpio_Write(GpioFileFD, 0x3f, 0x1d);
                else
                    state = STOP;
                break;
            case AROUND:
                num += 1;
                IsNormalExitOrNot = 2;
                if(num < 200)
                    Gpio_Write(GpioFileFD, 0x3c, 0x14);
                else
                    state = STOP;
                break;
            default:
                break;
        }
    }
    
    return 0;
}


