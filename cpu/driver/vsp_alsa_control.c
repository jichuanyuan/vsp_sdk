/* Voice Signal Preprocess
 * Copyright (C) 1991-2017 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_alsa_control.c: VSP ALSA Control Interface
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

#include "vsp_alsa_control.h"

static int vsp_alsa_control_volume_info(struct snd_kcontrol *kcontrol,
                                        struct snd_ctl_elem_info *uinfo)
{
    uinfo->type  = SNDRV_CTL_ELEM_TYPE_INTEGER;
    uinfo->count = 1;

    //api: by driver get uinfo->value.integer.min, uinfo->value.integer.max
    LogFormat(INFO, "%s:%d %s\n", __FILE__, __LINE__, __FUNCTION__);
    return 0;
}

static int vsp_alsa_control_volume_get(struct snd_kcontrol *kcontrol,
                                       struct snd_ctl_elem_value *ucontrol)
{
    //api: get currnet hardware volume
    LogFormat(INFO, "%s:%d %s\n", __FILE__, __LINE__, __FUNCTION__);
    return 0;
}

static int vsp_alsa_control_volume_put(struct snd_kcontrol *kcontrol,
                                       struct snd_ctl_elem_value *ucontrol)
{
    //api: set volume to hardware
    LogFormat(INFO, "%s:%d %s\n", __FILE__, __LINE__, __FUNCTION__);
    return 0;
}

static int vsp_alsa_control_switch_info(struct snd_kcontrol *kcontrol,
                                        struct snd_ctl_elem_info *uinfo)
{
    uinfo->type  = SNDRV_CTL_ELEM_TYPE_BOOLEAN;
    uinfo->count = 1;
    uinfo->value.integer.min = 0;
    uinfo->value.integer.max = 1;

    LogFormat(INFO, "%s:%d %s\n", __FILE__, __LINE__, __FUNCTION__);
    return 0;
}

static int vsp_alsa_control_switch_get(struct snd_kcontrol *kcontrol,
                                       struct snd_ctl_elem_value *ucontrol)
{
    //api: get hardware mute status
    LogFormat(INFO, "%s:%d %s\n", __FILE__, __LINE__, __FUNCTION__);
    return 0;
}

static int vsp_alsa_control_switch_put(struct snd_kcontrol *kcontrol,
                                       struct snd_ctl_elem_value *ucontrol)
{
    //api: set mute hardware
    LogFormat(INFO, "%s:%d %s\n", __FILE__, __LINE__, __FUNCTION__);
    return 0;
}

#define VSP_ALSA_CONTROL_VOLUME(xiface, xname, xindex, xvalue) { \
    .iface = xiface, \
    .access = SNDRV_CTL_ELEM_ACCESS_READWRITE, \
    .name = xname, \
    .index = xindex, \
    .info = vsp_alsa_control_volume_info, \
    .get = vsp_alsa_control_volume_get, \
    .put = vsp_alsa_control_volume_put, \
    .private_value = xvalue, \
}

#define VSP_ALSA_CONTROL_SWITCH(xiface, xname, xindex, xvalue) { \
    .iface = xiface, \
    .access = SNDRV_CTL_ELEM_ACCESS_READWRITE, \
    .name = xname,   \
    .index = xindex, \
    .info = vsp_alsa_control_switch_info, \
    .get = vsp_alsa_control_switch_get, \
    .put = vsp_alsa_control_switch_put, \
    .private_value = xvalue, \
}

static struct snd_kcontrol_new vsp_alsa_controls[] = {
    //api: if you have multi sub device, you can decise by private_data
    VSP_ALSA_CONTROL_VOLUME(SNDRV_CTL_ELEM_IFACE_CARD,   "PCM0C Capture Volume (DB)",     0, 0),
    VSP_ALSA_CONTROL_SWITCH(SNDRV_CTL_ELEM_IFACE_CARD,   "PCM0C Capture Mute (on/off)",   0, 0),
};

int vsp_alsa_control_new(struct snd_card *card)
{
    unsigned int idx;

    strcpy(card->mixername, "Alsa Vsp  Mixer");

    for (idx = 0; idx < ARRAY_SIZE(vsp_alsa_controls); idx++) {
        int err = snd_ctl_add(card, snd_ctl_new1(&vsp_alsa_controls[idx], (void*)card));
        if (err < 0) {
            return err;
        }
    }
    
    return 0;
}
