/* Voice Signal Preprocess
 * Copyright (C) 1991-2017 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_alsa_pcm.c: ALSA PCM Capture Implement
 *
 */

#include <autoconf.h>

#include <linux/init.h>
#include <linux/err.h>
#include <linux/platform_device.h>
#include <linux/module.h>
#include <linux/jiffies.h>
#include <linux/slab.h>
#include <linux/time.h>
#include <linux/wait.h>
#include <linux/hrtimer.h>
#include <linux/math64.h>

#include <sound/core.h>
#include <sound/pcm.h>
#include <sound/pcm_params.h>
#include <sound/control.h>
#include <sound/tlv.h>
#include <sound/rawmidi.h>
#include <sound/info.h>
#include <sound/initval.h>

#include "common/log.h"
#include "common/osdep.h"

#include "vsp_alsa_pcm.h"
#include "vsp_core.h"

static struct snd_pcm_hardware vsp_alsa_pcm_capture = {
	.info               = (SNDRV_PCM_INFO_INTERLEAVED),
                            //SNDRV_PCM_INFO_MMAP |SNDRV_PCM_INFO_MMAP_VALID
	.formats            = SNDRV_PCM_FMTBIT_S16_LE,
	.rates              = SNDRV_PCM_RATE_16000,
	.rate_min           = 16000,
	.rate_max           = 16000,
	.channels_min       = 1,
	.channels_max       = 1,
	.buffer_bytes_max   = (64*1024),
	.period_bytes_min   = 1024 * 2, // 256 * 2 * 2
	.period_bytes_max   = 1024 * 2,
	.periods_min        = 32,
	.periods_max        = 32,  // 256 * 2
	.fifo_size          = 0,
};

static struct snd_pcm *vsp_alsa_pcm = NULL;
static unsigned long s_offset = 0;
static short *s_buffer = NULL;
static int buffer_size;

//=================================================================================================

static void _VspAlsaPcmCallback(void *private_data)
{
    //LogFormat(INFO, "%s:%d %s\n", __FILE__, __LINE__, __FUNCTION__);
    snd_pcm_period_elapsed(private_data);
}

//=================================================================================================

#define HW_DEBUG(field) printk("runtime->hw." #field "=%d\n", runtime->hw.field)

static int vsp_alsa_pcm_open(struct snd_pcm_substream *substream)
{
	struct snd_pcm_runtime *runtime = substream->runtime;

    LogFormat(INFO, "%s:%d %s\n", __FILE__, __LINE__, __FUNCTION__);
    runtime->private_data = VspCoreOpenHandle();
    if (runtime->private_data) {
        VMB_MC_MCU_INFO info;
        VspCoreGetRawInfo(runtime->private_data, &info);
        // sample rate
        vsp_alsa_pcm_capture.rate_min = vsp_alsa_pcm_capture.rate_max = info.sample_rate;
        vsp_alsa_pcm_capture.channels_min = vsp_alsa_pcm_capture.channels_max = info.mic_num + 1;
        vsp_alsa_pcm_capture.periods_min = vsp_alsa_pcm_capture.periods_max = info.frame_length * info.frame_num_per_context;
        vsp_alsa_pcm_capture.period_bytes_min = vsp_alsa_pcm_capture.period_bytes_max = vsp_alsa_pcm_capture.periods_min * info.sample_rate * sizeof(short) * vsp_alsa_pcm_capture.channels_min / 1000;
        vsp_alsa_pcm_capture.buffer_bytes_max = vsp_alsa_pcm_capture.period_bytes_max * info.frame_num * vsp_alsa_pcm_capture.channels_min;
        runtime->hw = vsp_alsa_pcm_capture;
        HW_DEBUG(buffer_bytes_max);
        HW_DEBUG(channels_max);
        return 0;
    }

	return -1;
}

static int vsp_alsa_pcm_close(struct snd_pcm_substream *substream)
{
	struct snd_pcm_runtime *runtime = substream->runtime;

    LogFormat(INFO, "%s:%d %s\n", __FILE__, __LINE__, __FUNCTION__);
    if (runtime->private_data) {
        VspCoreUnregisterCallback(_VspAlsaPcmCallback);
        VspCoreCloseHandle(runtime->private_data);
    }

	return 0;
}

static int vsp_alsa_pcm_hw_params(struct snd_pcm_substream *substream,
                                  struct snd_pcm_hw_params *hw_params)
{
    struct snd_pcm_runtime *runtime = substream->runtime;

    LogFormat(INFO, "%s:%d %s\n", __FILE__, __LINE__, __FUNCTION__);

    if (runtime->private_data){
        if (params_rate(hw_params) != vsp_alsa_pcm_capture.rate_max)
            return -1;

        if (params_channels(hw_params) != vsp_alsa_pcm_capture.channels_max)
            return -1;

        if (params_format(hw_params) != SNDRV_PCM_FORMAT_S16_LE)
            return -1;

        if (params_access(hw_params) != SNDRV_PCM_ACCESS_RW_INTERLEAVED)
            return -1;

        if (s_buffer)
            kfree(s_buffer);
        s_buffer = kmalloc(vsp_alsa_pcm_capture.period_bytes_max, GFP_KERNEL);
        if (!s_buffer)
            return -1;

        buffer_size = params_buffer_size(hw_params);

        return 0;
    }

	// api buffer size: params_buffer_bytes(hw_params);
	// api buffer periods: params_periods(hw_params);
	// api buffer period size: params_period_size(hw_params);

	return -1;
}

int vsp_alsa_pcm_hw_free(struct snd_pcm_substream *substream)
{
    LogFormat(INFO, "%s:%d %s\n", __FILE__, __LINE__, __FUNCTION__);
    if (s_buffer) {
        kfree(s_buffer);
        s_buffer = NULL;
    }
	return 0;
}

static int vsp_alsa_pcm_prepare(struct snd_pcm_substream *substream)
{
    LogFormat(INFO, "%s:%d %s\n", __FILE__, __LINE__, __FUNCTION__);
    VspCoreRegisterCallback(_VspAlsaPcmCallback, substream);
    s_offset = VspCoreGetCurrentPosition(substream->runtime->private_data);
	return 0;
}

static int vsp_alsa_pcm_trigger(struct snd_pcm_substream *substream, int cmd)
{
	int ret = 0;

    struct snd_pcm_runtime *runtime = substream->runtime;

    LogFormat(INFO, "%s(%p, %d)\n", __FUNCTION__, substream, cmd);

	//api: operate hardware
	switch (cmd) {
	case SNDRV_PCM_TRIGGER_START:
        VspCoreSwitchMode(runtime->private_data, VSP_IOC_MODE_ACTIVE);
        s_offset = VspCoreGetCurrentPosition(substream->runtime->private_data);
		break;
	case SNDRV_PCM_TRIGGER_RESUME:
		break;
	case SNDRV_PCM_TRIGGER_DRAIN:
		break;
	case SNDRV_PCM_TRIGGER_STOP:

		break;
	case SNDRV_PCM_TRIGGER_SUSPEND:
		break;
	case SNDRV_PCM_TRIGGER_PAUSE_PUSH:
	case SNDRV_PCM_TRIGGER_PAUSE_RELEASE:
		break;
	default:
		break;
	}

	return ret;
}

static snd_pcm_uframes_t vsp_alsa_pcm_pointer(struct snd_pcm_substream *substream)
{
	struct snd_pcm_runtime *runtime = substream->runtime;
	unsigned int pos = (VspCoreGetCurrentPosition(runtime->private_data) - s_offset) * vsp_alsa_pcm_capture.period_bytes_max;

	//api: alsa system get current write pos

    pos = bytes_to_frames(runtime, pos) % buffer_size; // 样点数
    //LogFormat(INFO, "%s, pos = %d\n",  __FUNCTION__, pos);

    return pos;
}

static int vsp_alsa_pcm_mmap(struct snd_pcm_substream *substream,
	struct vm_area_struct *vma)
{
    LogFormat(INFO, "%s:%d %s\n", __FILE__, __LINE__, __FUNCTION__);
	return 0;
}

static int vsp_alsa_pcm_copy(struct snd_pcm_substream *substream, int channel,
                             snd_pcm_uframes_t pos, void __user *buf, snd_pcm_uframes_t frames)
{
    //frame 样点数
    //pos 开始的样点数
	struct snd_pcm_runtime *runtime = substream->runtime;
	//int len = frames_to_bytes(runtime, frames);
    VSP_CONTEXT context;
    short *input_buffer[8] = {NULL};
    int i, j;
    short *output_buffer = s_buffer;

    //LogFormat(INFO, "%s(%p, %d, %d, %p, %d)->%d\n", __FUNCTION__, substream, channel, pos, buf, frames, len);
	//api: read data, pos: read offset, buf: dst buffer, frames: get bytes frames_to_bytes
    VspCoreGetRawContext(runtime->private_data, &context);
    for (i = 0; i < vsp_alsa_pcm_capture.channels_max - 1; i++) {
        input_buffer[i] = VspCoreGetMicBuffer(&context, i);
    }
    input_buffer[i] = gx_phys_to_virt((unsigned long)context.out_buffer);

    for (j = 0; j < vsp_alsa_pcm_capture.periods_max * vsp_alsa_pcm_capture.rate_max / 1000; j++) {
        for (i = 0; i < vsp_alsa_pcm_capture.channels_max; i++) {
            *output_buffer = *input_buffer[i];
            output_buffer++;
            input_buffer[i]++;
        }
    }

    gx_copy_to_user(buf, s_buffer, vsp_alsa_pcm_capture.period_bytes_max);
	return vsp_alsa_pcm_capture.period_bytes_max;
}

static int vsp_alsa_pcm_silence(struct snd_pcm_substream *substream,
                                int channel, snd_pcm_uframes_t pos,
                                snd_pcm_uframes_t count)
{
    LogFormat(INFO, "%s:%d %s\n", __FILE__, __LINE__, __FUNCTION__);
	return 0;
}

static struct page *vsp_alsa_pcm_page(struct snd_pcm_substream *substream,
                                      unsigned long offset)
{
    LogFormat(INFO, "%s:%d %s\n", __FILE__, __LINE__, __FUNCTION__);
	return 0;
}

static struct snd_pcm_ops vsp_alsa_pcm_ops = {
	.open       = vsp_alsa_pcm_open,
	.close      = vsp_alsa_pcm_close,
	.ioctl      = snd_pcm_lib_ioctl,
	.hw_params  = vsp_alsa_pcm_hw_params,
	.hw_free    = vsp_alsa_pcm_hw_free,
	.prepare    = vsp_alsa_pcm_prepare,
	.trigger    = vsp_alsa_pcm_trigger,
	.pointer    = vsp_alsa_pcm_pointer,
	.mmap       = vsp_alsa_pcm_mmap,
	.copy       = vsp_alsa_pcm_copy,
	.silence    = vsp_alsa_pcm_silence,
	.page       = vsp_alsa_pcm_page,
};

//=================================================================================================

int VspAlsaPcmInit(struct snd_card *card)
{
	struct snd_pcm *pcm;
	int ret;

	ret = snd_pcm_new(card, "vsp_alsa-PCM", 0, 0, 1, &pcm);
	if (ret)
		goto out;

	snd_pcm_set_ops(pcm, SNDRV_PCM_STREAM_CAPTURE, &vsp_alsa_pcm_ops);

	vsp_alsa_pcm = pcm;
	ret = 0;

 out:
	return ret;
}

int VspAlsaPcmDone(void)
{

    return 0;
}

int VspAlsaPcmSuspend(void)
{
	snd_pcm_suspend_all(vsp_alsa_pcm);
	return 0;
}

int VspAlsaPcmResume(void)
{
	//hw resume
	return 0;
}
