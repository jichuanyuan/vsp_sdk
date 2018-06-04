#include "composite.h"

int GsInit_impl(void);

int GsDone_impl(void);

int gs_bind(struct usb_composite_dev *cdev);

int gs_unbind(struct usb_composite_dev *cdev);

int gs_do_config(struct usb_configuration *c);


