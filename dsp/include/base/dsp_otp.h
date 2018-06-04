/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * dsp_otp.h: Support read OTP register
 *
 */

#ifndef __DSP_OTP_H__
#define __DSP_OTP_H__

#include <xtensa/xtruntime.h>
#include <xtensa/config/core.h>
#include <xtensa/tie/xt_ioports.h>

#include "dsp_mcu.h"

typedef enum {
    DSP_OTP_PUBLIC_ID_HIGH  = 0x7c,
    DSP_OTP_PUBLIC_ID_LOW   = 0x80,
    DSP_OTP_DSP_KEY_HIGH    = 0x84,
    DSP_OTP_DSP_KEY_LOW     = 0x88,
} DSP_OTP;

static inline unsigned int _DspOtpGetValue(DSP_OTP item)
{
    unsigned int result;
    McuEnableVspCallback(0);
    WUR_EXPSTATE(item);
    while (CHECK_IPQ() != 1);
    result = READ_IPQ();
    McuEnableVspCallback(1);
    return result;
}

#endif /* __DSP_OTP_H__ */
