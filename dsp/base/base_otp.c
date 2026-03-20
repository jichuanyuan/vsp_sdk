
#include <xtensa/xtruntime.h>
#include <xtensa/config/core.h>
#include <xtensa/tie/xt_ioports.h>

#include <base/base_mcu.h>
#include <base/base_otp.h>

unsigned int OtpGetValue(OTP_FIELD field)
{
    unsigned int result;
    McuEnableVspCallback(0);
    WUR_EXPSTATE(field);
    while (CHECK_IPQ() != 1);
    result = READ_IPQ();
    McuEnableVspCallback(1);
    return result;
}

int OtpGetPublicID(char *public_id)
{
    unsigned int value = OtpGetValue(OTP_PUBLIC_ID_LOW);
    public_id[0] = (char)(value >>  0) & 0xff;
    public_id[1] = (char)(value >>  8) & 0xff;
    public_id[2] = (char)(value >> 16) & 0xff;
    public_id[3] = (char)(value >> 24) & 0xff;
    value = OtpGetValue(OTP_PUBLIC_ID_HIGH);
    public_id[4] = (char)(value >>  0) & 0xff;
    public_id[5] = (char)(value >>  8) & 0xff;
    public_id[6] = (char)(value >> 16) & 0xff;
    public_id[7] = (char)(value >> 24) & 0xff;
    return 0;
}

int OtpGetDspKey(char *dsp_key)
{
    unsigned int value = OtpGetValue(OTP_DSP_KEY_LOW);
    dsp_key[0] = (char)(value >>  0) & 0xff;
    dsp_key[1] = (char)(value >>  8) & 0xff;
    dsp_key[2] = (char)(value >> 16) & 0xff;
    dsp_key[3] = (char)(value >> 24) & 0xff;
    value = OtpGetValue(OTP_DSP_KEY_HIGH);
    dsp_key[4] = (char)(value >>  0) & 0xff;
    dsp_key[5] = (char)(value >>  8) & 0xff;
    dsp_key[6] = (char)(value >> 16) & 0xff;
    dsp_key[7] = (char)(value >> 24) & 0xff;
    return 0;
}
