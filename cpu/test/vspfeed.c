/* Voice Signal Preprocess
 * Copyright (C) 2001-2020 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vspfeed.c: Feed a wav file to VSP, include microphone and reference data.
 *
 */

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <getopt.h>
#include <dirent.h>
#include <string.h>

#include <sys/types.h>
#include <sys/stat.h>
#include <sys/ioctl.h>
#include <sys/time.h>

#include <vsp_ioctl.h>

#define VSP_DEV_PATH "/dev/"VSP_DEVICE_NAME

#define JUST_FEED_OUTPUT 1

typedef struct
{
    unsigned int riff_id;
    unsigned int riff_size;
    unsigned int riff_format;
} RIFF_HEADER;

typedef struct
{
    unsigned int    format_id;
    unsigned int    format_size;
    unsigned short  format_tag;
    unsigned short  channels;
    unsigned int    sample_rate;
    unsigned int    bytes_rate;
    unsigned short  block_align;
    unsigned short  bits;
} WAVE_FORMAT;

typedef struct
{
    unsigned int data_tag;
    unsigned int data_size;
} WAVE_DATA_INFO;

typedef struct
{
    RIFF_HEADER riff_header;
    WAVE_FORMAT wave_format;
    WAVE_DATA_INFO wave_data_info;
} WAVE_HEADER;

// http://soundfile.sapp.org/doc/WaveFormat/

#define SAMPLE_BITS 16

static FILE * _ReadWaveHeader(const char *path,
                                WAVE_HEADER *wave_header)
{

    printf("file %s\n", path);

    FILE* file = fopen(path, "rb");
    if (file == NULL)
        return NULL;

    if (fread((void *)wave_header, sizeof(WAVE_HEADER), 1, file) != 1) {
        fprintf(stderr, "Failed to get wav header\n");
        fclose(file);
        return NULL;
    }
    return file;
}

//=================================================================================================

// Default options
#if JUST_FEED_OUTPUT
char option_input_path[1024] = "48KHz.wav";
#else
char option_input_path[1024] = "test.wav";
#endif
int option_return_on_error = 0;
int option_silence = 0;
int option_mode = VSP_IOC_MODE_TEST;
unsigned int out_channel_enable = 0;

unsigned int mic_1_channel_enable = 1;
unsigned int mic_2_channel_enable = 1;
unsigned int mic_3_channel_enable = 1;
unsigned int mic_4_channel_enable = 1;
unsigned int mic_5_channel_enable = 1;
unsigned int mic_6_channel_enable = 1;
unsigned int ref_channel_enable = 1;
unsigned int ref_1_channel_enable = 1;
unsigned int ref_2_channel_enable = 1;
unsigned int rx_channel_enable = 1;
unsigned int rx_1_channel_enable = 1;
unsigned int rx_2_channel_enable = 1;

//-------------------------------------------------------------------------------------------------

static const char *option_string = "m:M:r:p:svhORP?";

int main(int argc, char **argv)
{
    int result;
    int enable_mic_numbers = 0;

    // Get option value from command line
    int opt;
    while((opt = getopt(argc, argv, option_string)) != -1)
    {
        switch(opt)
        {
            case 'M':
                if (strncmp(optarg, "active", 1) == 0) {
                    option_mode = VSP_IOC_MODE_ACTIVE;
                } else if (strncmp(optarg, "uac", 1) == 0) {
                    option_mode = VSP_IOC_MODE_UAC;
                } else if (strncmp(optarg, "bypass", 1) == 0) {
                    option_mode = VSP_IOC_MODE_BYPASS;
                } else if (strncmp(optarg, "test", 1) == 0) {
                    option_mode = VSP_IOC_MODE_TEST;
                } else {
                    printf("Unsupport VSP mode: %s\n", optarg);
                }
                break;
            case 's':
                option_silence = 1;
                break;
            case 'v':   /* Version */
                printf("vspfeed version: 1.0.0\n");
                return 0;
            case 'h':   /* Help */
                printf("vspfeed [-m <active|uac|bypass|test>] <output file>\n"
                       "    -O                     : Disable feed OUT channels\n");
                return 0;
            case 'm':
            {
                mic_1_channel_enable = 0;
                mic_2_channel_enable = 0;
                mic_3_channel_enable = 0;
                mic_4_channel_enable = 0;
                mic_5_channel_enable = 0;
                mic_6_channel_enable = 0;

                printf("Enable mic:%s", optarg);
                int mic_number = atoi(optarg);
                while (mic_number) {
                    int number = mic_number % 10;
                    switch (number) {
                        case 1:
                            printf(" 1");
                            mic_1_channel_enable = 1;
                            break;
                        case 2:
                            printf(" 2");
                            mic_2_channel_enable = 1;
                            break;
                        case 3:
                            printf(" 3");
                            mic_3_channel_enable = 1;
                            break;
                        case 4:
                            printf(" 4");
                            mic_4_channel_enable = 1;
                            break;
                        case 5:
                            printf(" 5");
                            mic_5_channel_enable = 1;
                            break;
                        case 6:
                            printf(" 6");
                            mic_6_channel_enable = 1;
                            break;
                        default:
                            printf ("Input Error mic num\n");
                            return 0;
                    }
                    enable_mic_numbers++;
                    mic_number = mic_number / 10;
                }
                printf("\n");
                break;
            }
            case 'r':
            {
                ref_1_channel_enable = 0;
                ref_2_channel_enable = 0;

                printf("Enable ref:%s", optarg);
                int ref_number = atoi(optarg);
                ref_1_channel_enable = ref_number % 10;
                ref_2_channel_enable = ref_number / 10;
                printf(" %d %d\n", ref_1_channel_enable, ref_2_channel_enable);
                break;
            }
            case 'R':
                ref_1_channel_enable = 0;
                ref_2_channel_enable = 0;
                break;
            case 'p':
            {
                rx_1_channel_enable = 0;
                rx_2_channel_enable = 0;

                printf("Enable rx:%s", optarg);
                int rx_number = atoi(optarg);
                rx_1_channel_enable = rx_number % 10;
                rx_2_channel_enable = rx_number / 10;
                printf(" %d %d\n", rx_1_channel_enable, rx_2_channel_enable);
                break;
            }
            case 'P':
                rx_1_channel_enable = 0;
                rx_2_channel_enable = 0;
                break;
            case 'O':
                out_channel_enable = 0;
                break;
            case '?':
                if (isprint (optopt))
                    fprintf(stderr, "Unknown option `-%c'.\n", optopt);
                else
                    fprintf(stderr, "Unknown option character `\\x%x'.\n", optopt);
                return 1;
            default:
                abort();
        }
    }
    // Get Input file path
    if (optind < argc) {
        strncpy(option_input_path, argv[argc - 1], 1024);
    }

    // Open Device
    int vsp_fd = open(VSP_DEV_PATH, O_RDONLY);
    if (vsp_fd < 0) {
        fprintf(stderr, "Failed to open VSP device!\n");
        return vsp_fd;
    }

    // Get Context size
    VSP_IOC_INFO info;
    result = ioctl(vsp_fd, VSP_IOC_GET_INFO, &info);
    if (result) {
        fprintf(stderr, "Failed to get VSP device info!\n");
        return result;
    }

//    unsigned int channel_num = info.mic_num + info.ref_num + info.rx_num + (out_channel_enable ? info.out_num : 0);
    if (info.mic_num < enable_mic_numbers) return 0;
    unsigned int channel_num = info.mic_num;
    if (ref_channel_enable) {
        channel_num += info.ref_num;
    }
    if (rx_channel_enable) {
        channel_num += info.rx_num;
    }
    channel_num += info.out_num;
    unsigned int frame_size = info.frame_length * info.sample_rate / 1000;
    unsigned int channel_size = frame_size * info.frame_num;
    unsigned int buffer_size = channel_num * channel_size * sizeof(short);
    printf("channel_num: %d\n", channel_num);
    printf("frame_size: %d\n", frame_size);
    printf("channel_size: %d\n", channel_size);
    printf("buffer_size: %d\n", buffer_size);
    short *context_buffer = malloc(buffer_size);
    if (!context_buffer) {
        fprintf(stderr, "Failed to allocate %d bytes for context buffer!\n", buffer_size);
        return -1;
    }
    memset(context_buffer, 0, buffer_size);

    // Read Wav Header
    WAVE_HEADER wave_header;
    FILE *input_file = _ReadWaveHeader(option_input_path, &wave_header);
//	wave_header.wave_data_info.data_size = 1*1024*1024*1024;
    if (input_file == NULL) {
        fprintf(stderr, "Failed to open input file:%s!\n", option_input_path);
        return -1;
    }

    if (wave_header.wave_format.sample_rate != info.sample_rate) {
        fprintf(stderr, "Unsupport Sample Rate: %d!\n", wave_header.wave_format.sample_rate);
        return -1;
    }

    if (wave_header.wave_format.bits != SAMPLE_BITS) {
        fprintf(stderr, "Unsupport Sample Bit: %d!\n", wave_header.wave_format.bits);
        return -1;
    }

    int sample_num = wave_header.wave_data_info.data_size / (SAMPLE_BITS / 8) / wave_header.wave_format.channels;
    int context_num = sample_num / channel_size;
    int duration = context_num * channel_size * 1000 / wave_header.wave_format.sample_rate;

    printf("==========================================================\n");
    printf(" data_size %u,SAMPLE_BITS %d,channels %d\n",wave_header.wave_data_info.data_size, SAMPLE_BITS, wave_header.wave_format.channels);
    printf(" Message Version:               %x\n", info.msg_version);
    printf(" Kernel's IOC Version:          %x\n", info.ioc_version);
    printf(" Our IOC Version:               %x\n", VSP_IOC_VERSION);
    printf(" Sample Rate:                   %d (Hz)\n", info.sample_rate);
    printf(" MIC Channel Number:            %d (channels)\n", info.mic_num);
    printf(" REF Channel Number:            %d (channels)\n", info.ref_num);
    printf(" RX Channel Number:             %d (channels)\n", info.rx_num);
    printf(" OUT Channel Number:            %d (channels)\n", info.out_num);
    printf(" OUT Interlaced:                %d\n", info.out_interlaced);
    printf(" Audio Frame Length:            %d (ms)\n", info.frame_length);
    printf(" Audio Frame Num in Context:    %d (frames)\n", info.frame_num);
    printf(" Features Dimension:            %d (dims)\n", info.features_dim);
    printf(" Extra Buffer Size:             %d (bytes)\n", info.ext_buffer_size);
    printf(" LED Number:                    %d\n", info.led_num);
    printf("==========================================================\n");
    printf(" Input File Path:               %s\n", option_input_path);
    printf(" Channel Num:                   %d (channels)\n", wave_header.wave_format.channels);
    printf(" Context Num:                   %d (contexts)\n", context_num);
    printf(" Feed Duration:                 %d (ms)\n", duration);
    printf("==========================================================\n");

    // Switch to Test Mode
    VSP_IOC_MODE_TYPE work_mode = VSP_IOC_MODE_TEST;
    result = ioctl(vsp_fd, VSP_IOC_SWITCH_MODE, work_mode);
    if (result) {
        fprintf(stderr, "Failed to switch MCU to %d Mode!\n", work_mode);
        return -1;
    }

    // Prepare Context
    VSP_IOC_CONTEXT context;
    memset(&context, 0, sizeof(context));
#if JUST_FEED_OUTPUT
    for (int i = 0; i < info.mic_num; i++) {
        context.mic_buffer[i].addr = context_buffer + i * channel_size;
        context.mic_buffer[i].size = channel_size * sizeof(short);
    }
    for (int i = 0; i < info.ref_num; i++) {
        context.ref_buffer[i].addr = context_buffer + (info.mic_num + i) * channel_size;
        context.ref_buffer[i].size = channel_size * sizeof(short);
    }
    for (int i = 0; i < info.rx_num; i++) {
        context.rx_buffer[i].addr = context_buffer + (info.mic_num + info.ref_num + i) * channel_size;
        context.rx_buffer[i].size = channel_size * sizeof(short);
    }
#endif

    if (out_channel_enable) {
        context.out_buffer.addr = malloc(info.out_num * channel_size);
        if (!context.out_buffer.addr) {
            fprintf(stderr, "Failed to allocate %d bytes for context.out_buffer.addr!\n", info.out_num * channel_size);
            return -1;
        }
        context.out_buffer.size = info.out_num * channel_size * sizeof(short);
        memset(context.out_buffer.addr, 0, context.out_buffer.size);
    }
    // Start
    printf(" Start\n");
    struct timeval start_time;
    gettimeofday(&start_time, NULL);

    for (int i = 0; i < context_num; i++) {
        while(1) {
            struct timeval current_time;
            gettimeofday(&current_time, NULL);
            double actual_duration = (current_time.tv_sec - start_time.tv_sec) + (current_time.tv_usec - start_time.tv_usec) / 1000000.0;
            if (actual_duration > (i * info.frame_length * info.frame_num / 1000.0))
                break;
            else
                usleep(1000);
        }

        // Read a context data from file
        for (int j = 0; j < channel_size; j++) {
            // The channel num of wav file may not be same with vsp configuration
            // so read out data first!
            short samples[wave_header.wave_format.channels];
            if (fread(samples, sizeof(short), wave_header.wave_format.channels, input_file) != wave_header.wave_format.channels) {
#if JUST_FEED_OUTPUT
                fseek(input_file, 48, SEEK_SET);
                break;
#else
                fprintf(stderr, "Failed to read data @ context %d, sample %d!\n", i, j);
                close(vsp_fd);
                fclose(input_file);
                return -1;
#endif
            }

            for (int k = 0, m = 0; k < wave_header.wave_format.channels && m < channel_num; k++) {
                //printf ("m: %d\n", m);
                if (mic_1_channel_enable && (0 == k)) {
                    // printf("mic1 k:%d, %x\n", k, samples[k]);
                    *(context_buffer + channel_size * m + j) = samples[k];
                    m++;
                }
                else if (mic_2_channel_enable && (1 == k)) {
                    // printf("mic2 k:%d, %x\n", k, samples[k]);
                    *(context_buffer + channel_size * m + j) = samples[k];
                    m++;
                }
                else if (mic_3_channel_enable && (2 == k)) {
                    //printf("mic3 k:%d\n", k);
                    *(context_buffer + channel_size * m + j) = samples[k];
                    m++;
                }
                else if (mic_4_channel_enable && (3 == k)) {
                    //printf("mic4 k:%d\n", k);
                    *(context_buffer + channel_size * m + j) = samples[k];
                    m++;
                }
                else if (mic_5_channel_enable && (4 == k)) {
                    //printf("mic5 k:%d\n", k);
                    *(context_buffer + channel_size * m + j) = samples[k];
                    m++;
                }
                else if (mic_6_channel_enable && (5 == k)) {
                    //printf("mic6 k:%d\n", k);
                    *(context_buffer + channel_size * m + j) = samples[k];
                    m++;
                }
                else if (ref_1_channel_enable && (ref_1_channel_enable-1 == k)) {
                    //printf("ref1 k:%d\n", k);
                    *(context_buffer + channel_size * m + j) = samples[k];
                    m++;
                }
                else if (ref_2_channel_enable && (ref_2_channel_enable-1 == k)) {
                    //printf("ref2 k:%d\n", k);
                    *(context_buffer + channel_size * m + j) = samples[k];
                    m++;
                }
                else if (rx_1_channel_enable && (rx_1_channel_enable-1 == k)) {
                    //printf("rx1 k:%d\n", k);
                    *(context_buffer + channel_size * m + j) = samples[k];
                    m++;
                }
                else if (rx_2_channel_enable && (rx_2_channel_enable-1 == k)) {
                    //printf("rx2 k:%d\n", k);
                    *(context_buffer + channel_size * m + j) = samples[k];
                    m++;
                }
                /*else if (ref_channel_enable && m >= info.mic_num) {
                    printf ("m: %d\n", m);
                    *(context_buffer + channel_size * m + j) = 0;
                    m++;
                }*/
            }

        }

        if (out_channel_enable) {
            for (int i = 0; i < info.out_num; i++) {
                memcpy(context.out_buffer.addr + i * channel_size * sizeof(short),
                       context_buffer + (i) * channel_size,
                       channel_size * sizeof(short));
            }
        }

        // Send data to vsp
        do {
            result = ioctl(vsp_fd, VSP_IOC_PUT_CONTEXT, &context);
            if (result && option_return_on_error) {
                fprintf(stderr, "Failed to put context %d!\n", i);
                close(vsp_fd);
                fclose(input_file);
                return -1;
            }
            usleep(info.frame_length * info.frame_num * 1000);
        } while(result);

        printf(" % 8d / %d contexts were fed!\n", i, context_num);
    }

    // End
    struct timeval end_time;
    gettimeofday(&end_time, NULL);
    double planned_duration = duration / 1000.0f;
    double actual_duration = (end_time.tv_sec - start_time.tv_sec) + (end_time.tv_usec - start_time.tv_usec) / 1000000.0;
    printf("Planned Duration:   %f (seconds)\n", planned_duration);
    printf("Actual Duration:    %f (seconds)\n", actual_duration);
    printf("Clock Jitter:       %f %%\n", (actual_duration - planned_duration) * 100 / planned_duration);
    printf("Finished!\n");

    close(vsp_fd);
    fclose(input_file);

    return 0;
}
