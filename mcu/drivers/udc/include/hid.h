#include "composite.h"

int HidInit_impl(void);

int HidDone_impl(void);


int hid_bind(struct usb_composite_dev *cdev);

int hid_unbind(struct usb_composite_dev *cdev);

int hid_do_config(struct usb_configuration *c);

