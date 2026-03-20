/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * dsp_otp.h: Support read OTP register
 *
 */

#ifndef __BASE_OTP_H__
#define __BASE_OTP_H__

typedef enum {
    OTP_PUBLIC_ID_HIGH  = 0x7c,
    OTP_PUBLIC_ID_LOW   = 0x80,
    OTP_DSP_KEY_HIGH    = 0x84,
    OTP_DSP_KEY_LOW     = 0x88,
} OTP_FIELD;

unsigned int OtpGetValue(OTP_FIELD field);

/**
 * Get the public ID from the OTP.
 *
 * @param public_id Pointer to a buffer to store the public ID.
 */
int OtpGetPublicID(char *public_id);


/**
 * Get the DSP key from the OTP.
 *
 * @param dsp_key Pointer to a buffer to store the DSP key.
 */
int OtpGetDspKey(char *dsp_key);


#endif /* __BASE_OTP_H__ */
