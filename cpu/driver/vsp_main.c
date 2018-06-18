/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 *
 * vsp_dev.c: VSP device driver
 *
 */

#include <autoconf.h>

#include <linux/version.h>
#include <linux/module.h>
#include <linux/init.h>
#include <linux/ioctl.h>
#include <linux/cdev.h>
#include <linux/fs.h>
#include <linux/poll.h>
#include <linux/mutex.h>
#include <linux/interrupt.h>

#include <linux/kthread.h>
#include <linux/delay.h>
#include <linux/platform_device.h>

#include <sound/core.h>
#include <sound/pcm.h>
#include <sound/initval.h>

#include <vsp_context.h>

#include "common/osdep.h"
#include "common/log.h"

#include "vsp_core.h"
#include "vsp_cdev.h"
#include "vsp_alsa_pcm.h"
#include "vsp_alsa_control.h"
#include "vsp_i2c.h"

typedef struct {
    int                 irq;
    void __iomem       *regs;
    struct snd_card    *snd_card;
    struct snd_pcm     *snd_pcm;
} DEV_PRIV;

#ifdef CONFIG_CPU_DRV_ENABLE_ALSA
static DEV_PRIV s_dev_data = {0,};
#endif

static int _VspPlatformRemove(struct platform_device *pdev)
{
#ifdef CONFIG_CPU_DRV_ENABLE_ALSA
    VspAlsaPcmDone();
    if (s_dev_data.snd_card) {
        snd_card_free(s_dev_data.snd_card);
        s_dev_data.snd_card = NULL;
    }
#endif

#ifdef CONFIG_CPU_DRV_ENABLE_I2C_BRIDGE
    VspI2cDone();
#endif

    VspCdevDone();
    VspCoreDone();

    return 0;
}

static int _VspPlatformProbe(struct platform_device *pdev)
{
    int result = -1;

    result = VspCoreInit(pdev);
    if (result) {
        LogFormat(ERROR, "VspCoreInit Failed! [%s:%d]\n", __FILE__, __LINE__);
        goto FAIL;
    }

    /* Create VSP cdev interface */
    VspCdevInit();

#ifdef CONFIG_CPU_DRV_ENABLE_I2C_BRIDGE
    VspI2cInit();
#endif

#ifdef CONFIG_CPU_DRV_ENABLE_ALSA

    result = snd_card_new(&pdev->dev, SNDRV_DEFAULT_IDX1, SNDRV_DEFAULT_STR1,
                          THIS_MODULE, 0, &s_dev_data.snd_card);
    if (result) {
        LogFormat(ERROR, "Failed to create ALSA Sound Card! %s %d\n", __FILE__, __LINE__);
        goto FAIL;
    }

    result = VspAlsaPcmInit(s_dev_data.snd_card);
    if (result) {
        LogFormat(ERROR, "Failed to create ALSA PCM Device! %s %d\n", __FILE__, __LINE__);
        goto FAIL;
    }

//    result = vsp_alsa_control_new(s_dev_data.snd_card);
//    if (result) {
//        LogFormat(ERROR, "Failed to create ALSA Controller Device! %s %d\n", __FILE__, __LINE__);
//        goto FAIL;
//    }

    snprintf(s_dev_data.snd_card->driver, sizeof(s_dev_data.snd_card->driver), "%s", pdev->dev.driver->name);
    snprintf(s_dev_data.snd_card->shortname, sizeof(s_dev_data.snd_card->shortname), "%s", pdev->dev.driver->name);
    snprintf(s_dev_data.snd_card->longname,  sizeof(s_dev_data.snd_card->longname),  "%s, %s", "NationalChip", pdev->dev.driver->name);

    result = snd_card_register(s_dev_data.snd_card);
    if (result) {
        LogFormat(ERROR, "Failed to register ALSA Sound Card! %s %d\n", __FILE__, __LINE__);
        goto FAIL;
    }

#endif

    LogFormat(INFO, "Succeed to initialize the VSP!\n");
    return 0;

FAIL:
    // Clean up when fault
    _VspPlatformRemove(pdev);
    return -1;
}

static void _VspPlatformShutdown(struct platform_device *pdev)
{
    //printk("%s\n", __FUNCTION__);
    VspCoreShutdown();
}

static int _VspPlatformSuspend(struct platform_device *pdev, pm_message_t state)
{
#ifdef CONFIG_CPU_DRV_ENABLE_ALSA
    snd_power_change_state(s_dev_data.snd_card, SNDRV_CTL_POWER_D3hot);
    VspAlsaPcmSuspend();
#endif
    return VspCoreSuspend();
}

static int _VspPlatformResume(struct platform_device *pdev)
{
#ifdef CONFIG_CPU_DRV_ENABLE_ALSA
    VspAlsaPcmResume();
    snd_power_change_state(s_dev_data.snd_card, SNDRV_CTL_POWER_D0);
#endif
    return VspCoreResume();
}

//=================================================================================================

static const struct of_device_id _vsp_platform_match[] = {
	{ .compatible = "nationalchip,vsp-v1", },
	{},
};

MODULE_DEVICE_TABLE(of, _vsp_platform_match);

static struct platform_driver s_vsp_platform_driver = {
    .probe      = _VspPlatformProbe,
    .remove     = _VspPlatformRemove,
    .shutdown   = _VspPlatformShutdown,
    .suspend    = _VspPlatformSuspend,
    .resume     = _VspPlatformResume,

	.driver     = {
		.name           = "vsp",
		.of_match_table = _vsp_platform_match,
	},
};

module_platform_driver(s_vsp_platform_driver);

MODULE_DESCRIPTION("NationalChip VSP");
MODULE_AUTHOR("Alan.REN");
MODULE_LICENSE("GPL");
MODULE_SUPPORTED_DEVICE("GX8010");
MODULE_VERSION("V1.0");
