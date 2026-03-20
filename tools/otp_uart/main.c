#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>

#include "otp_core.h"
#include "otp_uart.h"
#include "porting_uart.h"

#define USE_DSP_KEY 0

#define USR_DATA_MAX_LEN    64
#define DSP_KEY_MAX_LEN     8

static unsigned char user_data[USR_DATA_MAX_LEN+1] = {0};
static unsigned char dsp_key[DSP_KEY_MAX_LEN+1] = {0};

int _DataCmp(const char *str1, const char *str2, int len)
{
    for (int i = 0; i < len; i++) {
        if (str1[i] != str2[i]) {
            return -1;
        }
    }
    return 0;
}

int main(int argc, char **argv)
{
    int ret;

    // 初始化串口
    nc_uart_init(0, 0);

    // 加载boot文件
    GxwWriteBootFile();

    // 获取所有OTP信息
    // GxwGetOtpInfo("all");

    // 获取锁定的状态，判断是否锁定
    ret = GxwGetOtpLockStatus();  // 获取锁定的状态，判断是否锁定
    if(ret == 1){
        printf("otp is locked!\n");
    }else if(ret == 0){
        printf("otp is unlocked!\n");
    }else{
        printf("otp is lock status read error!\n");
    }

    // 获取public_id
    unsigned long long public_id;
    ret = GxwGetPublicID((unsigned char *)&public_id);
    if (ret == 0) {
        printf("PUBLIC ID: [%016llx]\n", public_id);
    }

    // 读取user data
    ret = GxwReadUserData(0, user_data, USR_DATA_MAX_LEN);
    if (ret == 0) {
        printf("Read User data:\n");
        for (int i = 0; i < USR_DATA_MAX_LEN; i++) {
            printf("%02x ", user_data[i]);
            if ((i+1) % 16 == 0) {
                printf("\n");
            }
        }
    }

    // 写入user data
    char sn[16] = {0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f, 0x10};

    int addr = 0;
    int len = 16;

    ret = GxwWriteUserData(addr, sn, len);
    if (ret == 0) {
        printf("Write User data Done\n");
    }

    ret = GxwReadUserData(addr, user_data, len);
    if (ret == 0) {
        printf("Read User data:\n");
        for (int i = 0; i < len; i++) {
            printf("%02x ", user_data[i]);
        }
        printf("\n");
    }

    if (_DataCmp(sn, user_data, len) == 0) {
        printf("Data are identical.\n");
    }

#if USE_DSP_KEY
    // 读取 dsp key
    ret = GxwReadDspKey(0, dsp_key, DSP_KEY_MAX_LEN);
    if (ret == 0) {
        printf("Read dsp key:\n");
        for (int i = 0; i < DSP_KEY_MAX_LEN; i++) {
            printf("%02x ", dsp_key[i]);
        }
        printf("\n");
    }

    // 写入dsp key
    char key[8] = {0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08};

    addr = 0;
    len = 4;

    ret = GxwWriteDspKey(addr, key, len);
    if (ret == 0) {
        printf("Write dsp key Done\n");
    }

    ret = GxwReadDspKey(addr, dsp_key, len);
    if (ret == 0) {
        printf("Read Dsp key:\n");
        for (int i = 0; i < DSP_KEY_MAX_LEN; i++) {
            printf("%02x ", dsp_key[i]);
        }
        printf("\n");
    }

    if (_DataCmp(dsp_key, key, len) == 0) {
        printf("Data are identical.\n");
    }
#endif

    return 0;
}
