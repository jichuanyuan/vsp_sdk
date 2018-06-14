/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * dsp_otp.h: Support read OTP register
 *
 */

#ifndef __BASE_OTP_H__
#define __BASE_OTP_H__

#include <xtensa/xtruntime.h>
#include <xtensa/config/core.h>
#include <xtensa/tie/xt_ioports.h>

#include "base_mcu.h"

typedef enum {
    OTP_PUBLIC_ID_HIGH  = 0x7c,
    OTP_PUBLIC_ID_LOW   = 0x80,
    OTP_DSP_KEY_HIGH    = 0x84,
    OTP_DSP_KEY_LOW     = 0x88,
} OTP_FIELD;

static inline unsigned int OtpGetValue(OTP_FIELD field)
{
    unsigned int result;
    McuEnableVspCallback(0);
    WUR_EXPSTATE(field);
    while (CHECK_IPQ() != 1);
    result = READ_IPQ();
    McuEnableVspCallback(1);
    return result;
}

#endif /* __BASE_OTP_H__ */
