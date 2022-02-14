/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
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
                              unsigned long long sample_num)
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

    unsigned long long data_size = sample_num / 8 * channel_num * SAMPLE_BITS;
    if (data_size > 0xffffffff) {
        printf ("Recording data size(%lld Bytes) is too big than 4g\n", data_size);
        return NULL;
    }

    wave_data_info.data_size= data_size;
    
    fwrite(&riff_header, sizeof(riff_header), 1, file);
    fwrite(&wave_format, sizeof(wave_format), 1, file);
    fwrite(&wave_data_info, sizeof(wave_data_info), 1, file);
    
    return file;
}

//=================================================================================================

#define DEFAULT_PATH    "output"
#define WAVE_SUFFIX     ".wav"
#define FEAT_SUFFIX     ".vft"
#define EXTB_SUFFIX     ".ext"

#ifndef MAX_PATH
#define MAX_PATH 1024
#endif

// Default options
char option_output_wave_path[MAX_PATH]  = DEFAULT_PATH WAVE_SUFFIX;
char option_output_feat_path[MAX_PATH]  = DEFAULT_PATH FEAT_SUFFIX;
char option_output_extb_path[MAX_PATH]  = DEFAULT_PATH EXTB_SUFFIX;
int option_duration                     = 10000;    // 10 seconds
int option_mode                         = -1;

unsigned int features_enable    = 0;
unsigned int extra_enable       = 0;
unsigned int vad_kws_enable     = 0;
unsigned int mic_channel_enable = 1;
unsigned int ref_channel_enable = 1;
unsigned int spk_channel_enable = 0;
unsigned int out_channel_enable = 1;
int option_return_on_error      = 0;
int option_silence              = 0;

//-------------------------------------------------------------------------------------------------

static const char *option_string = "d:m:sefipMROvh?";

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
            case 's':
                option_silence = 1;
                break;
            case 'e':
                extra_enable = 1;
                break;
            case 'f':
                features_enable = 1;
                break;
            case 'i':
                vad_kws_enable = 1;
                break;
            case 'p':
                spk_channel_enable = 1;
                break;
            case 'M':
                mic_channel_enable = 0;
                break;
            case 'R':
                ref_channel_enable = 0;
                break;
            case 'O':
                out_channel_enable = 0;
                break;
            case 'v':   /* Version */
                printf("vspdump version: %X\n", VSP_IOC_VERSION);
                return 0;
            case 'h':   /* Help */
                printf("vspdump [-d <duration>][-m <active|uac|bypass>][-s][-e][-f][-i][-M][-R][-O] <output file>\n"
                       "Notes:\n"
                       "    -d <duration>          : Set dump duration(default: 10s)\n"
                       "    -m <active|uac|bypass> : Set work mode(default: keep current work mode)\n"
                       "    -s                     : Disable print info\n"
                       "    -e                     : Enable dumping EXTRA buffer\n"
                       "    -f                     : Enable dumping FEATURE buffer\n"
                       "    -i                     : Enable dumping VAD and KWS as a channel\n"
                       "    -p                     : Enable dumping SPK channel\n"
                       "    -M                     : Disable dumping MIC channels\n"
                       "    -R                     : Disable dumping REF channels\n"
                       "    -O                     : Disable dumping OUT channels\n");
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
        // Remove suffix if it exists
        char *opt_str = strndup(argv[optind], MAX_PATH);
        if (opt_str == NULL){
            fprintf (stderr, "Error at %s:%d!\n", __FILE__, __LINE__);
            return -1;
        }
        char *suffix_str = strrchr(opt_str, '.');
        if (suffix_str && (strcmp(suffix_str, WAVE_SUFFIX) == 0 ||
                           strcmp(suffix_str, FEAT_SUFFIX) == 0 ||
                           strcmp(suffix_str, EXTB_SUFFIX) == 0))
            *suffix_str = '\0';

        snprintf(option_output_wave_path, MAX_PATH, "%s"WAVE_SUFFIX, opt_str);
        snprintf(option_output_feat_path, MAX_PATH, "%s"FEAT_SUFFIX, opt_str);
        snprintf(option_output_extb_path, MAX_PATH, "%s"EXTB_SUFFIX, opt_str);


        free(opt_str);
    }
    
    // Open Device
    int vsp_fd = open(VSP_DEV_PATH, O_RDONLY);
    if (vsp_fd < 0) {
        fprintf (stderr, "Failed to open VSP device!\n");
        return vsp_fd;
    }
    
    // Get Context size
    VSP_IOC_INFO info;
    result = ioctl(vsp_fd, VSP_IOC_GET_INFO, &info);
    if (result) {
        fprintf (stderr, "Failed to get VSP device info!\n");
        return result;
    }

    // Check Parameters
    if (info.features_dim == 0)
        features_enable = 0;
    if (info.ext_buffer_size == 0)
        extra_enable = 0;
    if (info.out_num == 0)
        out_channel_enable = 0;

    unsigned int channel_num = 0;
    if (mic_channel_enable) {
        channel_num += info.mic_num;
    }
    if (ref_channel_enable) {
        channel_num += info.ref_num;
    }
    if (spk_channel_enable) {
        channel_num += info.spk_num;
    }
    if (out_channel_enable) {
        channel_num += info.out_num;
    }
    if (vad_kws_enable) {
        channel_num += 2;
    }

    unsigned int frame_size = info.frame_length * info.sample_rate / 1000;
    unsigned int channel_size = frame_size * info.frame_num;
    unsigned int buffer_size = channel_num * channel_size * sizeof(short);
    short *context_buffer = malloc(buffer_size);
    if (!context_buffer) {
        fprintf (stderr, "Failed to allocate %d bytes for context buffer!\n", buffer_size);
        return -1;
    }

    unsigned int features_size = 0;
    float *features_buffer = NULL;
    if (features_enable) {
        features_size = info.features_dim * info.frame_num * sizeof(float);
        features_buffer = (float *)malloc(features_size);
        if (!features_buffer) {
            fprintf (stderr, "Failed to allocate %d bytes for features buffer!\n", features_size);
            return -1;
        }
    }

    unsigned int extra_size = 0;
    void *extra_buffer = NULL;
    if (extra_enable) {
        extra_size = info.ext_buffer_size;
        extra_buffer = malloc(extra_size);
        if (!extra_buffer) {
            fprintf (stderr, "Failed to allocate %d bytes for extra buffer!\n", extra_size);
            return -1;
        }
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
    printf(" SPK Channel Number:            %d (channels)\n", info.spk_num);
    printf(" OUT Channel Number:            %d (channels)\n", info.out_num);
    printf(" OUT Interlaced:                %d\n", info.out_interlaced);
    printf(" Audio Frame Length:            %d (ms)\n", info.frame_length);
    printf(" Audio Frame Num in Context:    %d (frames)\n", info.frame_num);
    printf(" Features Dimension:            %d (dims)\n", info.features_dim);
    printf(" Extra Buffer Size:             %d (bytes)\n", info.ext_buffer_size);
    printf(" LED Number:                    %d\n", info.led_num);
    printf("==========================================================\n");
    printf(" Wav File Path:                 %s\n", option_output_wave_path);
    printf(" Channel Num                    %d (channels)\n", channel_num);
    printf(" Save Duration:                 %d (ms)\n", context_num * info.frame_num * info.frame_length);
    printf(" Context Num:                   %d\n", context_num);
    printf(" File Size:                     %d (bytes)\n", data_size + header_size);
    if (features_enable) {
        printf("----------------------------------------------------------\n");
        printf(" Features File Path:            %s\n", option_output_feat_path);
        printf(" Features File Size:            %d (bytes)\n", features_size * context_num);
    }
    if (extra_enable) {
        printf("----------------------------------------------------------\n");
        printf(" Extra File Path:               %s\n", option_output_extb_path);
        printf(" Extra File Size:               %d (bytes)\n", extra_size * context_num);
    }
    printf("==========================================================\n");

    FILE *output_file = NULL;
    if (mic_channel_enable || ref_channel_enable || spk_channel_enable || out_channel_enable || vad_kws_enable) {
        output_file = _WriteWaveHeader(option_output_wave_path, channel_num, info.sample_rate, (unsigned long long)channel_size * context_num);
        if (output_file == NULL) {
            fprintf (stderr, "Failed to create output file:%s!\n", option_output_wave_path);
            return -1;
        }
    }

    FILE* features_file = NULL;
    if (features_enable) {
        features_file = fopen(option_output_feat_path, "wb");
        if (features_file == NULL) {
            fprintf (stderr, "Failed to create features file:%s!\n", option_output_feat_path);
            return -1;
        }
    }

    FILE* extra_file = NULL;
    if (extra_enable) {
        extra_file = fopen(option_output_extb_path, "wb");
        if (extra_file == NULL) {
            fprintf (stderr, "Failed to create features file:%s!\n", option_output_extb_path);
            return -1;
        }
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
    if (mic_channel_enable) {
        for (int i = 0; i < info.mic_num; i++) {
            context.mic_buffer[i].addr = context_buffer + i * channel_size;
            context.mic_buffer[i].size = channel_size * sizeof(short);
        }
    }
    if (ref_channel_enable) {
        for (int i = 0; i < info.ref_num; i++) {
            context.ref_buffer[i].addr = context_buffer + ((mic_channel_enable ? info.mic_num : 0) + i) * channel_size;
            context.ref_buffer[i].size = channel_size * sizeof(short);
        }
    }
    if (spk_channel_enable) {
        for (int i = 0; i < info.spk_num; i++) {
            context.spk_buffer[i].addr = context_buffer + \
                                         ((mic_channel_enable ? info.mic_num : 0) + (ref_channel_enable ? info.ref_num : 0) + i) * channel_size;
            context.spk_buffer[i].size = channel_size * sizeof(short);
        }
    }
    if (out_channel_enable) {
        context.out_buffer.addr = context_buffer + \
                                    ((mic_channel_enable ? info.mic_num : 0) + (ref_channel_enable ? info.ref_num : 0) + (spk_channel_enable ? info.spk_num : 0)) * channel_size;
        context.out_buffer.size = info.out_num * channel_size * sizeof(short);
    }
    if (features_enable) {
        context.features.addr = features_buffer;
        context.features.size = features_size;
    }
    if (extra_enable) {
        context.ext_buffer.addr = extra_buffer;
        context.ext_buffer.size = extra_size;
    }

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

        unsigned short vad = context.vad ? 16384 : 0;
        unsigned short kws = context.kws * 128;

        //printf("Context ID: %d | VAD: %d | KWS: %d | DOA: %d\n", context.ctx_index, context.vad, context.kws, context.direction);
        dumped_count++;
        for (int j = 0; j < channel_size; j++) {
            // Microphone
            if (mic_channel_enable) {
                for (int k = 0; k < info.mic_num; k++)
                    fwrite(context.mic_buffer[k].addr + j * sizeof(short), sizeof(short), 1, output_file);
            }
            // Reference
            if (ref_channel_enable) {
                for (int k = 0; k < info.ref_num; k++)
                    fwrite(context.ref_buffer[k].addr + j * sizeof(short), sizeof(short), 1, output_file);
            }
            // Speak
            if (spk_channel_enable) {
                for (int k = 0; k < info.spk_num; k++)
                    fwrite(context.spk_buffer[k].addr + j * sizeof(short), sizeof(short), 1, output_file);
            }
            // Output
            if (out_channel_enable) {
                if (info.out_interlaced) {
                    fwrite(context.out_buffer.addr + info.out_num * j * sizeof(short), sizeof(short) * info.out_num, 1, output_file);
                }
                else {
                    for (int k = 0; k < info.out_num; k++) {
                        fwrite(context.out_buffer.addr + (channel_size * k + j) * sizeof(short), sizeof(short), 1, output_file);
                    }
                }
            }

            if (vad_kws_enable) {
                fwrite(&vad, sizeof(short), 1, output_file);
                fwrite(&kws, sizeof(short), 1, output_file);
            }
        }

        if (features_enable) {
            fwrite(features_buffer, features_size, 1, features_file);
        }

        if (extra_enable) {
            fwrite(extra_buffer, extra_size, 1, extra_file);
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
