/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * otp.h: MCU's OTP API
 *
 */

#ifndef __OTP_H__
#define __OTP_H__

typedef enum {
    OTP_MODE_READONLY,
    OTP_MODE_READWRITE,
} OTP_MODE;

int OtpInit(OTP_MODE mode);
int OtpDone(void);

// Section 0, Locked by NationalChip
#define OTP_CHIP_NAME_LENGTH (12)
void OtpGetChipName(unsigned char *chip_name, unsigned int buf_len);
void OtpGetPublicID(unsigned long long *public_id);

// Section 1
// Section 2
// Section 3

// Section 4
#define OTP_CUSTOM_DATA_LENGTH (64)
int OtpSetCustomData(unsigned int index, unsigned char *data, unsigned int length);
int OtpGetCustomData(unsigned int index, unsigned char *data, unsigned int length);

int OtpLockSection(unsigned int section);
int OtpGetSectionLock(unsigned int section, unsigned int *lock);

// Section 5
int OtpSetDspKey(unsigned long long dsp_key);

#endif /* __OTP_H__ */
