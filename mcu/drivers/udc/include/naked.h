#include "composite.h"

int NakedInit_impl(void);

int NakedDone_impl(void);

int naked_bind(struct usb_composite_dev *cdev);

int naked_unbind(struct usb_composite_dev *cdev);

int naked_do_config(struct usb_configuration *c);
