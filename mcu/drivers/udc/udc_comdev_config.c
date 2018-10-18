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
#include <driver/usb_gadget.h>
#include "include/naked.h"

#if 0
#define DBG(fmt, ...) printf (fmt, ##__VA_ARGS__)
#else
#define DBG(fmt, ...)
#endif

#define DRIVER_DESC           "GX USB Audio Gadget"
#define DRIVER_VERSION        "AUG 28, 2017"

#define AUDIO_VENDOR_NUM       0x1d6b     /* Linux Foundation */
#define AUDIO_PRODUCT_NUM      0x0101     /* Linux-USB Audio Gadget */
#define GS_PRODUCT_ID          0xa4a6     /* Linux-USB Serial Gadget */

static struct usb_device_descriptor device_desc = {
    .bLength            = sizeof device_desc,
    .bDescriptorType    = USB_DT_DEVICE,
    .bcdUSB             = cpu_to_le16(0x200),
    .bDeviceClass       = USB_CLASS_MISC,
    .bDeviceSubClass    = 0x02,
    .bDeviceProtocol    = 0x01,
    .idVendor           = cpu_to_le16(AUDIO_VENDOR_NUM),
    .idProduct          = cpu_to_le16(GS_PRODUCT_ID),
    .bNumConfigurations = 1,
};

/* string IDs are assigned dynamically */

static struct usb_string strings_dev[] = {
    [USB_GADGET_MANUFACTURER_IDX].s = "",
    [USB_GADGET_PRODUCT_IDX].s      = DRIVER_DESC,
    [USB_GADGET_SERIAL_IDX].s       = "",
    {  } /* end of list */
};

static struct usb_gadget_strings stringtab_dev = {
    .language = 0x0409,     /* en-us */
    .strings  = strings_dev,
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
     if (status < 0) {
          printf ("%s, uac config failed\n", __func__);
          return status;
     }
#endif
#ifdef CONFIG_MCU_UDC_ENABLE_HID
     status = hid_do_config(c);
     if (status < 0) {
          printf ("%s, hid config failed\n", __func__);
          return status;
     }
#endif
#ifdef CONFIG_MCU_UDC_ENABLE_GS
     status = gs_do_config(c);
     if (status < 0) {
          printf ("%s, gs config failed\n", __func__);
          return status;
     }
#endif
#if defined(CONFIG_MCU_UDC_ENABLE_MS)
     status = msg_do_config(c);
     if (status < 0) {
          printf ("%s, msg config failed\n", __func__);
          return status;
     }
#endif

#ifdef CONFIG_MCU_UDC_ENABLE_NAKED
     status = naked_do_config(c);
     if (status < 0) {
         printf ("%s, priv msg config failed\n", __func__);
         return status;
     }
#endif

    return status;
}

static struct usb_configuration comdev_main_config = {
    .label                = DRIVER_DESC,
    .bConfigurationValue  = 1,
    /* .iConfiguration = DYNAMIC */
    .bmAttributes         = 0,
    .bMaxPower            = 50,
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
    if (status < 0) {
          printf ("%s, audio bind failed\n", __func__);
        goto audio_fail;
     }
#endif

#ifdef CONFIG_MCU_UDC_ENABLE_HID
    status = hid_bind(cdev);
    if (status < 0) {
          printf ("%s, hid bind failed\n", __func__);
        goto hid_fail;
     }
#endif

#ifdef CONFIG_MCU_UDC_ENABLE_GS
    status = gs_bind(cdev);
    if (status < 0) {
          printf ("%s, gs bind failed\n", __func__);
        goto gs_fail;
     }

#endif
#if defined(CONFIG_MCU_UDC_ENABLE_MS)
    status = msg_bind(cdev);
    if (status < 0) {
          printf ("%s, msg bind failed\n", __func__);
        goto ms_fail;
     }
#endif

#ifdef CONFIG_MCU_UDC_ENABLE_NAKED
    status = naked_bind(cdev);
    if (status < 0) {
        printf ("%s, naked bind failed\n", __func__);
        goto naked_fail;
    }
#endif

    status = usb_add_config(cdev, &comdev_main_config, comdev_do_config);
    if (status < 0)
        goto fail;

    return 0;

fail:

#ifdef CONFIG_MCU_UDC_ENABLE_NAKED
    naked_unbind(cdev);
naked_fail:
#endif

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
#ifdef CONFIG_MCU_UDC_ENABLE_NAKED
    naked_unbind(cdev);
#endif

    return 0;
}

static struct usb_composite_driver comdev_driver = {
    .name    = "udc-comdev",
    .dev     = &device_desc,
    .strings = comdev_strings,
    .bind    = udc_comdev_bind,
    .unbind  = udc_comdev_unbind,
};

int  udc_comdev_init(void)
{
    return usb_composite_register(&comdev_driver);
}

void udc_comdev_cleanup(void)
{
    usb_composite_unregister(&comdev_driver);
}

// uac ----------------------------------------------------------------------------------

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
    if (ret < 0) {
          printf ("%s, uac init failed\n", __func__);
        goto uac_fail;
     }
#endif

#ifdef CONFIG_MCU_UDC_ENABLE_HID
    ret = HidInit_impl();
    if (ret < 0) {
          printf ("%s, Hid init failed\n", __func__);
        goto hid_fail;
     }
#endif

#ifdef CONFIG_MCU_UDC_ENABLE_GS
    ret = GsInit_impl();
    if (ret < 0) {
          printf ("%s, Gs init failed\n", __func__);
        goto gs_fail;
     }

#endif

#if defined(CONFIG_MCU_UDC_ENABLE_MS)
    ret = MsInit_impl();
    if (ret < 0) {
          printf ("%s, Ms init failed\n", __func__);
        goto ms_fail;
     }
#endif

#ifdef CONFIG_MCU_UDC_ENABLE_NAKED
    ret = NakedInit_impl();
    if (ret < 0) {
         printf ("%s, Private ms init failed\n", __func__);
         goto  naked_fail;
    }
#endif

    ret = udc_comdev_init();
    if (ret < 0) {
        printf ("%s, udc comdev init failed\n", __func__);
        goto init_fail;
    }

    return 0;

init_fail:

#ifdef CONFIG_MCU_UDC_ENABLE_NAKED
    NakedDone_impl();
naked_fail:
#endif

#if defined(CONFIG_MCU_UDC_ENABLE_MS)
    MsDone_impl();
ms_fail:
#endif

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
#ifdef CONFIG_MCU_UDC_ENABLE_NAKED
    NakedDone_impl();
#endif

    return ret;
}

// download -----------------------------------------------------------------------

#define DOWNLOADER_DRIVER_DESC         "NationalChip Upgrade Dedicated"
#define DOWNLOADER_DRIVER_VERSION      "AUG 28, 2017"

#define DOWNLOADER_VID      0xa700
#define DOWNLOADER_PID      0x0001

static struct usb_device_descriptor downloader_device_desc = {
    .bLength            = sizeof downloader_device_desc,
    .bDescriptorType    = USB_DT_DEVICE,
    .bcdUSB             = cpu_to_le16(0x200),
    .bDeviceClass       = USB_CLASS_PER_INTERFACE,

    .idVendor           = cpu_to_le16(DOWNLOADER_VID),
    .idProduct          = cpu_to_le16(DOWNLOADER_PID),
    .bNumConfigurations = 1,
};

/* string IDs are assigned dynamically */

static struct usb_string downloader_strings_dev[] = {
    [USB_GADGET_MANUFACTURER_IDX].s = "",
    [USB_GADGET_PRODUCT_IDX].s      = DOWNLOADER_DRIVER_DESC,
    [USB_GADGET_SERIAL_IDX].s       = "",
    {  } /* end of list */
};

static struct usb_gadget_strings downloader_stringtab_dev = {
    .language = 0x0409,     /* en-us */
    .strings  = downloader_strings_dev,
};

static struct usb_gadget_strings *downloader_comdev_strings[] = {
    &downloader_stringtab_dev,
    NULL,
};

static int comdev_do_downloader_config(struct usb_configuration *c)
{
     int status = 0;

     status = naked_do_config(c);
     if (status < 0) {
          printf ("%s, priv msg config failed\n", __func__);
          return status;
     }

     return 0;
}

#define DOWNLOADER_CONFIG_DESC DOWNLOADER_DRIVER_DESC
static struct usb_configuration comdev_downloader_config = {
    .label                = DOWNLOADER_CONFIG_DESC,
    .bConfigurationValue  = 1,
    /* .iConfiguration = DYNAMIC */
    .bmAttributes         = 0,
    .bMaxPower            = 50,
};

static int downloader_udc_comdev_bind(struct usb_composite_dev *cdev)
{
    int status = 0;

    status = usb_string_ids_tab(cdev, downloader_strings_dev);
    if (status < 0)
        goto fail;

    downloader_device_desc.iManufacturer = downloader_strings_dev[USB_GADGET_MANUFACTURER_IDX].id;
    downloader_device_desc.iProduct      = downloader_strings_dev[USB_GADGET_PRODUCT_IDX].id;
    downloader_device_desc.iSerialNumber = downloader_strings_dev[USB_GADGET_SERIAL_IDX].id;

    DBG("%s, version: %s\n", DOWNLOADER_DRIVER_DESC, DOWNLOADER_DRIVER_VERSION);

    status = naked_bind(cdev);
    if (status < 0) {
          printf ("%s, naked bind failed\n", __func__);
        goto naked_fail;
     }

    status = usb_add_config(cdev, &comdev_downloader_config, comdev_do_downloader_config);
    if (status < 0)
        goto fail;

    return 0;

fail:
    naked_unbind(cdev);
naked_fail:
     return status;
}

static int downloader_udc_comdev_unbind(struct usb_composite_dev *cdev)
{
     naked_unbind(cdev);

    return 0;
}

static struct usb_composite_driver comdev_downloader_driver = {
    .name    = "udc-comdev-downloader",
    .dev     = &downloader_device_desc,
    .strings = downloader_comdev_strings,
    .bind    = downloader_udc_comdev_bind,
    .unbind  = downloader_udc_comdev_unbind,
};

static int downloadr_udc_comdev_init(void)
{
    return usb_composite_register(&comdev_downloader_driver);
}

static void downloader_udc_comdev_cleanup(void)
{
    usb_composite_unregister(&comdev_downloader_driver);
}

int UsbslaveDownloaderInit(void)
{
    int ret = 0;

#if 0
    downloader_strings_dev[USB_GADGET_MANUFACTURER_IDX].s = device_description->manufacturer_name;
    downloader_strings_dev[USB_GADGET_PRODUCT_IDX].s = device_description->product_name;
    downloader_strings_dev[USB_GADGET_SERIAL_IDX].s = device_description->serial_number;
#endif

     ret = NakedInit_impl();
     if (ret < 0) {
          printf ("%s, Private ms init failed\n", __func__);
          goto  naked_fail;
     }

    ret = downloadr_udc_comdev_init();
    if (ret < 0) {
          printf ("%s, udc comdev init failed\n", __func__);
        goto init_fail;
     }

    return 0;

init_fail:
     NakedDone_impl();
naked_fail:
    return ret;
}

int UsbslaveDownloaderDone(void)
{
    int ret = 0;

     downloader_udc_comdev_cleanup();
     NakedDone_impl();

    return ret;
}
