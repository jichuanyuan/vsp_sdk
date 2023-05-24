/* Voice Signal Preprocess
 * Copyright (C) 2001-2021 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_process.c: TOP of VSP algorithm library.
 *
 */

#include <autoconf.h>

#include <xtensa/config/core.h>

#include <stdlib.h>
#include <string.h>
#include <math.h>

#include <vsp_context.h>

#include <base/base_reg.h>
#include <base/base_printf.h>
#include <base/base_mcu.h>
#include <base/base_snpu.h>

#include <vsp/vsp_process.h>
#include <vsp/vsp_helper.h>

#include <vsp_param.h>

typedef struct {
    SAMPLE          *buff_addr;
    unsigned int    buff_size;
    SAMPLE          *cur_addr;
    SAMPLE          *priv_addr;
    unsigned short   w_offset;
    unsigned short   r_offset;
    SAMPLE          *Q_buf_L;
    SAMPLE          *Q_buf_R;
    unsigned char   onoff;
    unsigned char   channel;
    unsigned char   init;
} UAC_DOWN_HANDLE;
static UAC_DOWN_HANDLE s_uac_d_handle = {0};


int UacDownInit(unsigned char *addr, unsigned int size, unsigned char channel)
{
    if (!addr || !size || channel > 2) {
        printf("UacDownState Error 0x%x %d %d\n", addr, size, channel);
        return -1;
    }

    s_uac_d_handle.buff_addr = (SAMPLE *)addr;
    s_uac_d_handle.buff_size = size;
    s_uac_d_handle.channel   = channel;
    s_uac_d_handle.priv_addr = (SAMPLE *)addr;

    s_uac_d_handle.w_offset = 0;
    s_uac_d_handle.r_offset = 0;
    s_uac_d_handle.onoff    = 0;
    s_uac_d_handle.init     = 1;

    s_uac_d_handle.Q_buf_L = (SAMPLE *)malloc(size / channel * 2);
    s_uac_d_handle.Q_buf_R = (SAMPLE *)malloc(size / channel * 2);
    if (!s_uac_d_handle.Q_buf_L || ! s_uac_d_handle.Q_buf_R) {
        printf("UacDownState malloc Error line:%d\n", __LINE__);
    }
    printf("LL 0x%x 0x%x\n", s_uac_d_handle.Q_buf_L, s_uac_d_handle.Q_buf_L + s_uac_d_handle.buff_size / s_uac_d_handle.channel * 2 / sizeof(SAMPLE));
    printf("RR 0x%x 0x%x\n", s_uac_d_handle.Q_buf_R,  s_uac_d_handle.Q_buf_R + s_uac_d_handle.buff_size / s_uac_d_handle.channel * 2 / sizeof(SAMPLE));
    return 0;
}
int UacDownDataSave(unsigned char *r_addr, unsigned char onoff)
{
    if (s_uac_d_handle.init == 0)
        return 0;

    s_uac_d_handle.cur_addr = (SAMPLE *)r_addr;
    SAMPLE *src_addr        = s_uac_d_handle.priv_addr;
    int     src_len         = 0;
    int     src_buf_len     = s_uac_d_handle.buff_size / sizeof(SAMPLE);
    SAMPLE *src_addr_end    = s_uac_d_handle.cur_addr;
    SAMPLE *src_buf_end     = (s_uac_d_handle.buff_addr + src_buf_len);

    SAMPLE *dest_addr_L     = s_uac_d_handle.Q_buf_L + s_uac_d_handle.w_offset;
    SAMPLE *dest_addr_R     = s_uac_d_handle.Q_buf_R + s_uac_d_handle.w_offset;
    int     dest_len        = 0;
    int     dest_buf_len    = s_uac_d_handle.buff_size / s_uac_d_handle.channel * 2 / sizeof(SAMPLE);
    SAMPLE *dest_end_L      = s_uac_d_handle.Q_buf_L + dest_buf_len;
    SAMPLE *dest_end_R      = s_uac_d_handle.Q_buf_R + dest_buf_len;

    xthal_dcache_region_invalidate(src_addr_end - src_buf_len, src_buf_len * sizeof(SAMPLE));

    if (s_uac_d_handle.r_offset > s_uac_d_handle.w_offset) {
        dest_len = s_uac_d_handle.r_offset - s_uac_d_handle.w_offset;
    } else {
        dest_len = dest_buf_len - (s_uac_d_handle.w_offset - s_uac_d_handle.r_offset);
    }
    if (src_addr <= src_addr_end) {
        src_len = src_addr_end - src_addr;
    } else {
        src_len = src_buf_len - (src_addr - src_addr_end);
    }

    if (src_len / s_uac_d_handle.channel > dest_len) {
        printf("Save UAC D data Error %d-%d=%d\n", src_len , dest_len, src_len - dest_len);
    }

    if (onoff) {
        while(1) {
            *dest_addr_L = *(src_addr); src_addr += 1;
            *dest_addr_R = *(src_addr); src_addr += 1;
            // 目标空间写指针回头
            dest_addr_L += 1; if (dest_addr_L >= dest_end_L) dest_addr_L = dest_end_L - dest_buf_len;
            dest_addr_R += 1; if (dest_addr_R >= dest_end_R) dest_addr_R = dest_end_R - dest_buf_len;
            --dest_len;

            if (src_addr >= src_buf_end) // 源数据读指针回头
                src_addr = src_buf_end - src_buf_len;

            if (src_addr == src_addr_end) { // 源数据耗尽
                s_uac_d_handle.w_offset = (s_uac_d_handle.w_offset + src_len / s_uac_d_handle.channel) % dest_buf_len;
                s_uac_d_handle.priv_addr = src_addr;
                break;
            }

            if (dest_len == 0) { // 目标空间耗尽
                s_uac_d_handle.w_offset = (s_uac_d_handle.r_offset + dest_buf_len) % dest_buf_len;
                s_uac_d_handle.priv_addr =  src_addr;
                break;
            }
        }
    }

    xthal_dcache_region_writeback(dest_end_L - dest_buf_len, dest_buf_len * sizeof(SAMPLE));
    xthal_dcache_region_writeback(dest_end_R - dest_buf_len, dest_buf_len * sizeof(SAMPLE));
    return 0;
}

int UacDownDataPut2SPK(VSP_CONTEXT *context)
{
    SAMPLE *src_addr_L     = s_uac_d_handle.Q_buf_L + s_uac_d_handle.r_offset;
    SAMPLE *src_addr_R     = s_uac_d_handle.Q_buf_R + s_uac_d_handle.r_offset;
    int     src_len        = 0;
    int     src_buf_len    = s_uac_d_handle.buff_size / s_uac_d_handle.channel * 2 / sizeof(SAMPLE);
    SAMPLE *src_end_L      = s_uac_d_handle.Q_buf_L + src_buf_len;
    SAMPLE *src_end_R      = s_uac_d_handle.Q_buf_R + src_buf_len;

    xthal_dcache_region_invalidate(src_end_L - src_buf_len, src_buf_len * sizeof(SAMPLE));
    xthal_dcache_region_invalidate(src_end_R - src_buf_len, src_buf_len * sizeof(SAMPLE));

    VSP_CONTEXT_HEADER *ctx_header = context->ctx_header;
    int frame_length               = ctx_header->frame_length * ctx_header->sample_rate / 1000;
    int context_sample_num         = frame_length * ctx_header->frame_num_per_context;
    int spk_num = ctx_header->spk_num;
    short *spk_buffer[2];

    for (int i = 0; i < spk_num; i++) {
        spk_buffer[i] = VspProcessGetSpkFrame(context,i,0);
    }

    if (s_uac_d_handle.w_offset > s_uac_d_handle.r_offset) {
        src_len = s_uac_d_handle.w_offset - s_uac_d_handle.r_offset;
    } else {
        src_len = src_buf_len - s_uac_d_handle.r_offset + s_uac_d_handle.w_offset;
    }

    for (int i = 0; i < spk_num; ++i) {
        SAMPLE *src_addr = NULL;
        if (i) src_addr = src_addr_R;
        else   src_addr = src_addr_L;

        for(int j = 0; j < context_sample_num; ++j) {
            if (j < src_len) {
                *(spk_buffer[i] + j) = *(src_addr); src_addr += 1;
                if (i && src_addr >= src_end_R)
                    src_addr = src_end_R - src_buf_len;
                if (!i && src_addr >= src_end_L)
                    src_addr = src_end_L - src_buf_len;
            } else {
                *(spk_buffer[i] + j) = 0;
            }
        }
        xthal_dcache_region_writeback(spk_buffer[i], context_sample_num * sizeof(SAMPLE));
    }
    if (src_len >= context_sample_num)
        s_uac_d_handle.r_offset = (s_uac_d_handle.r_offset + context_sample_num) % src_buf_len;
    else {
        s_uac_d_handle.r_offset = s_uac_d_handle.w_offset;
        printf("UAC 2 SPK miss %d %d\n", src_len, context_sample_num);
    }
    return 0;
}

int UacDownDataDone()
{
    if (s_uac_d_handle.Q_buf_L)
        free(s_uac_d_handle.Q_buf_L);
    if (s_uac_d_handle.Q_buf_R)
        free(s_uac_d_handle.Q_buf_R);

    return 0;
}

