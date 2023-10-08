/* Voice Signal Preprocess
 * Copyright (C) 2001-2019 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * usbls.h : usb like serial
 */

#ifndef __usbboot_h__
#define __usbboot_h__

int UsbBootConfig(struct usb_configuration *c);
int UsbBootBind(struct usb_composite_dev *cdev);
int UsbBootUnbind(struct usb_composite_dev *cdev);
int UsbBootInit(void);
int UsbBootDone(void);

#endif