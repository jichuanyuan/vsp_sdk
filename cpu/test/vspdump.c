/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * All Rights Reserved!
 *
 * vspdump.c: Dump all audio data(mic, ref, out) to a single wav file.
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

// http://soundfile.sapp.org/doc/WaveFormat/

#define SAMPLE_BITS 16

static FILE* _WriteWaveHeader(const char *path,
                              unsigned int channel_num,
                              unsigned int sample_rate,
                              unsigned int sample_num)
{
    FILE* file = fopen(path, "wb");
    if (file == NULL)
        return NULL;
    
    RIFF_HEADER     riff_header;
    WAVE_FORMAT     wave_format;
    WAVE_DATA_INFO  wave_data_info;
    
    riff_header.riff_id     = 0x46464952ul;
    riff_header.riff_size   = (sample_num * channel_num * SAMPLE_BITS / 8 + sizeof(wave_format) + 8);
    riff_header.riff_format = 0x45564157ul;
    
    wave_format.format_id   = 0x20746D66ul;
    wave_format.format_size = sizeof(wave_format) - 8;
    wave_format.format_tag  = 1;
    wave_format.channels    = channel_num;
    wave_format.sample_rate = sample_rate;
    wave_format.bytes_rate  = sample_rate * channel_num * SAMPLE_BITS / 8;
    wave_format.block_align = channel_num * SAMPLE_BITS / 8;
    wave_format.bits        = SAMPLE_BITS;
    
    wave_data_info.data_tag = 0x61746164ul;
    wave_data_info.data_size= sample_num * channel_num * SAMPLE_BITS / 8;
    
    fwrite(&riff_header, sizeof(riff_header), 1, file);
    fwrite(&wave_format, sizeof(wave_format), 1, file);
    fwrite(&wave_data_info, sizeof(wave_data_info), 1, file);
    
    return file;
}

//=================================================================================================

// Default options
int option_duration = 10000;    // 10 seconds
int option_mode = -1;
char option_output_path[1024] = "output.wav";
int option_return_on_error = 0;
int option_silence = 0;

//-------------------------------------------------------------------------------------------------

static const char *option_string = "d:m:svh?";

int main(int argc, char **argv)
{
    int result;
    
    // Get option value from command line
    int opt;
    while((opt = getopt(argc, argv, option_string)) != -1)
    {
        switch(opt)
        {
            case 'd':   /* Duration */
                option_duration = atoi(optarg) * 1000;
                break;
            case 's':
                option_silence = 1;
                break;
            case 'm':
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
            case 'v':   /* Version */
                printf("vspdump version: 1.0.0\n");
                return 0;
            case 'h':   /* Help */
                printf("vspdump [-d <duration>][-m <active|uac|bypass>][-s] <output file>\n");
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
    // Get Output file path
    if (optind < argc) {
        strncpy(option_output_path, argv[optind], 1024);
    }
    
    // Open Device
    int vsp_fd = open(VSP_DEV_PATH, O_RDONLY);
    if (vsp_fd < 0) {
        printf("Failed to open VSP device!\n");
        return vsp_fd;
    }
    
    // Get Context size
    VSP_IOC_INFO info;
    result = ioctl(vsp_fd, VSP_IOC_GET_INFO, &info);
    if (result) {
        printf("Failed to get VSP device info!\n");
        return result;
    }
    
    unsigned int channel_num = info.mic_num + info.ref_num + info.out_num;
    unsigned int frame_size = info.frame_length * info.sample_rate / 1000;
    unsigned int channel_size = frame_size * info.frame_num;
    unsigned int buffer_size = channel_num * channel_size * sizeof(short);
    short *context_buffer = malloc(buffer_size);
    if (!context_buffer) {
        fprintf (stderr, "Failed to allocate %d bytes for context buffer!\n", buffer_size);
        return -1;
    }
    unsigned int frame_num = (option_duration + info.frame_length - 1) / info.frame_length;
    unsigned int context_num = (frame_num + info.frame_num - 1) / info.frame_num;
    
    unsigned int data_size = buffer_size * context_num;
    unsigned int header_size = sizeof(RIFF_HEADER) + sizeof(WAVE_FORMAT) + sizeof(WAVE_DATA_INFO);
    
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
    printf(" Output File Path:              %s\n", option_output_path);
    printf(" Channel Num                    %d (channels)\n", channel_num);
    printf(" Save Duration:                 %d (ms)\n", context_num * info.frame_num * info.frame_length);
    printf(" Context Num:                   %d\n", context_num);
    printf(" File Size:                     %d (bytes)\n", data_size + header_size);
    printf("==========================================================\n");
    
    FILE *output_file = _WriteWaveHeader(option_output_path, channel_num, info.sample_rate, channel_size * context_num);
    if (output_file == NULL) {
        fprintf (stderr, "Failed to create output file:%s!\n", option_output_path);
        return -1;
    }
    
    // Switch Mode
    if (option_mode >= 0) {
        VSP_IOC_MODE_TYPE work_mode = option_mode;
        result = ioctl(vsp_fd, VSP_IOC_SWITCH_MODE, work_mode);
        if (result) {
            printf("Failed to switch MCU to Mode:%d! MCU is at Mode:%d\n", option_mode, work_mode);
            return -1;
        }
    }
    
    // Prepare Context
    VSP_IOC_CONTEXT context;
    memset(&context, 0, sizeof(context));
    for (int i = 0; i < info.mic_num; i++) {
        context.mic_buffer[i].addr = context_buffer + i * channel_size;
        context.mic_buffer[i].size = channel_size * sizeof(short);
    }
    for (int i = 0; i < info.ref_num; i++) {
        context.ref_buffer[i].addr = context_buffer + (info.mic_num + i) * channel_size;
        context.ref_buffer[i].size = channel_size * sizeof(short);
    }
    context.out_buffer.addr = context_buffer + (info.mic_num + info.ref_num) * channel_size;
    context.out_buffer.size = info.out_num * channel_size * sizeof(short);

    // Start
    printf(" Start\n");
    struct timeval start_time;
    gettimeofday(&start_time, NULL);
    
    int dumped_count = 0;
    for (int i = 0; i < context_num; i++) {

        do {
            result = ioctl(vsp_fd, VSP_IOC_GET_CONTEXT, &context);
            if (result) {
                if (option_return_on_error) {
                    fprintf(stderr, "Failed to get context %d!\n", i);
                    close(vsp_fd);
                    fclose(output_file);
                    return -1;
                }
                usleep(10000);
            }
        } while(result);


        //printf("Context ID: %d | VAD: %d | KWS: %d\n", context.ctx_index, context.vad, context.kws);
        dumped_count++;
        for (int j = 0; j < channel_size; j++) {
            // Microphone
            for (int k = 0; k < info.mic_num; k++)
                fwrite(context.mic_buffer[k].addr + j * sizeof(short), sizeof(short), 1, output_file);
            // Reference
            for (int k = 0; k < info.ref_num; k++)
                fwrite(context.ref_buffer[k].addr + j * sizeof(short), sizeof(short), 1, output_file);
            // Output
            if (info.out_interlaced) {
                fwrite(context.out_buffer.addr + info.out_num * j * sizeof(short), sizeof(short) * info.out_num, 1, output_file);
            }
            else {
                for (int k = 0; k < info.out_num; k++) {
                    fwrite(context.out_buffer.addr + (channel_size * k + j) * sizeof(short), sizeof(short), 1, output_file);
                }
            }

        }

        if ((i + 1) % 10 == 0 && !option_silence) {
            printf(" % 8d / %d contexts were dumped!\n", dumped_count, context_num);
        }
    }

    // End
    struct timeval end_time;
    gettimeofday(&end_time, NULL);
    printf(" % 8d / %d contexts were dumped!\n", dumped_count, context_num);

    double planned_time = context_num * info.frame_num * info.frame_length / 1000.0;
    double actual_time = (end_time.tv_sec - start_time.tv_sec) + (end_time.tv_usec - start_time.tv_usec) / 1000000.0;
    printf("Planned Duration:   %f (seconds)\n", planned_time);
    printf("Actual Duration:    %f (seconds)\n", actual_time);
    printf("Clock Jitter:       %f %%\n", (actual_time - planned_time) * 100 / planned_time);
    printf("Finished!\n");

    close(vsp_fd);
    fclose(output_file);
    
    return 0;
}
