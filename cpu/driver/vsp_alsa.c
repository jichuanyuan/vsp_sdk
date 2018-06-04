/* Voice Signal Preprocess
 * Copyright (C) 1991-2017 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_alsa.c: VSP ALSA Device
 *
 */

#include <linux/init.h>
#include <linux/io.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/of_device.h>
#include <linux/platform_device.h>

#include <sound/core.h>
#include <sound/pcm.h>
#include <sound/initval.h>

#include "vsp_alsa_pcm.h"
#include "vsp_alsa_control.h"


int VspAlsaInit()
{
    result = snd_card_new(&pdev->dev, SNDRV_DEFAULT_IDX1, SNDRV_DEFAULT_STR1,
                          THIS_MODULE, 0, &s_dev_data.snd_card);
    if (result) {
        LogFormat(ERROR, "Failed to create ALSA soundcard! %s %d\n", __FILE__, __LINE__);
        break;
    }

    result = vsp_alsa_pcm_new(s_dev_data.snd_card);
    if (result) {
        LogFormat(ERROR, "Failed to create ALSA PCM Device! %s %d\n", __FILE__, __LINE__);
        break;
    }

    result = vsp_alsa_control_new(s_dev_data.snd_card);
    if (result) {
        LogFormat(ERROR, "Failed to create ALSA Controller Device! %s %d\n", __FILE__, __LINE__);
        break;
    }

    snprintf(s_dev_data.snd_card->driver, sizeof(s_dev_data.snd_card->driver), "%s", pdev->dev.driver->name);
    snprintf(s_dev_data.snd_card->shortname, sizeof(s_dev_data.snd_card->shortname), "%s", pdev->dev.driver->name);
    snprintf(s_dev_data.snd_card->longname,  sizeof(s_dev_data.snd_card->longname),  "%s, %s", "NationalChip", pdev->dev.driver->name);

    result = snd_card_register(s_dev_data.snd_card);
    if (result) {
        LogFormat(ERROR, "Failed to Register ALSA PCM Device! %s %d\n", __FILE__, __LINE__);
        break;
    }
}

int VspAlsaDone()
{

}

int VspAlsaSuspend()
{

}

int VspAlsaResume()
{

}
