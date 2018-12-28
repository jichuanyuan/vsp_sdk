/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED
 *
 * vsp_uac_fifo_manager: UAC FIFO Manager
 *
 */

#include <stdio.h>
#include <common.h>
#include <string.h>

#include <driver/vsp_uac_fifo_manager.h>

#include <driver/delay.h>

#include <driver/sw_fifo.h>

#define AOUT_MAX_READ_LEN 3072

struct read_write_ptr {
    unsigned int wr_ptr;
    unsigned int rd_ptr;
};

struct aud_buff_mngr {
    unsigned int start_addr;
    unsigned int end_addr;
    unsigned int size;
    unsigned int cur_read_segment;
    unsigned int cur_write_segment;
    unsigned long long used_segment_bits;
    bool aout;
    bool ain_start;
    bool ain_first_read;

    unsigned int call_interval;
    unsigned int cur_interval;
    unsigned int max_writen_data_len;
    unsigned int pending_new_data_len;
    RD_CALLBACK consumer;

    struct read_write_ptr wr_rd_ptr;
    SW_FIFO fifo;
};

static struct aud_buff_mngr s_ain_buf_mngr;
static unsigned int s_audio_in_start_addr = 0;
static unsigned int ain_buff_used_size;

static inline unsigned int
num_ones(unsigned int num)
{
    unsigned int ones = 0;
    while (num) {
        ones += (num & 1);
        num >>= 1;
    }
    return ones;
}

static inline unsigned int
produce_n_one(unsigned int n)
{
    unsigned int num = 0;
    unsigned int i;
    for (i = 0;i < n;i++) {
        num += (1<<i);
    }
    return num;
}


unsigned int AudioBuffMngrInit(void *aud_buff,unsigned int aud_buff_size,bool aout,unsigned int call_interval)
{
    if (aout) {
        return 0;
    } else {
#ifdef AIN_BUFFER_CONTINUITY
        s_ain_buf_mngr.start_addr = (unsigned int)aud_buff;
        s_ain_buf_mngr.size = aud_buff_size;
        s_ain_buf_mngr.cur_interval = 0;
        SwFifoInit(&(s_ain_buf_mngr.fifo), (unsigned char*)s_ain_buf_mngr.start_addr, s_ain_buf_mngr.size);

        return (unsigned int)&s_ain_buf_mngr;
#else
        s_ain_buf_mngr.start_addr = (unsigned int)aud_buff;
        s_ain_buf_mngr.size = aud_buff_size;
        s_ain_buf_mngr.cur_interval = 0;
        s_ain_buf_mngr.call_interval = call_interval;
        s_ain_buf_mngr.wr_rd_ptr.wr_ptr = s_ain_buf_mngr.start_addr;
        s_ain_buf_mngr.wr_rd_ptr.rd_ptr = s_ain_buf_mngr.start_addr;
        s_ain_buf_mngr.cur_read_segment = 0;
        s_ain_buf_mngr.cur_write_segment = 0;
        s_ain_buf_mngr.used_segment_bits = 0;
        s_ain_buf_mngr.ain_start      = false;
        s_audio_in_start_addr = (unsigned int)aud_buff;

        return (unsigned int)&s_ain_buf_mngr;
#endif
    }
}

void AudioBuffMngrDone(unsigned int handle)
{
    if (handle == (unsigned int)&s_ain_buf_mngr)
    {
#ifdef AIN_BUFFER_CONTINUITY
        SwFifoFree(&(s_ain_buf_mngr.fifo));
        s_ain_buf_mngr.start_addr = 0;
        s_ain_buf_mngr.size = 0;
        s_ain_buf_mngr.call_interval = 0;
        s_ain_buf_mngr.cur_interval = 0;
        s_ain_buf_mngr.consumer = NULL;
#else
        s_ain_buf_mngr.wr_rd_ptr.wr_ptr = 0;
        s_ain_buf_mngr.wr_rd_ptr.rd_ptr = 0;
        s_ain_buf_mngr.cur_read_segment = 0;
        s_ain_buf_mngr.cur_write_segment = 0;
        s_ain_buf_mngr.used_segment_bits = 0;
        s_ain_buf_mngr.start_addr = 0;
        s_ain_buf_mngr.size = 0;
        s_ain_buf_mngr.call_interval = 0;
        s_ain_buf_mngr.cur_interval = 0;
        s_ain_buf_mngr.consumer = NULL;
        s_ain_buf_mngr.ain_start      = false;
#endif
    }
}

void * AudioBuffProduce(unsigned int handle,void *buff,unsigned int size)
{
    unsigned int cur_seg;
    unsigned int distance;

    if (handle == (unsigned int)&s_ain_buf_mngr)
    {
#ifdef AIN_BUFFER_CONTINUITY
        int freelen;
        int len = 0;
        freelen = SwFifoFreeLen(&(s_ain_buf_mngr.fifo));

        if (freelen <= size)
        {
            return NULL;
        }

        len = SwFifoUserPut(&(s_ain_buf_mngr.fifo),buff,size);
        return (void *)(s_ain_buf_mngr.start_addr + SwFifoGetWptr(&(s_ain_buf_mngr.fifo)));
#else
        cur_seg = ((unsigned int)buff - s_ain_buf_mngr.start_addr) / s_ain_buf_mngr.call_interval;
        s_ain_buf_mngr.wr_rd_ptr.wr_ptr = (unsigned int)buff + size;
        s_ain_buf_mngr.cur_write_segment = cur_seg;

        // 从这个的角度去看读写之间的差距，粒度会比较小
        if (s_ain_buf_mngr.ain_start && !s_ain_buf_mngr.ain_first_read) {
#define HIGH_GATE ((AIN_BUFFER_NUM) / 2 + 1)
#define LOW_GATE  ((AIN_BUFFER_NUM) / 2 - 1)

            if (cur_seg > s_ain_buf_mngr.cur_read_segment) {
                distance = s_ain_buf_mngr.wr_rd_ptr.wr_ptr - s_ain_buf_mngr.wr_rd_ptr.rd_ptr -
                    (cur_seg - s_ain_buf_mngr.cur_read_segment) * (s_ain_buf_mngr.call_interval - s_ain_buf_mngr.size);
            } else {
                distance = s_ain_buf_mngr.wr_rd_ptr.wr_ptr + AIN_BUFFER_NUM * s_ain_buf_mngr.call_interval - s_ain_buf_mngr.wr_rd_ptr.rd_ptr -
                    (cur_seg + AIN_BUFFER_NUM - s_ain_buf_mngr.cur_read_segment) * (s_ain_buf_mngr.call_interval - s_ain_buf_mngr.size);
            }

            ain_buff_used_size = distance;
        }

        if (s_ain_buf_mngr.used_segment_bits & (1 << cur_seg)){
            if (s_ain_buf_mngr.ain_start && !s_ain_buf_mngr.ain_first_read)
                printf("ain overflow, used : %llx, cur_seg : %d, cur_read : %d\n", \
                        s_ain_buf_mngr.used_segment_bits, cur_seg, s_ain_buf_mngr.cur_read_segment);
        }
        s_ain_buf_mngr.used_segment_bits |= (1<<cur_seg);

        return (void *)(s_ain_buf_mngr.wr_rd_ptr.wr_ptr);
#endif
    }

    return NULL;
}

void * AudioBuffConsume(unsigned int handle,unsigned int size)
{
    void * avalible_addr = NULL;

#ifdef AIN_BUFFER_CONTINUITY
    unsigned int usedlen = 0;
    if (handle == (unsigned int)&s_ain_buf_mngr)
    {
        usedlen = SwFifoLen(&(s_ain_buf_mngr.fifo));
        if (usedlen < size)
        {
            printf("ain underflow\n");
            return NULL;
        }
        avalible_addr = s_ain_buf_mngr.start_addr + SwFifoGetRptr(&(s_ain_buf_mngr.fifo));
        SwFifoConsume(&(s_ain_buf_mngr.fifo),size);
        return avalible_addr;
    }
#else
    if (handle == (unsigned int)&s_ain_buf_mngr)
    {
        if(s_ain_buf_mngr.ain_first_read)
        {
            /*
             * 思路就是 usb 开始工作时，使 ain 的写领先 usb 读一定距离，当前设定为总距离的一半
             */
            unsigned int avalible_context_number;
            unsigned int start_gate;
            unsigned int cur_segment;

            avalible_context_number = num_ones(s_ain_buf_mngr.used_segment_bits);
            start_gate = AIN_BUFFER_NUM / 2;
            cur_segment = s_ain_buf_mngr.cur_write_segment;

            if (avalible_context_number >= start_gate) {
                s_ain_buf_mngr.used_segment_bits = 0;

                for (;start_gate;start_gate--) {
                    s_ain_buf_mngr.used_segment_bits |= (1 << cur_segment);
                    if (cur_segment == 0) {
                        cur_segment = AIN_BUFFER_NUM - 1;
                    } else {
                        cur_segment--;
                    }
                }

                ++cur_segment;
                if (cur_segment == AIN_BUFFER_NUM)
                    cur_segment = 0;

                s_ain_buf_mngr.cur_read_segment = cur_segment;
                s_ain_buf_mngr.wr_rd_ptr.rd_ptr = s_ain_buf_mngr.start_addr + cur_segment * s_ain_buf_mngr.call_interval;
                s_ain_buf_mngr.ain_first_read = false;

#if 0
                printf ("%s, w_seg : %d cur_seg : %d, all : %d, ava : %llx, addr : %x\n", \
                        __func__, s_ain_buf_mngr.cur_write_segment, cur_segment, avalible_context_number, \
                        s_ain_buf_mngr.used_segment_bits, s_ain_buf_mngr.wr_rd_ptr.rd_ptr);
#endif
            } else
                return NULL;
        }

        if (s_ain_buf_mngr.used_segment_bits & (1<<s_ain_buf_mngr.cur_read_segment))
        {
            avalible_addr = (void *)s_ain_buf_mngr.wr_rd_ptr.rd_ptr;
            s_ain_buf_mngr.wr_rd_ptr.rd_ptr += size;
            if (s_ain_buf_mngr.wr_rd_ptr.rd_ptr ==
                    (s_ain_buf_mngr.start_addr + s_ain_buf_mngr.call_interval*s_ain_buf_mngr.cur_read_segment + s_ain_buf_mngr.size))
            {
                s_ain_buf_mngr.used_segment_bits &= ~(1<<s_ain_buf_mngr.cur_read_segment);
                if (s_ain_buf_mngr.cur_read_segment < (AIN_BUFFER_NUM-1))
                    s_ain_buf_mngr.cur_read_segment++;
                else
                    s_ain_buf_mngr.cur_read_segment = 0;
                s_ain_buf_mngr.wr_rd_ptr.rd_ptr = s_ain_buf_mngr.start_addr + s_ain_buf_mngr.call_interval*s_ain_buf_mngr.cur_read_segment; 
            }
            return avalible_addr;
        }
        else
        {
            printf("ain underflow, total seg : %llx, cur r seg: %d, w seg : %d, times : %d\n", \
                    s_ain_buf_mngr.used_segment_bits, s_ain_buf_mngr.cur_read_segment, \
                    s_ain_buf_mngr.cur_write_segment);
            return NULL;
        }
    }
#endif
    return NULL;
}

int AudioBuffConsumerRegister(unsigned int handle,RD_CALLBACK aud_consumer)
{
    if (handle == (unsigned int)&s_ain_buf_mngr)
    {
        s_ain_buf_mngr.consumer = aud_consumer;
    }
    else 
        return -1;

    return 0;
}

void AudioBuffConsumeStart(unsigned int handle)
{
    if (handle == (unsigned int)&s_ain_buf_mngr) {
        s_ain_buf_mngr.ain_start      = true;
        s_ain_buf_mngr.ain_first_read = true;
        s_ain_buf_mngr.wr_rd_ptr.rd_ptr = s_audio_in_start_addr;
        s_ain_buf_mngr.cur_read_segment = 0;

        ain_buff_used_size = 0;
    }
}

void AudioBuffConsumeStop(unsigned int handle)
{
    if (handle == (unsigned int)&s_ain_buf_mngr)
        s_ain_buf_mngr.ain_start = false;
}

/*
 * only for audio in now
 */
unsigned int AudioBuffTotalLen(unsigned int handle)
{
#if 0
    if (handle == (unsigned int)&s_ain_buf_mngr)
        return s_ain_buf_mngr.size * AIN_BUFFER_NUM;

    return 0;
#else
    return s_ain_buf_mngr.size * AIN_BUFFER_NUM;
#endif
}

/*
 * only for audio in now
 */
unsigned int AudioBuffUsedLen(unsigned int handle)
{
    return ain_buff_used_size;
}
