#include <driver/usb_gadget.h>
#include "composite.h"

int Uac2Init_impl(const UAC2_CHANNEL_CONFIG *audio_in_config,
             const UAC2_CHANNEL_CONFIG *audio_out_config,
             const UAC2_DEVICE_DESCRIPTION *device_description,
             const UAC2_CALLBACKS *callbacks,
             void *private_data);


int Uac2Done_impl(void);

int audio_bind(struct usb_composite_dev *cdev);

int audio_unbind(struct usb_composite_dev *cdev);

int audio_do_config(struct usb_configuration *c);

