#include <string.h>
#include <math.h>

#include <vsp/vsp_attr.h>
#include <base/base_printf.h>

IRAM0_TEXT_ATTR int MixAudio(short *in_data, short *out_data, int mic_num, int ref_num, unsigned int sample_num_pre_channel)
{
    float amplitude;
    int channel_num = mic_num + ref_num;
    int all_samples = channel_num * sample_num_pre_channel;
    for (int i = 0; i < all_samples; i += channel_num) {
        amplitude = 0.f;
        for (int j = 0; j < mic_num; j++) {
            amplitude += (float)in_data[i+j] / (float)mic_num;
        }
        *out_data++ = (short)amplitude;
    }
    return 0;
}
