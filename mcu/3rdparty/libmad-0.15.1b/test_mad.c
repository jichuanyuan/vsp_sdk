/*
 * libmad - MPEG audio decoder library
 * Copyright (C) 2000-2004 Underbit Technologies, Inc.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 * $Id: minimad.c,v 1.4 2004/01/23 09:41:32 rob Exp $
 */

# include <stdio.h>
# include <unistd.h>

# include "mad.h"
#include <driver/audio_out.h>
#include "base_addr.h"

/*
 * This is a private message structure. A generic pointer to this structure
 * is passed to each of the callback functions. Put here any data you need
 * to access from within the callbacks.
 */

struct buffer {
    unsigned char const *start;
    unsigned long length;
    unsigned int offset;
    unsigned int step;
};

/*
 * This is the input callback. The purpose of this callback is to (re)fill
 * the stream buffer which is to be decoded. In this example, an entire file
 * has been mapped into memory, so we just call mad_stream_buffer() with the
 * address and length of the mapping. When this callback is called a second
 * time, we are finished decoding.
 */

static unsigned short tmp[1024*45] __attribute__((aligned(8)));
unsigned int mp3_length   = 0;
unsigned int decode_mp3_length   = 0;
unsigned int music_length   = 0;
unsigned int sample_rate    = 0;

#if 1
static
enum mad_flow input(void *data,
        struct mad_stream *stream)
{
    int ret = 0;
    int unproc_data_len = 0;
    struct buffer *buffer = data;

    printf ("addr:%x, len: %d, offset: %d, step: %d\n", buffer->start, buffer->length, buffer->offset, buffer->step);

    if ((buffer->offset + buffer->step) < buffer->length) {
        unproc_data_len = stream->bufend - stream->next_frame;
        printf ("unproc_data_len: %d\n", unproc_data_len);
        mad_stream_buffer(stream, buffer->start + buffer->offset - unproc_data_len, buffer->step);
        buffer->offset += buffer->step - unproc_data_len;
        ret = MAD_FLOW_CONTINUE;
    } else {
        ret = MAD_FLOW_STOP;
    }

    return ret;
}
#else

    static
enum mad_flow input(void *data,
        struct mad_stream *stream)
{
    struct buffer *buffer = data;

    if (!buffer->length)
        return MAD_FLOW_STOP;

    mad_stream_buffer(stream, buffer->start, buffer->length);

    buffer->length = 0;

    return MAD_FLOW_CONTINUE;
}

#endif
/*
 * The following utility routine performs simple rounding, clipping, and
 * scaling of MAD's high-resolution samples down to 16 bits. It does not
 * perform any dithering or noise shaping, which would be recommended to
 * obtain any exceptional audio quality. It is therefore not recommended to
 * use this routine if high-quality output is desired.
 */

static inline
signed int scale(mad_fixed_t sample)
{
    /* round */
    sample += (1L << (MAD_F_FRACBITS - 16));

    /* clip */
    if (sample >= MAD_F_ONE)
        sample = MAD_F_ONE - 1;
    else if (sample < -MAD_F_ONE)
        sample = -MAD_F_ONE;

    /* quantize */
    return sample >> (MAD_F_FRACBITS + 1 - 16);
}

/*
 * This is the output callback function. It is called after each frame of
 * MPEG audio data has been completely decoded. The purpose of this callback
 * is to output (or play) the decoded PCM audio.
 */
    static
enum mad_flow output(void *data,
        struct mad_header const *header,
        struct mad_pcm *pcm)
{
    unsigned int nchannels, nsamples;
    mad_fixed_t const *left_ch, *right_ch;

    /* pcm->samplerate contains the sampling frequency */

    nchannels = pcm->channels;
    nsamples  = pcm->length;
    left_ch   = pcm->samples[0];
    right_ch  = pcm->samples[1];

    sample_rate    = pcm->samplerate;
#if 1
    //printf ("%d, %d\n", sample_rate, nchannels);
    while (nsamples--) {
        signed int sample;

        /* output sample(s) in 16-bit signed little-endian PCM */

        tmp[music_length] = scale(*left_ch++);
        music_length++;

        if (nchannels == 2) {
            sample = scale(*right_ch++);
            //putc((sample >> 0) & 0xff);
            //putc((sample >> 8) & 0xff);
        }
    }
#endif

    return MAD_FLOW_CONTINUE;
}

/*
 * This is the error callback function. It is called whenever a decoding
 * error occurs. The error is indicated by stream->error; the list of
 * possible MAD_ERROR_* errors can be found in the mad.h (or stream.h)
 * header file.
 */

    static
enum mad_flow error(void *data,
        struct mad_stream *stream,
        struct mad_frame *frame)
{
    struct buffer *buffer = data;
#if 0
    printf("[%s] decoding error 0x%04x (%s) at byte offset %u\n",
            __FUNCTION__, 
            stream->error, mad_stream_errorstr(stream),
            stream->this_frame - buffer->start);
#endif
    /* return MAD_FLOW_BREAK here to stop decoding (and propagate an error) */

    return MAD_FLOW_CONTINUE;
}

/*
 * This is the function called by main() above to perform all the decoding.
 * It instantiates a decoder object and configures it with the input,
 * output, and error callback functions above. A single call to
 * mad_decoder_run() continues until a callback function returns
 * MAD_FLOW_STOP (to stop decoding) or MAD_FLOW_BREAK (to stop decoding and
 * signal an error).
 */

int decode(unsigned char const *start, unsigned long length)
{
    struct buffer buffer;
    struct mad_decoder decoder;
    int result;

    /* initialize our private message structure */

    buffer.start  = start;
    buffer.length = length;
    buffer.offset = 0;
    buffer.step = 2048;

    /* configure input, output, and error functions */

    music_length = 0;
    mad_decoder_init(&decoder, &buffer,
            input, 0 /* header */, 0 /* filter */, output,
            error, 0 /* message */);

    /* start decoding */

    result = mad_decoder_run(&decoder, MAD_DECODER_MODE_SYNC);

    unsigned short channel_type = 0;
    AUDIO_OUT_BUFFER_CONFIG buffer_config = {
        .sample_rate  = AUDIO_OUT_SAMPLE_RATE_44100,
        .channel_type = AUDIO_OUT_CHANNEL_MONO,
        .buffer_addr  = 0,
        .buffer_size  = music_length,
        .play_callback = 0 
    };
    //buffer_config.sample_rate  = sample_rate;
    music_length = music_length*2;
    buffer_config.channel_type = (AUDIO_OUT_CHANNEL_TYPE)channel_type;
    buffer_config.buffer_addr  = (const short *)MCU_TO_DEV(tmp);
    buffer_config.buffer_size  = music_length;
    AudioOutInit(0, &buffer_config);
    AudioOutSetVolume(AUDIO_OUT_ROUTE_BUFFER, 10);
    AudioOutPlay(AUDIO_OUT_ROUTE_BUFFER, 0, music_length);

    /* release the decoder */

    mad_decoder_finish(&decoder);

    return result;
}

#include "ai_mp3.h"
#include "yihuaxian_mp3.h"
#include "yihuaxian_320bps_mp3.h"
extern int decode(unsigned char const *start, unsigned long length);
extern unsigned char ai_mp3[];
extern unsigned int ai_mp3_len;
extern unsigned char yihuaxian_mp3[];
extern unsigned int yihuaxian_mp3_len;
extern unsigned char yihuaxian_320bps_mp3[];
extern unsigned int yihuaxian_320bps_mp3_len;
static unsigned char heap_tmp[1024*100];
void test_play_mp3(void)
{
    //    heap_init(&heap_tmp[0], sizeof(heap_tmp));
    long long end_us = 0;
    long long start_us = get_time_us();
    //decode(yihuaxian_320bps_mp3, yihuaxian_320bps_mp3_len);
    //decode(yihuaxian_mp3, yihuaxian_mp3_len);
    decode(ai_mp3, ai_mp3_len);
    end_us = get_time_us();
    printf("mp3 decode use %llu(us)\n", end_us - start_us);
    //    decode(ai_mp3, ai_mp3_len);
}
