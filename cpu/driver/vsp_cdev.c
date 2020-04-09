/* Voice Signal Preprocess
 * Copyright (C) 1991-2020 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_cdev.c: VSP Character Device
 *
 */

#include <autoconf.h>

#include <linux/version.h>
#include <linux/module.h>
#include <linux/init.h>
#include <linux/ioctl.h>
#include <linux/cdev.h>
#include <linux/fs.h>
#include <linux/pci.h>
#include <linux/poll.h>
#include <linux/mutex.h>
#include <linux/interrupt.h>

#include <linux/kthread.h>
#include <linux/delay.h>
#include <linux/platform_device.h>

#include <vsp_ioctl.h>

#include "common/osdep.h"
#include "common/log.h"

#include "vsp_cdev.h"
#include "vsp_core.h"

static int _VspCdevOpen(struct inode *inode, struct file *filp)
{
    VSP_HANDLE *handle = VspCoreOpenHandle();

    if (handle) {
        filp->private_data = handle;
        return 0;
    }

    return -1;
}

static int _VspCdevRelease(struct inode *inode, struct file *filp)
{
    if (filp->private_data)
        return VspCoreCloseHandle(filp->private_data);

    return -1;
}

static unsigned int _VspCdevPoll(struct file *filp, poll_table *wait)
{
    LogFormat(ERROR, "No Implement %s[%s:%d]\n", __FUNCTION__, __FILE__ , __LINE__);
    return -1;
}

static ssize_t _VspCdevRead(struct file *filp, char *buff, size_t count, loff_t *offp)
{
    LogFormat(ERROR, "No Implement %s[%s:%d]\n", __FUNCTION__, __FILE__ , __LINE__);
    return -1;
}

static ssize_t _VspCdevWrite(struct file *filp, const char *buff, size_t count, loff_t *offp)
{
    LogFormat(ERROR, "No Implement %s[%s:%d]\n", __FUNCTION__, __FILE__ , __LINE__);
    return -1;
}

#if (LINUX_VERSION_CODE >= KERNEL_VERSION(2, 6, 39))
static long _VspCdevIoctl(struct file *filp, unsigned int cmd, unsigned long arg)
#else
static int  _VspCdevIoctl(struct inode *inode, struct file *filp, unsigned int cmd, unsigned long arg)
#endif
{
    switch (cmd)
    {
        case VSP_IOC_GET_CONTEXT:
            return VspCoreGetContext(filp->private_data, arg);
        case VSP_IOC_LOAD_DSP:
            return VspCoreLoadDsp(filp->private_data, arg);
            return -1;
        case VSP_IOC_LOAD_MCU:
            return -1;
        case VSP_IOC_PUT_CONTEXT:
            return VspCorePutContext(filp->private_data, arg);
        case VSP_IOC_SWITCH_MODE:
            return VspCoreSwitchMode(filp->private_data, arg);
        case VSP_IOC_GET_INFO:
            return VspCoreGetInfo(filp->private_data, arg);
        case VSP_IOC_PUT_LED_FRAME:
            return VspCorePutLedFrame(filp->private_data, arg);
        case VSP_IOC_FLUSH_LED_QUEUE:
            return VspCoreFlushLedQueue(filp->private_data);
        case VSP_IOC_GET_WAKEUP_REASON:
            return VspCoreGetWakeupReason(filp->private_data, arg);
        case VSP_IOC_GET_BATTERY_VOLTAGE:
            return VspCoreGetBatteryVoltage(filp->private_data, arg);
        case VSP_IOC_SET_PARAM:
            return VspCoreSetParam(filp->private_data, arg);
        case VSP_IOC_ENTER_UPGRADE:
            return VspCoreEnterUpgrade(filp->private_data, arg);
        case VSP_IOC_GET_MCU_COMMAND:
            return VspCoreGetMcuCommand(filp->private_data, arg);
        case VSP_IOC_READ_TMP_BUFFER:
            return VspCoreReadTmpBuffer(filp->private_data, arg);

        default:
            break;
    }

    return -1;
}

static int _VspCdevMmap(struct file *filp, struct vm_area_struct *vma)
{
    return -1;
}

static struct file_operations s_vsp_cdev_fops =
{
    .owner          = THIS_MODULE,
    .open           = _VspCdevOpen,
    .release        = _VspCdevRelease,
    .poll           = _VspCdevPoll,
    .read           = _VspCdevRead,
    .write          = _VspCdevWrite,
#if (LINUX_VERSION_CODE >= KERNEL_VERSION(2, 6, 39))
    .unlocked_ioctl = _VspCdevIoctl,
#else
    .ioctl          = _VspCdevIoctl,
#endif
    .mmap           = _VspCdevMmap,
};

static struct {
    struct class   *class;
    struct cdev     cdev;
} s_cdev_data = {0,};

//=================================================================================================

static int s_cdev_major = 0;
static int s_cdev_minor = 0;
module_param_named(major, s_cdev_major, int, S_IRUGO);

int VspCdevInit()
{
    int result = -1;
    dev_t devt;

    /* Allocate or Register a major number for the character device */
    if (s_cdev_major) {
        /* Register a specified major number */
        devt = MKDEV(s_cdev_major, s_cdev_minor);
        result = register_chrdev_region(devt, 1, VSP_DEVICE_NAME);
    }
    else {
        /* Request dynamic allocation of a device major number */
        result = alloc_chrdev_region(&devt, s_cdev_minor, 1, VSP_DEVICE_NAME);
        s_cdev_major = MAJOR(devt);
    }

    if (result < 0) {
        LogFormat(ERROR, "%s:%d\n", __FILE__, __LINE__);
        return -1;
    }

    /* Populate sysfs entries */
    s_cdev_data.class = class_create(THIS_MODULE, VSP_CLASS_NAME);
    if (IS_ERR(s_cdev_data.class)) {
        LogFormat(ERROR, "%s:%d\n", __FILE__, __LINE__);
        result = PTR_ERR(s_cdev_data.class);
        return -1;
    }

    /*  Connect the file operations with the cdev */
    cdev_init(&s_cdev_data.cdev, &s_vsp_cdev_fops);
    s_cdev_data.cdev.owner = THIS_MODULE;
    s_cdev_data.cdev.ops = &s_vsp_cdev_fops;

    /*  Connect the major/minor number to the cdev */
    result = cdev_add(&s_cdev_data.cdev, devt, 1);
    if (result) {
        LogFormat(ERROR, "%s:%d\n", __FILE__, __LINE__);
        return -1;
    }

    /*  Send uevents to udev, so it will create /dev nodes */
    device_create(s_cdev_data.class, NULL, devt, NULL, VSP_DEVICE_NAME);
    /* END FOREACH device */

    return 0;
}

int VspCdevDone()
{
    dev_t devt = MKDEV(s_cdev_major, s_cdev_minor);

    /* Release the major number */
    unregister_chrdev_region(devt, 1);

    if (!IS_ERR(s_cdev_data.class)) {
        device_destroy(s_cdev_data.class, devt);
        class_destroy(s_cdev_data.class);
    }

    cdev_del(&s_cdev_data.cdev);

    return 0;
}
