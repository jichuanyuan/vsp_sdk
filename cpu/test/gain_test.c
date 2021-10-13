#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <getopt.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/ioctl.h>

#include <vsp_ioctl.h>
#include <vsp_param.h>

#define VSP_DEV_PATH "/dev/"VSP_DEVICE_NAME

#define VERSION_GAIN_TEST 0x01

void usage(void)
{
    printf("    gain_test usage: \n\
    -m          VSP_PARAM_GAIN_CONTROL in active mode\n\
                gain_test -m <mic_gain(0-100)>\n\
                Reference values:\n\
                gain_test -m 30 \n\
    -r          VSP_PARAM_GAIN_CONTROL in active mode\n\
                gain_test -r <ref_gain(0-100)>\n\
                Reference values:\n\
                gain_test -r 0 \n");
}

int ioctl_set_param(VSP_IOC_PARAM *param)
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

    VSP_IOC_MODE_TYPE work_mode = VSP_IOC_MODE_ACTIVE;
    result = ioctl(fd, VSP_IOC_SWITCH_MODE, work_mode);
    if (result || work_mode != VSP_IOC_MODE_ACTIVE) {
        printf("Failed to switch to VSP_IOC_MODE_ACTIVE mode!\n");
        //return -1;
    }

    // Create Context Buffer
    VSP_IOC_CONTEXT context;
    memset(&context, 0, sizeof(context));
    result = ioctl(fd, VSP_IOC_GET_CONTEXT, &context);
    if (result) {
        printf("Failed to Get Context!\n");
        usleep(10000);
        return result;
    }

    result = ioctl(fd, VSP_IOC_SET_PARAM, param);
    if (result) {
        printf("Active Failed to put opt buffer!\n");
        return result;
    }

    return 0;
}
static const char *option_string = "m:r:h:?";

int main(int argc, char **argv)
{
    int gain, opt;;
    VSP_PARAM_MIC_GAIN_CONTROL mic_gain_control;
    VSP_PARAM_REF_GAIN_CONTROL ref_gain_control;
    VSP_PARAM     vsp_param;
    VSP_IOC_PARAM param;

    if((opt = getopt(argc, argv, option_string)) != -1)
    {
        switch(opt)
        {
            case 'm':
                gain = atoi(argv[2]);
                if(gain < 0 ||gain > 100)
                {
                    printf("value range 0-100\n");
                    usage();
                    return -1;
                }
                mic_gain_control.mic_gain = gain;
                vsp_param.version  = VERSION_GAIN_TEST;
                vsp_param.type     = VSP_PARAM_TYPE_MIC_GAIN_CONTROL;
                vsp_param.param.mic_gain_control = mic_gain_control;
                param.addr = &vsp_param;
                param.size = 8 + sizeof(VSP_PARAM_MIC_GAIN_CONTROL);
                break;
            case 'r':
                gain = atoi(argv[2]);
                if(gain < 0 ||gain > 100)
                {
                    printf("value range 0-100\n");
                    usage();
                    return -1;
                }
                ref_gain_control.ref_gain = gain;
                vsp_param.version  = VERSION_GAIN_TEST;
                vsp_param.type     = VSP_PARAM_TYPE_REF_GAIN_CONTROL;
                vsp_param.param.ref_gain_control = ref_gain_control;
                param.addr = &vsp_param;
                param.size = 8 + sizeof(VSP_PARAM_REF_GAIN_CONTROL);
            break;
            case '?':
            case 'h':
                usage();
                return -1;
            break;
        }
    }

    ioctl_set_param(&param);

    return 0;
}