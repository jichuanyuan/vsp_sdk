#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <termios.h>
#include <sys/types.h>
#include <stdlib.h>
#include <signal.h>
#include <stdbool.h> 
#include <fcntl.h>
#include <time.h>
#include <unistd.h>
#include <sys/resource.h>
#include<pthread.h>

#include "port.h"
#include "message.h"
#include "include/opus.h"
#include "jianggegushi.h"

#include "state1.h"
#include "state2.h"

#define WAV_STREAM_SIZE  4096*1024

static unsigned char recv_buf[2048];
static unsigned int wavIndex = 0;
FILE *output_file = NULL;
char *output_file_path = NULL;
time_t timep; 
static unsigned char *wav_stream;
static unsigned int context_num = 0;
static int wav_len = 0;

typedef enum {
    AUDIO_OUT_SAMPLE_RATE_48000 = 0x00,
    AUDIO_OUT_SAMPLE_RATE_44100 = 0x01,
    AUDIO_OUT_SAMPLE_RATE_32000 = 0x02,
    AUDIO_OUT_SAMPLE_RATE_24000 = 0x03,
    AUDIO_OUT_SAMPLE_RATE_22050 = 0x04,
    AUDIO_OUT_SAMPLE_RATE_16000 = 0x05,
    AUDIO_OUT_SAMPLE_RATE_11025 = 0x06,
    AUDIO_OUT_SAMPLE_RATE_8000  = 0x07,
} AUDIO_OUT_SAMPLE_RATE;

typedef enum {
    AUDIO_OUT_CHANNEL_MONO      = 0x00,
    AUDIO_OUT_CHANNEL_STEREO    = 0x01,
} AUDIO_OUT_CHANNEL_TYPE;

typedef struct {
    AUDIO_OUT_SAMPLE_RATE   sample_rate;    // range : 0x01 - 0x07 : 48000 44100 32000 24000 22050 16000 11025 8000
    unsigned int            volume;         // default 128: 0dB
    unsigned int            channel_type;   // 1:STEREO and 0:MONO ,support MONO only for now
    unsigned int            sample_bit;     // support 16:16bit for now
} UART_VOICE_PLAY_CONFIG;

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

#define MSG_TYPEBITS 8
#define MSG_NRBITS   8

#define MSG_NRMASK   ((1 << MSG_NRBITS)-1)
#define MSG_TYPEMASK ((1 << MSG_TYPEBITS)-1)

#define MSG_NRSHIFT  0
#define MSG_TYPESHIFT (MSG_NRSHIFT +  MSG_NRBITS)

#define NEW_MSG(type, nr) \
    (((type) << MSG_TYPESHIFT) | \
     ((nr)   << MSG_NRSHIFT))
     
typedef enum {
    MSG_NTF_AUDIO_CODE_FORMAT = NEW_MSG(MSG_TYPE_NTF, 0x06),
    MSG_NTF_PCM_START         = NEW_MSG(MSG_TYPE_NTF, 0x81),    // This used for uart player by PCM.
    MSG_NTF_PCM_DATA          = NEW_MSG(MSG_TYPE_NTF, 0x82),
    MSG_NTF_PCM_DONE          = NEW_MSG(MSG_TYPE_NTF, 0x83),
    MSG_NTF_PCM_READY         = NEW_MSG(MSG_TYPE_NTF, 0x84),
} SIMULATOR_UART_MSG_ID;

#define SAMPLE_BITS 16
//=========================================================================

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

static char *_MakeStrName(void)
{
	time(&timep);
	char *str = ctime(&timep);
	char *p = str;
	for(; *p != '\0'; p++) {
		if (*p==' ') {
		 	*p = '_';
		} 
	}
	*(p-1) = 0;

	char *str_name = (char *)malloc(strlen("output/.wav")+strlen(str)+5);
	memset(str_name, 0, sizeof(str_name));
	sprintf(str_name, "output/%s.wav", str);
    return str_name;
}

extern int aiwifi_test(char* path);

static OpusDecoder* m_pDec = NULL;
#define SAMPLE_RATE_WB 16000
#define WB_FRAME_SIZE 320

static void sw_decoed_opus_pcm(const unsigned char * opus,int len)
{
    int pcmLen = 0;
    short pcm[1024] = {0};
    if(m_pDec != NULL){
        pcmLen = opus_decode(m_pDec, (const unsigned char *)opus, len, pcm, WB_FRAME_SIZE, 0);
    }
    //printf("pcmLen=%d\n",pcmLen);

    if(pcmLen > 0)
    {
        fwrite(pcm, sizeof(short), pcmLen, output_file);
    }
}

#define SIZE_LEN 1024*16
unsigned char wav_data_temp[SIZE_LEN];
int _UartGetPacket(void)
{
    MESSAGE request;

    request.body = (unsigned char *)recv_buf;

    if (MessageReceive(&request) < 0)
        return 0;

    if(request.cmd > 0x03A0)
    {
        printf("offline cmd %04x\n", request.cmd);
    }
        
#if 1
    switch(request.cmd) {
        case 0x03A0:
                printf("wake up\n");
                output_file_path = _MakeStrName();
                output_file = _WriteWaveHeader(output_file_path, 1, 16000, 64 * 1024);
                break;
    	case 0x0385:
                printf("vad start\n");
                break;
    	case 0x0386:
                printf("vad stop\n");
                break;
    	case 0x0381:
    		break;
    	case 0x0382:
                  if(output_file)
                  {
                      int len = request.bodylen;
                      //printf("len = %d\n", len);
                      if(len == 120) // opus
                      {
                          while(len >= 40)
                          {
                              sw_decoed_opus_pcm(request.body + (request.bodylen - len) , 40);
                              len = len - 40;
                          }
                     }
                     else // pcm
                     {
                         fwrite(request.body, 1, len, output_file);
                     }
                  }
    		break;
    	case 0x0383:
                  printf("get pcm end\n");
                  if(output_file)
                  {
                      fclose(output_file);
                      output_file = NULL;
                  }
            
    		aiwifi_test(output_file_path);
    		break;
        case 0x0384:
                 {
                     int i = 0;
                     int size_len = 0;
                     
                     if(wav_len >= jianggegushi_pcm_len)
                     {
                         wav_len = 0;

                         MESSAGE send_msg;
                         memset(&send_msg, 0, sizeof(MESSAGE));
                         send_msg.cmd = MSG_NTF_PCM_DONE;
                         send_msg.flags = 0;
                         send_msg.body =NULL;
                         send_msg.bodylen = 0;
                         MessageSend(&send_msg);
                         
                         break;
                     }

                     size_len = SIZE_LEN;
                     
                     if(wav_len + SIZE_LEN > jianggegushi_pcm_len)
                     {
                         size_len = jianggegushi_pcm_len - wav_len;
                     }
                     
                     MESSAGE send_msg;
                     memset(&send_msg, 0, sizeof(MESSAGE));
                     send_msg.cmd = MSG_NTF_PCM_DATA;
                     send_msg.flags = 0;
                     send_msg.body = jianggegushi_pcm + wav_len;
                     send_msg.bodylen = size_len;
                     wav_len += SIZE_LEN;
                     MessageSend(&send_msg);
                        
                     break;
                 }
    }
#endif

#if 0
    printf("request.cmd   = %04X\n", request.cmd);
    printf("request.seq   = %X\n", request.seq);
    printf("request.flags = %X\n", request.flags);
    printf("request.bodylen = %d\n", request.bodylen);
    printf("\n");
    for(int i=0; i<request.bodylen; i++)
        printf("%02x ", recv_buf[i]);
    printf("\n");
#endif

    return 0;
}

static int sw_opus_init(void)
{
    int errorNum = 0;
    m_pDec = opus_decoder_create(SAMPLE_RATE_WB, 1, &errorNum);
    if (errorNum != OPUS_OK) {
        printf("opus init error\n");
        m_pDec = NULL;
        return -1;
    }
    printf("opus init ok\n");
    return 0;
}

void *thread_function(void *arg)
{
    pthread_detach(pthread_self());
    
    while(1)
    {
    	_UartGetPacket();
    }
}

static int uart_wait_strings(const char *str, int timeout_ms)
{
    int i;
    int stringlen = strlen(str);
    uint64_t start_time, current_time, remain_time;
    char ch;

    start_time = get_time_ms();
    current_time = start_time;
    while (current_time < start_time + timeout_ms) {
        remain_time = start_time + timeout_ms - current_time;
        for (i = 0; i < stringlen; i++) {
            if (uart_read_nonblock(&ch, remain_time) == 1) {
                if (ch == '\r')
                    ch = '\n';
                if (ch != str[i])
                    break;
            } else {
                break;
            }

            if (i + 1 == stringlen)
                return 0;
        }
        current_time = get_time_ms();
    }

    return -1;
}

static unsigned char buffer_all[1024*1024*8] = {0};
static int uart_ota_test_leo(char* dev)
{
// 1
    unsigned char *buffer = NULL;
    uart_config(dev, 57600, 8, 1, 'N');
    //read_flash((char*)0, buffer_all, 1024*128);
    buffer = state1_bin;
    reboot_chip();

    if (uart_wait_strings("M", 10000) < 0) {
        return -1;
    }
    printf("get M message\n");

// 2
    int stage1_size = 0;
    uint32_t checksum = 0;
    unsigned char buf[16] = {0};
    int len = state1_bin_len;

    stage1_size = len;
    stage1_size = stage1_size / 4;
    buf[0] = 'Y';
    buf[1] = (stage1_size >>  0) & 0xFF;
    buf[2] = (stage1_size >>  8) & 0xFF;
    buf[3] = (stage1_size >> 16) & 0xFF;
    buf[4] = (stage1_size >> 24) & 0xFF;
    uart_write(buf, 5);

    stage1_size = stage1_size * 4 - 4;
    uart_write(buffer + 4, stage1_size);
    uart_write("boot", 4);
    if (uart_wait_strings("F", 10000) < 0) {
        return -1;
    }
    printf("get F message\n");

// 3
    uart_config(dev, 1000000, 8, 1, 'N');
    if (uart_wait_strings("GET", 10000) < 0) {
        return -1;
    }
    printf("get GET message\n");

    int i = 0;
    char ch = '\0';
    int index = 0;

    uart_write("S", 1);
    //read_flash((char*)2, buffer, 1024*1024*8);
    len = state2_bin_len;
    
    unsigned char *mcu_buffer = state2_bin;

    for (i = 0, checksum = 0; i < len; i++)
        checksum += mcu_buffer[i];

    uart_write((char *)&checksum, 4);
    uart_write((char *)&len, 4);

    uart_write(mcu_buffer, len);

    uart_read(&ch, 1);
    if (ch == 'O') 
    {
        printf("get O message\n");
    } 
    else if (ch == 'E') 
    {
        printf("get E message\n");
        return -1;
    } 
    else 
    {
        printf("Unknown character! %c\n", ch);
        return -1;
    }

// 4
    if (uart_wait_strings("OTA", 10000) < 0) 
    {
        return -1;
    }
    printf("get OTA message\n");

    read_flash((char*)2, buffer_all, 1024*1024*8);
    len = 1024*64;
    int all_len = 1024*1024*2;
    mcu_buffer = buffer_all;

    uart_write((char *)&all_len, 4);

    while(all_len > 0)
    {
        mcu_buffer = buffer_all + index*1024*64;

        for (i = 0, checksum = 0; i < len; i++)
            checksum += mcu_buffer[i];

        printf("checksum %d = 0x%08x\n", index, checksum);
        uart_write((char *)&checksum, 4);
        uart_write((char *)&len, 4);

        uart_write(mcu_buffer, len);

        uart_read(&ch, 1);
        if (ch == 'O') 
        {
            printf("%d: get O message\n", index);
            all_len -= 1024*64;
            index++;
        } 
        else if (ch == 'E') 
        {
            printf("get E message\n");
            return -1;
        } 
        else 
        {
            printf("Unknown character! %c\n", ch);
            return -1;
        }
    }

    printf("uart ota finish\n");
    return 0;
}

static int uart_baudrate = 2000000;
static unsigned char boot_buf[1024*64] = {0};
static unsigned char fw_buf[1024*1028*8] = {0};
static int uart_ota_test_mini(char* dev)
{
// 1
    printf("for mini ota\n");
    unsigned long long start_time = 0;
    unsigned char get_char;
    int ret;
    unsigned char send_char = 0xef;
    uart_config(dev, 57600, 8, 1, 'N');
    read_flash((char*)3, boot_buf, 1024*128);
    reboot_chip();

    while (1) {
	    ret = uart_try_read(&get_char, 1);
	    if (ret)
	        if (get_char == 'M')
	            break;
	    // for leo mini
	    uart_write(&send_char, 1);
	    usleep(1000);
	}

    start_time = get_time_ms();
    printf("get M message\n");

// 2
    int stage1_size = 0;
    uint32_t checksum = 0;
    unsigned char buf[16] = {0};
    int len = 64 * 1024;
    uint32_t stage1_crc = 0;

    stage1_size = 4 * 1024;
    stage1_size = stage1_size / 4;
    buf[0] = 'Y';
    buf[1] = (stage1_size >>  0) & 0xFF;
    buf[2] = (stage1_size >>  8) & 0xFF;
    buf[3] = (stage1_size >> 16) & 0xFF;
    buf[4] = (stage1_size >> 24) & 0xFF;
    uart_write(buf, 5);

    stage1_size = stage1_size * 4 - 4;
    stage1_crc = CRC32_OTA(boot_buf+4, stage1_size);
    uart_write(boot_buf + 4, stage1_size);
    uart_write((uint8_t *)&stage1_crc, 4);

    if (uart_wait_strings("F", 10000) < 0) {
        return -1;
    }
    printf("get F message\n");

    if (uart_wait_strings("S", 10000) < 0) {
        return -1;
    }
    printf("get S message\n");
    uart_write((uint8_t *)&uart_baudrate, 4);

// 3
    uart_config(dev, uart_baudrate, 8, 1, 'N');
    if (uart_wait_strings("GET", 10000) < 0) {
        return -1;
    }
    printf("get GET message\n");

// 4
    int i = 0;
    char ch = '\0';
    len -= 16 * 1024;
    unsigned char *stage2_buf = boot_buf + 16 * 1024;

    for (i = 0, checksum = 0; i < len; i++)
        checksum += stage2_buf[i];

    uart_write((char *)&checksum, 4);
    uart_write((char *)&len, 4);
    printf("len %d\n", len);
    while (1) {
        sleep(1);
        uart_write(stage2_buf, len);

        uart_read(&ch, 1);
        if (ch == 'O') {
            printf("get O message\n");
            break;
        } else if (ch == 'E') {
            printf("get E message\n");
            continue;
        } else {
            printf("Unknown character! %c\n", ch);
            return -1;
        }
    }

    //**************************************************************//
    int index = 0;
    unsigned char *pbuf;
    if (uart_wait_strings("OTA", 10000) < 0)
    {
        return -1;
    }
    printf("get OTA message\n");

    read_flash((char*)2, fw_buf, 1024*1024*8);
    len = 1024*64;
    int all_len = 1024*1024*2;
    pbuf = fw_buf;

    uart_write((char *)&all_len, 4);

    while(all_len > 0)
    {
        pbuf = fw_buf + index*1024*64;

        for (i = 0, checksum = 0; i < len; i++)
            checksum += pbuf[i];

        printf("%d: len-->%d | checksum-->0x%08x\n", index, len, checksum);
        uart_write((char *)&checksum, 4);
        uart_write((char *)&len, 4);

        uart_write(pbuf, len);

        uart_read(&ch, 1);
        if (ch == 'O')
        {
            printf("%d: get O message\n", index);
            all_len -= 1024*64;
            index++;
        }
        else if (ch == 'E')
        {
            printf("get E message\n");
            return -1;
        }
        else
        {
            printf("Unknown character! %c\n", ch);
            return -1;
        }
    }

    printf("load from uart %lld\n", get_time_ms()-start_time);

    return 0;
}

//===============================================================================================================
/*
 *  This extra small demo sends a random samples to your speakers.
 */
#include <alsa/asoundlib.h>

#define UAC_CAPTURE_TIME_S 5
#define UAC_CAPTURE_BUFFER_SIZE (UAC_CAPTURE_TIME_S * 16000 * 2) //Byte
static char *device = "plughw:1,0";                              /* playback device */
unsigned buffer[UAC_CAPTURE_BUFFER_SIZE] = {0};                  /* some random data */
unsigned int buffer_size = UAC_CAPTURE_BUFFER_SIZE;
int uac_test_captrue_playback(void)
{
    int err;
    snd_pcm_t *handlep;
    snd_pcm_t *handlec;
    snd_pcm_sframes_t frames;

    if ((err = snd_pcm_open(&handlep, device, SND_PCM_STREAM_PLAYBACK, 0)) < 0)
    {
        printf("Playback open error: %s\n", snd_strerror(err));
        exit(EXIT_FAILURE);
    }
    if ((err = snd_pcm_open(&handlec, device, SND_PCM_STREAM_CAPTURE, 0)) < 0)
    {
        printf("Capture open error: %s\n", snd_strerror(err));
        exit(EXIT_FAILURE);
    }

    if ((err = snd_pcm_set_params(handlep,
                                  SND_PCM_FORMAT_S16_LE,
                                  SND_PCM_ACCESS_RW_INTERLEAVED,
                                  1,
                                  16000,
                                  1,
                                  500000)) < 0)
    { /* 0.5sec */
        printf("Playback open error: %s\n", snd_strerror(err));
        exit(EXIT_FAILURE);
    }
    if ((err = snd_pcm_set_params(handlec,
                                  SND_PCM_FORMAT_S16_LE,
                                  SND_PCM_ACCESS_RW_INTERLEAVED,
                                  1,
                                  16000,
                                  1,
                                  500000)) < 0)
    { /* 0.5sec */
        printf("Capture open error: %s\n", snd_strerror(err));
        exit(EXIT_FAILURE);
    }
    snd_pcm_readi(handlec, buffer, buffer_size / 2);

    printf("uac capture done!\n");

    frames = snd_pcm_writei(handlep, buffer, buffer_size / 2);
    sleep(1);
    if (frames < 0)
        frames = snd_pcm_recover(handlep, frames, 0);
    if (frames < 0)
    {
        printf("snd_pcm_writei failed: %s\n", snd_strerror(frames));
    }
    if (frames > 0 && frames < (long)buffer_size / 2)
        printf("Short write (expected %li, wrote %li)\n", (long)buffer_size / 2, frames);

    output_file_path = _MakeStrName();
    output_file = _WriteWaveHeader(output_file_path, 1, 16000, buffer_size);
    fwrite(buffer, buffer_size, 1, output_file);
    fclose(output_file);

    snd_pcm_close(handlep);
    snd_pcm_close(handlec);
    return 0;
}

int main(int argc, char *argv[])
{
    if (argc < 2) {
        printf("argc error!\n");
        return -1;
    }

    if (argc == 3)
    {
        if(memcmp("ota_leo", argv[2], 7) == 0)
        {
            uart_ota_test_leo(argv[1]);
            return 0;
        }
    }

    if (argc == 3)
    {
        if(memcmp("ota_mini", argv[2], 8) == 0)
        {
            uart_ota_test_mini(argv[1]);
            return 0;
        }
    }


    uart_config(argv[1], 2000000, 8, 1, 'N');
    sys_init();
    sw_opus_init();

    pthread_t a_thread;
    pthread_create(&a_thread,NULL,thread_function,NULL);

    while(1)
    {
        printf("1: opus fmt, 2:pcm fmt, 3:get 8008 version, 4:uart pcm play, 5:usb pcm play, 6: usb record, 7: uart ota\n");

        char input = 0;
START:
        input = getchar();
        if(input == '\n')
            goto START;
        
        switch(input)
        {
            case '1':
            {
                unsigned char data = 0x02;
                MESSAGE send_msg;
                memset(&send_msg, 0, sizeof(MESSAGE));
                send_msg.cmd = MSG_NTF_AUDIO_CODE_FORMAT;
                send_msg.flags = 0;
                send_msg.body = &data;
                send_msg.bodylen = 1;
                MessageSend(&send_msg);
                break;
            } 
            case '2':
            {
                unsigned char data = 0x00;
                MESSAGE send_msg;
                memset(&send_msg, 0, sizeof(MESSAGE));
                send_msg.cmd = MSG_NTF_AUDIO_CODE_FORMAT;
                send_msg.flags = 0;
                send_msg.body = &data;
                send_msg.bodylen = 1;
                MessageSend(&send_msg);
                break;
            }
            case '3':
            {
                uac_test_captrue_playback();
                break;
            }
            case '4':
            {
                UART_VOICE_PLAY_CONFIG config;
                memset(&config, 0, sizeof(UART_VOICE_PLAY_CONFIG));
                config.sample_rate = AUDIO_OUT_SAMPLE_RATE_16000;
                config.sample_bit = 16;
                config.channel_type = AUDIO_OUT_CHANNEL_MONO;
                config.volume = 128;

                MESSAGE send_msg1;
                memset(&send_msg1, 0, sizeof(MESSAGE));
                send_msg1.cmd = MSG_NTF_PCM_START;
                send_msg1.flags = 0;
                send_msg1.body = (unsigned char*)&config;
                send_msg1.bodylen = sizeof(UART_VOICE_PLAY_CONFIG);
                MessageSend(&send_msg1);

                break;
            }
            case '5':
            {
                break;
            }
            case '6':
            {
                break;
            }
            case '7':
            {
                printf("test 8008 ota please use cmd: ./main.elf /dev/ttyUSB0 ota_leo\n");
                printf("test 8008B or 8008c ota please use cmd: ./main.elf /dev/ttyUSB0 ota_mini\n");
                break;
            }
            default:
                break;
        }
    }

    return 0;
}
