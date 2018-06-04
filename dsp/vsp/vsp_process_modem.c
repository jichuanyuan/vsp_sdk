/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_process_modem.c: Process a modem context
 *
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <vsp_context.h>
#include <base/dsp_printf.h>
#include <xtensa/config/core.h>

#include "NatureDSP_Signal.h"

// Modulation frequency
#define FREQ_HEAD         152
#define FREQ0_0           156
#define FREQ0_1           160
#define FREQ1_0           164
#define FREQ1_1           168

// Decoding unit
#define FRAME_SIZE        480
#define SEARCH_SIZE       240
#define DEFAULT_LENGTH    12
#define SECTIONS          4

typedef enum {
    MODEM_EXIT = 0,
    MODEM_CAL_THRSHOLD,
    MODEM_SEARCH_START,
    MODEM_DECODE_FRAME
}MODEM_STATE;

typedef struct {
    void            *allocated;    // allocated memory
    int             *aligned;      // aligned pointer
}ALLOC_POINTER;

typedef struct {
    unsigned short  size;
    unsigned short  next_pos;
}BUFFER_CONTEXT;

typedef struct {
    char            data[16];      // Store a packet data
    unsigned short  total_seg;     // Total data packets
    unsigned short  seg_mark;      // Mark of each packet
    unsigned short  index;
}RECEIVE_DATA;


static MODEM_STATE s_status = 0;
static BUFFER_CONTEXT s_wav_ctx;
static BUFFER_CONTEXT s_mic_ctx;
static unsigned int s_power_threshold = 0;
static unsigned int s_ample_threshold = 0;
static short * s_mic_data = NULL;
static char *s_final_data = NULL;              // Store the whole data received
static ALLOC_POINTER s_wav_ptr = {NULL, NULL}; // Malloc 512*sizeof(int) aligned on 8-bytes
static ALLOC_POINTER s_alg_ptr = {NULL, NULL}; // Malloc 2*(512/2+1)*sizeof(int) aligned on 8-bytes
static short frame_num_per_channel = 1;        // Do remap of ctx_header->frame_num_per_channel

//=================================================================================================

static char _CalCrcOneByte(const char a_byte)
{
    char abyte = a_byte;
    char crc_one_byte = 0;

    for(int i = 0; i < 8; i++) {
        if(((crc_one_byte ^ abyte) & 0x01)) {
            crc_one_byte ^= 0x18;
            crc_one_byte >>= 1;
            crc_one_byte |= 0x80;
        }
        else {
            crc_one_byte >>= 1;
        }
        abyte >>= 1;
    }

    return crc_one_byte;
}

static char _CalCrcData(const char *src, int n)
{
    char crc = 0;

    while(n--) {
        crc = _CalCrcOneByte(crc ^ (*src++));
    }

    return crc;
}

//-------------------------------------------------------------------------------------------------

static void _MallocAlign(ALLOC_POINTER *ptr, int align, int size)
{
    if (!ptr->allocated) {
        ptr->allocated = malloc(size + align + 2);
        if (!ptr->allocated) {
            printf("Malloc %d bytes failed!!\n", size);
            return;
        }
        align -= 1;
        int addr = (int)ptr->allocated;
        ptr->aligned = (int *)((addr + align) & (~(align)));
    }
}

//-------------------------------------------------------------------------------------------------

static void _RealFFt(int *s_wav_data, int *s_fft_data)
{
    int shift_num = fft_real32x32(s_fft_data, s_wav_data, 0, h_fft_real_x32_512);
    int qmodel = (15 - shift_num) * 2;

    for (int i = FREQ_HEAD - 2; i <= FREQ1_1 + 2; i++) {
        int real = s_fft_data[(i * 2)];             // Q(15-shift_num)
        int imag = s_fft_data[(i * 2) + 1];         // Q(15-shift_num)
        long long model = (long long)real * (long long)real + (long long)imag * (long long)imag;
        s_fft_data[i] = model >> (qmodel - 15);     // Q15
    }
}

static void _RealFilter(short *wav_data)
{
    const short g[4] = {9431, 7343, 6278, 5822};
    const short sos[4][5] = {
                    {16384, -32768,  16384, -10000,  11340},
                    {16384, -32768,  16384,  -7786,   5200},
                    {16384, -32768,  16384,  -6657,   2072},
                    {16384, -32768,  16384,  -6173,    729}
                };

    int x = 0, y = 0;          // Q0
    static int s1 = 0, s2 = 0; // Q14

    for(int i = 0; i < SECTIONS; i++) {
        for(int j = 0; j < SEARCH_SIZE; j++) {
            x = wav_data[j] * g[i] >> 14;
            y = (sos[i][0] * x + s1) >> 14;
            s1 = sos[i][1] * x + s2 - sos[i][3] * y;
            s2 = sos[i][2] * x - sos[i][4] * y;
            wav_data[j] = (short)y;
        }
    }
}

//-------------------------------------------------------------------------------------------------

static unsigned int _CalSignalPower(int *s_wav_data, int *s_alg_data, int size)
{
    unsigned int power = 0;
    unsigned int count = 0;

    memset((void *)&s_wav_data[FRAME_SIZE], 0, 32 * sizeof(int));
    if(size == SEARCH_SIZE) {
        memcpy((void *)&s_wav_data[size], (void *)s_wav_data, size * sizeof(int));
    }

    _RealFFt(s_wav_data, s_alg_data);
    for(int i = FREQ_HEAD - 2; i <= FREQ1_1 + 2; i++) {
        power += s_alg_data[i];
        count += 1;
    }

    return power / count;   // P = (1/N)∑(x)^2
}

static unsigned int _CalSignalAmple(short *mic_data, short *max)
{
    short temp = 0;
    unsigned int sum = 0;

    _RealFilter(mic_data);
    for(int i = 0; i < SEARCH_SIZE; i++) {
        temp = abs(mic_data[i]);
        mic_data[i] = temp;
        sum += temp;
        if(temp > *max) {
            *max = temp;
        }
    }

    return sum / SEARCH_SIZE << 15 / (*max); // Do Normalized
}

//-------------------------------------------------------------------------------------------------

static char _DecodeOneFrame(int *s_wav_data, int *s_alg_data)
{
    char tempValue = 0;

    // Remove the first 40 points and the tail 40 points of s_wav_data
    memset((void *)&s_wav_data[0]  , 0, 40 * sizeof(int));
    memset((void *)&s_wav_data[440], 0, 72 * sizeof(int));

    _RealFFt(s_wav_data, s_alg_data);
    tempValue |= (s_alg_data[FREQ1_0] > s_alg_data[FREQ1_1]) ? 0 : 1;
    tempValue |= (s_alg_data[FREQ0_0] > s_alg_data[FREQ0_1]) ? 0 : 2;

    return tempValue;
}

//-------------------------------------------------------------------------------------------------

static int _FindSignalStart(int *s_wav_data, int *s_alg_data)
{
    short max = 0;
    unsigned int ample = _CalSignalAmple(s_mic_data, &max);
    unsigned int power = _CalSignalPower(s_wav_data, s_alg_data, SEARCH_SIZE);

    if(power >= s_power_threshold || ample >= s_ample_threshold) {
        int count = 0;
        for (int i = 0; i < SEARCH_SIZE; i++) {
            int temp = s_mic_data[i] << 15 /max;
            if (temp >= s_ample_threshold)
                count++;
        }
        count -= 20;
        if (count < 0)
            count = 0;
        return SEARCH_SIZE - count;
    }

    return -1;
}

//-------------------------------------------------------------------------------------------------

static void _CopyDataFromMicBuffer(short *mic_data, int *s_wav_data, int size)
{
    int needSize = size - s_wav_ctx.size;
    int copySize = needSize > s_mic_ctx.size ? s_mic_ctx.size : needSize;

    for (int i = 0; i < copySize; i++) {
        s_wav_data[s_wav_ctx.next_pos + i] = mic_data[s_mic_ctx.next_pos + i];
        s_mic_data[s_wav_ctx.next_pos + i] = mic_data[s_mic_ctx.next_pos + i];
    }

    s_wav_ctx.size += copySize;
    s_mic_ctx.size -= copySize;
    s_wav_ctx.next_pos += copySize;
    s_mic_ctx.next_pos += copySize;
}

//-------------------------------------------------------------------------------------------------

static void _VspModemInit(VSP_CONTEXT_HEADER *ctx_header)
{
    s_final_data = (char *)calloc(256, sizeof(char));
    s_mic_data = (short *)malloc(FRAME_SIZE * sizeof(short));

    _MallocAlign(&s_wav_ptr, 8, sizeof(int) * 512);
    _MallocAlign(&s_alg_ptr, 8, sizeof(int) * 514);

    // Do remap
    int frame_size = ctx_header->frame_length * ctx_header->sample_rate / 1000;
    frame_num_per_channel = ctx_header->frame_num_per_channel * frame_size / FRAME_SIZE;

    s_status = MODEM_CAL_THRSHOLD;
}

//-------------------------------------------------------------------------------------------------

void VspFreeModemResources(void)
{
    if (s_wav_ptr.allocated) {
        free(s_final_data);
        free(s_mic_data);
        free(s_wav_ptr.allocated);
        free(s_alg_ptr.allocated);
        memset((void *)&s_wav_ptr, 0, sizeof(ALLOC_POINTER));
        memset((void *)&s_alg_ptr, 0, sizeof(ALLOC_POINTER));
        s_final_data = NULL;
        s_mic_data = NULL;
        s_status = MODEM_EXIT;
    }
}

//-------------------------------------------------------------------------------------------------

int VspProcessModem(VSP_CONTEXT *context)
{
    static char  s_abyte = 0;
    static short s_count = 3;
    static RECEIVE_DATA s_packet;

    VSP_CONTEXT_HEADER *ctx_header = context->ctx_header;
    char  *out_buffer = (char *)context->out_buffer;
    short *data_start = ctx_header->mic_buffer + context->frame_index \
                                               % frame_num_per_channel * FRAME_SIZE;
    xthal_dcache_region_invalidate((void *)data_start, FRAME_SIZE * sizeof(short));

    s_mic_ctx.next_pos = 0;
    s_mic_ctx.size = FRAME_SIZE;
    out_buffer[0] = 0;

    if (context->ctx_index == 0) {
        _VspModemInit(ctx_header);
        return 0;
    }

    while(s_mic_ctx.size)
    {
        switch (s_status) {
            case MODEM_CAL_THRSHOLD: {
                _CopyDataFromMicBuffer(data_start, s_wav_ptr.aligned, FRAME_SIZE);
                if (s_wav_ctx.size == FRAME_SIZE) {
                    short max = 0;
                    s_ample_threshold = _CalSignalAmple(s_mic_data, &max) << 1;
                    s_power_threshold = _CalSignalPower(s_wav_ptr.aligned, \
                                                        s_alg_ptr.aligned, FRAME_SIZE) << 1;
                    s_wav_ctx.next_pos = 0;
                    s_wav_ctx.size = 0;
                    s_status = MODEM_SEARCH_START;
                    printf("%08d | %04d\n", s_power_threshold, s_ample_threshold);
                }
                break;
            }
            case MODEM_SEARCH_START: {
                _CopyDataFromMicBuffer(data_start, s_wav_ptr.aligned, SEARCH_SIZE);
                if (s_wav_ctx.size == SEARCH_SIZE) {
                    int pos = _FindSignalStart(s_wav_ptr.aligned, s_alg_ptr.aligned);
                    if (pos < 0) {
                        s_wav_ctx.next_pos = 0;
                        s_wav_ctx.size = 0;
                        break;
                    }
                    s_wav_ctx.next_pos -= pos;
                    s_wav_ctx.size -= pos;
                    s_status = MODEM_DECODE_FRAME;
                    memcpy((void *)s_wav_ptr.aligned, (void *)(s_wav_ptr.aligned + pos), \
                                                      (SEARCH_SIZE - pos) * sizeof(int));
                }
                break;
            }
            case MODEM_DECODE_FRAME: {
                _CopyDataFromMicBuffer(data_start, s_wav_ptr.aligned, FRAME_SIZE);
                if (s_wav_ctx.size == FRAME_SIZE) {
                    s_abyte |= _DecodeOneFrame(s_wav_ptr.aligned,s_alg_ptr.aligned)<<(s_count--*2);
                    s_wav_ctx.next_pos = 0;
                    s_wav_ctx.size = 0;
                    if(s_count == -1) {    // 1 byte
                        s_count = 3;
                        if ((s_packet.index == 0 && s_abyte != 0xaa) ||
                            (s_packet.index == 1 && s_abyte > DEFAULT_LENGTH)) {
                            s_abyte = 0;
                            s_packet.index = 0;
                            s_status = MODEM_SEARCH_START;
                            break;
                        }

                        s_packet.data[s_packet.index++] = s_abyte;
                        s_abyte = 0;

                        if (s_packet.index == s_packet.data[1] + 4) {
                            s_status = MODEM_SEARCH_START;
                            if (!_CalCrcData(s_packet.data, s_packet.index)) {
                                int seg_order = (s_packet.data[2]) & (0x0f);
                                int total_seg = (s_packet.data[2] >> 4) & (0x0f);
                                printf("Receive package: %d\n", seg_order);

                                if (s_packet.total_seg != total_seg) {
                                    s_packet.seg_mark = 0;
                                    s_packet.total_seg = total_seg;
                                    s_final_data[0] = 0;
                                }

                                if ((s_packet.seg_mark & (1 << seg_order)) == 0) {
                                    int start_pos = 1 + seg_order * DEFAULT_LENGTH;
                                    s_packet.seg_mark |= (1 << seg_order);
                                    s_final_data[0] += s_packet.data[1];
                                    memcpy((void *)&s_final_data[start_pos], \
                                           (void *)&s_packet.data[3], s_packet.data[1]);
                                }

                                if (s_packet.seg_mark == ((1 << s_packet.total_seg) - 1)) {
                                    memcpy(out_buffer, s_final_data, s_final_data[0] + 1);
                                    memset((void *)&s_packet, 0, sizeof(RECEIVE_DATA));
                                    s_final_data[0] = 0;
                                }
                            }
                            s_packet.index = 0;
                        }
                    }
                }
                break;
            }
            case MODEM_EXIT:
                s_mic_ctx.size = 0;
                break;
        }
    }

    return 0;
}
