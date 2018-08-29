/* Voice Signal Preprocess
 * Copyright (C) 1991-2017 Nationalchip Co., Ltd
 * All Rights Reserved!
 *
 * udc_comdev_config.c: usb slave composite device for uac
 *
 */

#include "include/uac.h"
#include "include/hid.h"
#include "include/gs.h"
#include "include/ms.h"
#include "include/ch9.h"
#include "include/gadget.h"
#include "include/usb.h"
#include "include/composite.h"
#include <driver/delay.h>
#include "include/audio.h"
#include "include/audio-v2.h"

#include "include/u_uac2.h"
#include <driver/udc_uac2.h>

#if 0
#define DBG(fmt, ...) printf (fmt, ##__VA_ARGS__)
#else
#define DBG(fmt, ...)
#endif

#define DRIVER_DESC		"GX USB Audio Gadget"
#define DRIVER_VERSION		"AUG 28, 2017"

#define AUDIO_VENDOR_NUM		0x1d6b	/* Linux Foundation */
#define AUDIO_PRODUCT_NUM		0x0101	/* Linux-USB Audio Gadget */
#define GS_PRODUCT_ID			0xa4a6	/* Linux-USB Serial Gadget */

static struct usb_device_descriptor device_desc = {
    .bLength =		sizeof device_desc,
    .bDescriptorType =	USB_DT_DEVICE,
    .bcdUSB =		cpu_to_le16(0x200),
    .bDeviceClass =		USB_CLASS_MISC,
    .bDeviceSubClass =	0x02,
    .bDeviceProtocol =	0x01,
    .idVendor =    cpu_to_le16(AUDIO_VENDOR_NUM),
    .idProduct =    cpu_to_le16(GS_PRODUCT_ID),
    .bNumConfigurations =	1,
};

/* string IDs are assigned dynamically */

static struct usb_string strings_dev[] = {
    [USB_GADGET_MANUFACTURER_IDX].s = "",
    [USB_GADGET_PRODUCT_IDX].s = DRIVER_DESC,
    [USB_GADGET_SERIAL_IDX].s = "",
    {  } /* end of list */
};

static struct usb_gadget_strings stringtab_dev = {
    .language = 0x0409,	/* en-us */
    .strings = strings_dev,
};

static struct usb_gadget_strings *comdev_strings[] = {
    &stringtab_dev,
    NULL,
};

static int comdev_do_config(struct usb_configuration *c)
{
    int status = 0;
#ifdef CONFIG_MCU_UDC_ENABLE_UAC2
    status = audio_do_config(c);
    if (status < 0)
        return status;
#endif
#ifdef CONFIG_MCU_UDC_ENABLE_HID
    status = hid_do_config(c);
    if (status < 0)
        return status;
#endif
#ifdef CONFIG_MCU_UDC_ENABLE_GS
	status = gs_do_config(c);
    if (status < 0)
        return status;
#endif
#if defined(CONFIG_MCU_UDC_ENABLE_MS)
    status = msg_do_config(c);
    if (status < 0)
        return status;
#endif
    return status;
}

static struct usb_configuration comdev_config_driver = {
    .label			= DRIVER_DESC,
    .bConfigurationValue	= 1,
    /* .iConfiguration = DYNAMIC */
    .bmAttributes		= 0,
    .bMaxPower          = 50,
};

int udc_comdev_bind(struct usb_composite_dev *cdev)
{
    int status = 0;

    status = usb_string_ids_tab(cdev, strings_dev);
    if (status < 0)
        goto fail;
    device_desc.iManufacturer = strings_dev[USB_GADGET_MANUFACTURER_IDX].id;
    device_desc.iProduct = strings_dev[USB_GADGET_PRODUCT_IDX].id;
    device_desc.iSerialNumber = strings_dev[USB_GADGET_SERIAL_IDX].id;

    DBG("%s, version: %s\n", DRIVER_DESC, DRIVER_VERSION);
#ifdef CONFIG_MCU_UDC_ENABLE_UAC2
    status = audio_bind(cdev);
    if (status < 0)
        goto audio_fail;
#endif
#ifdef CONFIG_MCU_UDC_ENABLE_HID
    status = hid_bind(cdev);
    if (status < 0)
        goto hid_fail;

#endif
#ifdef CONFIG_MCU_UDC_ENABLE_GS
    status = gs_bind(cdev);
    if (status < 0)
        goto gs_fail;

#endif
#if defined(CONFIG_MCU_UDC_ENABLE_MS)
    status = msg_bind(cdev);
    if (status < 0)
        goto ms_fail;

#endif
    status = usb_add_config(cdev, &comdev_config_driver, comdev_do_config);
    if (status < 0)
        goto fail;

    return 0;

fail:
#if defined(CONFIG_MCU_UDC_ENABLE_MS)
    msg_unbind(cdev);
ms_fail:
#endif	
#ifdef CONFIG_MCU_UDC_ENABLE_GS
    gs_unbind(cdev);
gs_fail:
#endif
#ifdef CONFIG_MCU_UDC_ENABLE_HID
    hid_unbind(cdev);
hid_fail:
#endif
#ifdef CONFIG_MCU_UDC_ENABLE_UAC2
    audio_unbind(cdev);
audio_fail:
#endif
	return status;

}

int udc_comdev_unbind(struct usb_composite_dev *cdev)
{
#ifdef CONFIG_MCU_UDC_ENABLE_UAC2
    audio_unbind(cdev);
#endif
#ifdef CONFIG_MCU_UDC_ENABLE_HID
    hid_unbind(cdev);
#endif
#ifdef CONFIG_MCU_UDC_ENABLE_GS
    gs_unbind(cdev);
#endif
#if defined(CONFIG_MCU_UDC_ENABLE_MS)
    msg_unbind(cdev);
#endif	
    return 0;
}

static struct usb_composite_driver comdev_driver = {
    .name		= "udc-comdev",
    .dev		= &device_desc,
    .strings	= comdev_strings,
    .bind		= udc_comdev_bind,
    .unbind		= udc_comdev_unbind,
};

int  udc_comdev_init(void)
{
    return usb_composite_register(&comdev_driver);
}

void udc_comdev_cleanup(void)
{
    usb_composite_unregister(&comdev_driver);
}

int Uac2Init(const UAC2_CHANNEL_CONFIG *audio_in_config,
             const UAC2_CHANNEL_CONFIG *audio_out_config,
             const UAC2_DEVICE_DESCRIPTION *device_description,
             const UAC2_CALLBACKS *callbacks,
             void *private_data)
{
    int ret = 0;

    strings_dev[USB_GADGET_MANUFACTURER_IDX].s = device_description->manufacturer_name;
    strings_dev[USB_GADGET_PRODUCT_IDX].s = device_description->product_name;
    strings_dev[USB_GADGET_SERIAL_IDX].s = device_description->serial_number;
#ifdef CONFIG_MCU_UDC_ENABLE_UAC2
    ret = Uac2Init_impl(audio_in_config,
        audio_out_config,
        device_description,
        callbacks,
        private_data);
    if (ret < 0)
        goto uac_fail;
#endif
#ifdef CONFIG_MCU_UDC_ENABLE_HID
    ret = HidInit_impl();
    if (ret < 0)
        goto hid_fail;
#endif

#ifdef CONFIG_MCU_UDC_ENABLE_GS
    ret = GsInit_impl();
    if (ret < 0)
        goto gs_fail;

#endif

#if defined(CONFIG_MCU_UDC_ENABLE_MS)
    ret = MsInit_impl();
    if (ret < 0)
        goto ms_fail;
#endif

    ret = udc_comdev_init();
    if (ret < 0)
        goto init_fail;
    return 0;

init_fail:
#ifdef CONFIG_MCU_UDC_ENABLE_GS
    GsDone_impl();
gs_fail:
#endif
#ifdef CONFIG_MCU_UDC_ENABLE_HID
    HidDone_impl();
hid_fail:
#endif
#ifdef CONFIG_MCU_UDC_ENABLE_UAC2
    Uac2Done_impl();
uac_fail:
#endif
#if defined(CONFIG_MCU_UDC_ENABLE_MS)
    MsDone_impl();
ms_fail:
#endif
    return ret;
}

int Uac2Done(void)
{
    int ret = 0;

    udc_comdev_cleanup();
#ifdef CONFIG_MCU_UDC_ENABLE_UAC2
    Uac2Done_impl();
#endif
#ifdef CONFIG_MCU_UDC_ENABLE_HID
    HidDone_impl();
#endif
#ifdef CONFIG_MCU_UDC_ENABLE_GS
    GsDone_impl();
#endif
#if defined(CONFIG_MCU_UDC_ENABLE_MS)
    MsDone_impl();
#endif

    return ret;
}

