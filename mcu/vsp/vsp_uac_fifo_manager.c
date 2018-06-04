/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED
 *
 * vsp_uac_fifo_manager: UAC FIFO Manager
 *
 */

#include <stdio.h>
#include <driver/vsp_uac_fifo_manager.h>

#include "vsp_uac_fifo.h"

struct read_write_ptr {
    unsigned int wr_ptr;
    unsigned int rd_ptr;
};

struct aud_buff_mngr {
    unsigned int start_addr;
    unsigned int size;
    unsigned int cur_read_segment;
    unsigned long long used_segment_bits;
    bool aout;
    bool ain_first_read;

    unsigned int call_interval;
    unsigned int cur_interval;
    RD_CALLBACK consumer;

    struct read_write_ptr wr_rd_ptr;
    struct gxfifo fifo;

};

static struct aud_buff_mngr s_ain_buf_mngr;
static struct aud_buff_mngr s_aout_buf_mngr;
static unsigned int s_audio_in_start_addr = 0;

unsigned int AudioBuffMngrInit(void *aud_buff,unsigned int aud_buff_size,bool aout,unsigned int call_interval)
{
    if (aout)
    {
        s_aout_buf_mngr.start_addr = (unsigned int)aud_buff;
        s_aout_buf_mngr.size = aud_buff_size;
        s_aout_buf_mngr.cur_interval = 0;
        s_aout_buf_mngr.aout = 1;
        s_aout_buf_mngr.call_interval = call_interval;
        gxfifo_init(&(s_aout_buf_mngr.fifo), (unsigned char*)s_aout_buf_mngr.start_addr, s_aout_buf_mngr.size);

        return (unsigned int)&s_aout_buf_mngr;
    }
    else
    {
#ifdef AIN_BUFFER_CONTINUITY
        s_ain_buf_mngr.start_addr = (unsigned int)aud_buff;
        s_ain_buf_mngr.size = aud_buff_size;
        s_ain_buf_mngr.cur_interval = 0;
        gxfifo_init(&(s_ain_buf_mngr.fifo), (unsigned char*)s_ain_buf_mngr.start_addr, s_ain_buf_mngr.size);

        return (unsigned int)&s_ain_buf_mngr;
#else
        s_ain_buf_mngr.start_addr = (unsigned int)aud_buff;
        s_ain_buf_mngr.size = aud_buff_size;
        s_ain_buf_mngr.cur_interval = 0;
        s_ain_buf_mngr.call_interval = call_interval;
        s_ain_buf_mngr.wr_rd_ptr.wr_ptr = s_ain_buf_mngr.start_addr;
        s_ain_buf_mngr.wr_rd_ptr.rd_ptr = s_ain_buf_mngr.start_addr;
        s_ain_buf_mngr.used_segment_bits = 0;
        s_ain_buf_mngr.ain_first_read = true;

        s_audio_in_start_addr = (unsigned int)aud_buff;

        return (unsigned int)&s_ain_buf_mngr;
#endif
    }
}

void AudioBuffMngrDone(unsigned int handle)
{
    if (handle == (unsigned int)&s_aout_buf_mngr)
    {
        gxfifo_free(&(s_aout_buf_mngr.fifo));
        s_aout_buf_mngr.start_addr = 0;
        s_aout_buf_mngr.size = 0;
        s_aout_buf_mngr.call_interval = 0;
        s_aout_buf_mngr.cur_interval = 0;
        s_aout_buf_mngr.consumer = NULL;
    }
    else if (handle == (unsigned int)&s_ain_buf_mngr)
    {
#ifdef AIN_BUFFER_CONTINUITY
        gxfifo_free(&(s_ain_buf_mngr.fifo));
        s_ain_buf_mngr.start_addr = 0;
        s_ain_buf_mngr.size = 0;
        s_ain_buf_mngr.call_interval = 0;
        s_ain_buf_mngr.cur_interval = 0;
        s_ain_buf_mngr.consumer = NULL;
#else
        s_ain_buf_mngr.wr_rd_ptr.wr_ptr = 0;
        s_ain_buf_mngr.wr_rd_ptr.rd_ptr = 0;
        s_ain_buf_mngr.cur_read_segment = 0;
        s_ain_buf_mngr.used_segment_bits = 0;
        s_ain_buf_mngr.start_addr = 0;
        s_ain_buf_mngr.size = 0;
        s_ain_buf_mngr.call_interval = 0;
        s_ain_buf_mngr.cur_interval = 0;
        s_ain_buf_mngr.consumer = NULL;
        s_ain_buf_mngr.ain_first_read = true;
#endif
    }
}

void * AudioBuffProduce(unsigned int handle,void *buff,unsigned int size)
{
    int usedlen, freelen;

    if (handle == (unsigned int)&s_aout_buf_mngr)
    {
        freelen = gxfifo_freelen(&(s_aout_buf_mngr.fifo));
        if (freelen <= size)
        {
            printf("overflow\n");
            return NULL;
        }
        gxfifo_produce(&(s_aout_buf_mngr.fifo), size);
        if (size)
        {
            if (s_aout_buf_mngr.call_interval > s_aout_buf_mngr.cur_interval)
                s_aout_buf_mngr.cur_interval++;
            if (s_aout_buf_mngr.call_interval == s_aout_buf_mngr.cur_interval)
            {
                usedlen = gxfifo_len(&(s_aout_buf_mngr.fifo));
                if (usedlen < size) {
                    return NULL;
                }
                if (s_aout_buf_mngr.consumer)
                {
                    if (s_aout_buf_mngr.call_interval)
                    {
                        s_aout_buf_mngr.consumer(gxfifo_rptr(&(s_aout_buf_mngr.fifo)),s_aout_buf_mngr.call_interval*size);
                        gxfifo_consume(&(s_aout_buf_mngr.fifo), s_aout_buf_mngr.call_interval*size);
                    }
                    else
                    {
                        s_aout_buf_mngr.consumer(gxfifo_rptr(&(s_aout_buf_mngr.fifo)),size);
                        gxfifo_consume(&(s_aout_buf_mngr.fifo), size);
                    }
                }
                s_aout_buf_mngr.cur_interval = 0;
            }

        }
        return (void *)(s_aout_buf_mngr.start_addr+gxfifo_wptr(&(s_aout_buf_mngr.fifo)));
    }
    else if (handle == (unsigned int)&s_ain_buf_mngr)
    {
#ifdef AIN_BUFFER_CONTINUITY
        int len = 0;
        freelen = gxfifo_freelen(&(s_ain_buf_mngr.fifo));

        if (freelen <= size)
        {
            return NULL;
        }

        len = gxfifo_user_put(&(s_ain_buf_mngr.fifo),buff,size);
        return (void *)(s_ain_buf_mngr.start_addr + gxfifo_wptr(&(s_ain_buf_mngr.fifo)));
#else
        s_ain_buf_mngr.wr_rd_ptr.wr_ptr = (unsigned int)buff + size;
        if (s_ain_buf_mngr.used_segment_bits & ((1<<((((unsigned int)buff)-s_ain_buf_mngr.start_addr)/s_ain_buf_mngr.call_interval)))){
            //printf("ain overflow\n");
        } else {
            s_ain_buf_mngr.used_segment_bits |= (1<<((((unsigned int)buff)-s_ain_buf_mngr.start_addr)/s_ain_buf_mngr.call_interval));
        }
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
        usedlen = gxfifo_len(&(s_ain_buf_mngr.fifo));
        if (usedlen < size)
        {
            printf("ain underflow\n");
            return NULL;
        }
        avalible_addr = s_ain_buf_mngr.start_addr + gxfifo_rptr(&(s_ain_buf_mngr.fifo));
        gxfifo_consume(&(s_ain_buf_mngr.fifo),size); 
        return avalible_addr;
    }
#else
    if (handle == (unsigned int)&s_ain_buf_mngr)
    {
        if(s_ain_buf_mngr.ain_first_read)
        {
            int cntxt_intva_num = 0;

            cntxt_intva_num = (s_ain_buf_mngr.wr_rd_ptr.wr_ptr - s_audio_in_start_addr) / s_ain_buf_mngr.call_interval;
            if (cntxt_intva_num > 1  && cntxt_intva_num < (AIN_BUFFER_NUM - 2))
                s_ain_buf_mngr.ain_first_read = false;
            else
                return NULL;
        }

        if ((s_ain_buf_mngr.wr_rd_ptr.rd_ptr+size) > (s_ain_buf_mngr.start_addr + s_ain_buf_mngr.call_interval * s_ain_buf_mngr.cur_read_segment+s_ain_buf_mngr.size))
        {
            printf("read no support to leap over 2 segment\n");
            return NULL;
        }

        if (s_ain_buf_mngr.used_segment_bits & (1<<s_ain_buf_mngr.cur_read_segment))
        {
            avalible_addr = (void *)s_ain_buf_mngr.wr_rd_ptr.rd_ptr;
            s_ain_buf_mngr.wr_rd_ptr.rd_ptr += size;
            if (s_ain_buf_mngr.wr_rd_ptr.rd_ptr == 
                    (s_ain_buf_mngr.start_addr + s_ain_buf_mngr.call_interval*s_ain_buf_mngr.cur_read_segment+s_ain_buf_mngr.size))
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
            // printf("ain underflow\n");
            return NULL;
        }
    }
#endif
    return NULL;
}

int AudioBuffConsumerRegister(unsigned int handle,RD_CALLBACK aud_consumer)
{
    if (handle == (unsigned int)&s_aout_buf_mngr)
    {
        s_aout_buf_mngr.consumer = aud_consumer;
    }
    else if (handle == (unsigned int)&s_ain_buf_mngr)
    {
        s_ain_buf_mngr.consumer = aud_consumer;
    }
    else 
        return -1;

    return 0;
}

void AudioBuffConsumeStart(unsigned int handle)
{
    if (handle == (unsigned int)&s_ain_buf_mngr)
    {
        s_ain_buf_mngr.ain_first_read = true;
        s_ain_buf_mngr.wr_rd_ptr.rd_ptr = s_audio_in_start_addr;
        s_ain_buf_mngr.cur_read_segment = 0;
        s_ain_buf_mngr.used_segment_bits = 0xffffffffffffffff;
    }
}

