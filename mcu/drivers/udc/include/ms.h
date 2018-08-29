#include "composite.h"

int msg_do_config(struct usb_configuration *c);

int msg_bind(struct usb_composite_dev *cdev);

int msg_unbind(struct usb_composite_dev *cdev);

int MsInit_impl(void);

int MsDone_impl(void);

