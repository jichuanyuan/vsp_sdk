/* Voice Signal Preprocess
 * Copyright (C) 1991-2020 Nationalchip Co., Ltd
 * All Rights Reserved!
 *
 * command_test:
 *
 */
#include <ctype.h>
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
#include <vsp_command.h>

#define VSP_DEV_PATH "/dev/"VSP_DEVICE_NAME

#define ENABLE_ALSA 0

int option_mode = VSP_IOC_MODE_ACTIVE;
static const char *option_string = "m:vh?";

#if 0
static void print_uac_info(VSP_IOC_UAC_INFO *info)
{
    if (!info->uac_ctrl_info_valid)
        return ;

    printf("dir          : %s\n",   (info->uac_ctrl_dir == VSP_UAC_CTRL_DIR_DOWNSTREAM) ? "ds" : "us");

    switch (info->uac_ctrl_type) {
        case VSP_UAC_CTRL_TYPE_VOLUME:
            printf("type         : %s\n",   "volume");
            printf("value        : %d\n",   info->uac_ctrl_value.volume);
            break;
        case VSP_UAC_CTRL_TYPE_MUTE:
            printf("type         : %s\n",   "mute");
            printf("value        : %s\n",   info->uac_ctrl_value.enable ? "enable" : "disable");
            break;
        case VSP_UAC_CTRL_TYPE_AUTO_GAIN_CONTROL:
            printf("type         : %s\n",   "agc");
            printf("value        : %s\n",   info->uac_ctrl_value.enable ? "enable" : "disable");
            break;
        case VSP_UAC_CTRL_TYPE_BASS_BOOST:
            printf("type         : %s\n",   "bass boost");
            printf("value        : %s\n",   info->uac_ctrl_value.enable ? "enable" : "disable");
            break;
        default:
            printf("type         : %s\n",   "unknow");
            printf("value        : %s\n",   info->uac_ctrl_value.enable ? "enable" : "disable");
            break;
    }

    return ;
}
#endif

int main(int argc, char **argv)
{
    int result;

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
                } else if (strncmp(optarg, "bypass", 1) == 0) {
                    option_mode = VSP_IOC_MODE_BYPASS;
                } else if (strncmp(optarg, "test", 1) == 0) {
                    option_mode = VSP_IOC_MODE_TEST;
                } else {
                    printf("Unsupport VSP mode: %s\n", optarg);
                }
                break;
            case 'v':   /* Version */
                printf("command_test version: 1.0.0\n");
                return 0;
            case 'h':   /* Help */
                printf("command_test [-m <active|uac|bypass>] <output file>\n");
                return 0;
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
    printf(" CMD Number:                    %d\n", info.cmd_num);
    printf(" CMD Size:                      %d\n", info.cmd_size);
    printf(" CMD Data Size:                 %d (4KBytes)\n", info.cmd_data_size);
    printf("==========================================================\n");

    // Switch Mode to ACTIVE
    VSP_IOC_MODE_TYPE work_mode = option_mode;
    result = ioctl(fd, VSP_IOC_SWITCH_MODE, work_mode);
    if (result || work_mode != option_mode) {
        printf("Failed to switch to %d mode!\n", work_mode);
        return -1;
    }

    unsigned int cmd_data_size = 0;
    void *cmd_data_buffer = NULL;
    if (info.cmd_data_size) {
        cmd_data_size   = info.cmd_data_size * 4 * 1024;
        cmd_data_buffer = malloc(cmd_data_size);
        if (!cmd_data_buffer) {
            fprintf (stderr, "Failed to allocate %d bytes for cmd data buffer!\n", cmd_data_size);
            return -1;
        }
    }

    VSP_IOC_COMMAND command;
    memset(&command, 0, sizeof(command));

    if (info.cmd_data_size) {
        command.cmd_data.addr = cmd_data_buffer;
        command.cmd_data.size = cmd_data_size;
        printf("command data    = 0x%x\n", *((unsigned int*)(command.cmd_data.addr)));
    }

    FILE* output_file = NULL;
    char *output_file_path = "./test.wav";
    output_file = fopen(output_file_path, "wb");
    if (output_file == NULL) {
        fprintf (stderr, "Failed to create features file:%s!\n", output_file_path);
        return -1;
    }

    while (1) {
        memset(command.cmd_data.addr, 0, command.cmd_data.size);
        do {
            result = ioctl(fd, VSP_IOC_GET_MCU_COMMAND, &command);
            if (result) {
                printf("Failed to Get Command! %d\n", result);
                usleep(10000);
            }
        }while (result);

        if (command.cmd_id == VCI_I2C_DATA) { // just a demo to show how to get I2C data from muc
            printf("command id      = %d\n", command.cmd_id);
            printf("index           = %d\n", command.cmd_index);
            if (info.cmd_data_size) {
                for (int i = 0; i < 12; i++) {
                    printf("0x%x,", *((unsigned char *)command.cmd_data.addr + i));
                }
                printf("\n");
            }
            continue;
        }

#if 1

        if (command.cmd_id == VCI_UAC_INFO) { // just a demo ,save tmp_buffer data to test.wav

            static unsigned int read_handle = 0;
            static unsigned int read_cycle_num = 0;

            VSP_IOC_UAC_INFO *ttt = NULL;
            ttt  = (VSP_IOC_UAC_INFO *)(command.cmd_data.addr);
//            print_uac_info(ttt);
            VSP_IOC_UAC_INFO tmp_buf_info;
            memcpy(&tmp_buf_info, ttt, sizeof(VSP_IOC_UAC_INFO));
            static int32_t uacPlayFrameCnt = 0;

            if (read_cycle_num == tmp_buf_info.cycle_num){
                tmp_buf_info.read_offset =  read_handle;
                tmp_buf_info.read_size = tmp_buf_info.write_offset - read_handle;

                tmp_buf_info.data.addr = malloc(tmp_buf_info.read_size);
                if (tmp_buf_info.data.addr == NULL) {
                    printf("#############################malloc error\n");
                    continue;
                }
                tmp_buf_info.data.size = tmp_buf_info.read_size;

                {
                    if (uacPlayFrameCnt%100 == 0)
                        printf("uacPlayFrameCnt:%d len:%d\n", uacPlayFrameCnt, tmp_buf_info.read_size);
                    uacPlayFrameCnt++;
                }

                ///printf("read:%d write:%d size:%d\n", tmp_buf_info.read_offset, tmp_buf_info.write_offset, tmp_buf_info.read_size);

                result = ioctl(fd, VSP_IOC_READ_TMP_BUFFER, &tmp_buf_info);
                if (result) {
                    //printf("Failed to READ TMP_BUFFER!\n");
                    free(tmp_buf_info.data.addr);
                    continue;
                }

#if ENABLE_ALSA
                audoOut_putData(tmp_buf_info.data.addr, tmp_buf_info.data.size);
#endif
                read_handle = tmp_buf_info.write_offset;
                read_cycle_num = tmp_buf_info.cycle_num;


                fwrite(tmp_buf_info.data.addr, tmp_buf_info.data.size, 1, output_file);
                free(tmp_buf_info.data.addr);

            } else if (read_cycle_num < tmp_buf_info.cycle_num) {
                if (read_handle > tmp_buf_info.write_offset) {
                    tmp_buf_info.read_offset =  read_handle;
                    tmp_buf_info.read_size = tmp_buf_info.total_size - read_handle;

                    tmp_buf_info.data.addr = malloc(tmp_buf_info.read_size);
                    if (tmp_buf_info.data.addr == NULL) {
                        printf("####################################malloc error\n");
                        continue;
                    }
                    tmp_buf_info.data.size = tmp_buf_info.read_size;

                    //printf("###2###read:%d write:%d size:%d\n", tmp_buf_info.read_offset, tmp_buf_info.write_offset, tmp_buf_info.read_size);

                    result = ioctl(fd, VSP_IOC_READ_TMP_BUFFER, &tmp_buf_info);
                    if (result) {
                        //printf("Failed to READ TMP_BUFFER!\n");
                        free(tmp_buf_info.data.addr);
                        continue;
                    }

#if ENABLE_ALSA
                    audoOut_putData(tmp_buf_info.data.addr, tmp_buf_info.data.size);
#endif
                    read_handle = 0;
                    read_cycle_num = tmp_buf_info.cycle_num;

                    fwrite(tmp_buf_info.data.addr, tmp_buf_info.data.size, 1, output_file);
                    free(tmp_buf_info.data.addr);

                    tmp_buf_info.read_offset =  read_handle;
                    tmp_buf_info.read_size = tmp_buf_info.write_offset;

                    tmp_buf_info.data.addr = malloc(tmp_buf_info.read_size);
                    if (tmp_buf_info.data.addr == NULL) {
                        printf("##################################malloc error\n");
                        continue;
                    }
                    tmp_buf_info.data.size = tmp_buf_info.read_size;
                    //printf("###3###read:%d write:%d size:%d\n", tmp_buf_info.read_offset, tmp_buf_info.write_offset, tmp_buf_info.read_size);
                    result = ioctl(fd, VSP_IOC_READ_TMP_BUFFER, &tmp_buf_info);
                    if (result) {
                        //printf("Failed to READ TMP_BUFFER!\n");
                        free(tmp_buf_info.data.addr);
                        continue;
                    }

#if ENABLE_ALSA
                    audoOut_putData(tmp_buf_info.data.addr, tmp_buf_info.data.size);
#endif
                    read_handle = tmp_buf_info.write_offset;
                    read_cycle_num = tmp_buf_info.cycle_num;

                    fwrite(tmp_buf_info.data.addr, tmp_buf_info.data.size, 1, output_file);
                    free(tmp_buf_info.data.addr);

                } else if(read_handle <= tmp_buf_info.write_offset) {

                    tmp_buf_info.read_offset =  read_handle;
                    tmp_buf_info.read_size = tmp_buf_info.write_offset;

                    tmp_buf_info.data.addr = malloc(tmp_buf_info.read_size);
                    if (tmp_buf_info.data.addr == NULL) {
                        printf("#####################################malloc error\n");
                        continue;
                    }
                    tmp_buf_info.data.size = tmp_buf_info.read_size;
                    //printf("###4###read:%d write:%d size:%d\n", tmp_buf_info.read_offset, tmp_buf_info.write_offset, tmp_buf_info.read_size);
                    result = ioctl(fd, VSP_IOC_READ_TMP_BUFFER, &tmp_buf_info);
                    if (result) {
                        //printf("Failed to READ TMP_BUFFER!\n");
                        free(tmp_buf_info.data.addr);
                        continue;
                    }

#if ENABLE_ALSA
                    audoOut_putData(tmp_buf_info.data.addr, tmp_buf_info.data.size);
#endif
                    read_handle = tmp_buf_info.write_offset;
                    read_cycle_num = tmp_buf_info.cycle_num;

                    fwrite(tmp_buf_info.data.addr, tmp_buf_info.data.size, 1, output_file);
                    free(tmp_buf_info.data.addr);

                }
            }
        }

#endif

    }

    return 0;
}

