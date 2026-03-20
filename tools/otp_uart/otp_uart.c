#include <stdio.h>
#include <string.h>
#include "otp_uart.h"
#include "otp_core.h"

#include "leo_mini_boot.h"

#define LOG_TAG "[OTP_UART]"

#define OTP_RESULT_BUFFER_LEN 1024

//=================================================================================================
static unsigned char user_cmd[OTP_RESULT_BUFFER_LEN] = {0};

unsigned char* GxwGetOtpInfo(unsigned char *str)
{
    unsigned char *cmd_list[5] = {"chip_name", "public_id", "user_data", "lock", "all"};
    for(int i = 0; i < 5; i++) {
        if(strcmp(cmd_list[i], str) == 0) {
            sprintf(user_cmd, "otp print %s",str);
            return uart_download(strlen(user_cmd), user_cmd, BOOT_SUBMODE_OTP_NOREPLY);
        }
    }
    printf(LOG_TAG"printfor:This command is not supported!\n");
    return NULL;
}

int GxwGetPublicID(unsigned char *public_id)
{
    unsigned char *ret = NULL;
    ret = GxwGetOtpInfo("public_id");
    if (ret == NULL)
        return -1;
    sscanf(ret, "public_id  : %016llx", (unsigned long long *)public_id);

    return 0;
}

int GxwReadUserData(int addr, unsigned char *data, int len)
{
    unsigned char *ret = NULL;
    download_info_t download_info;
    download_info.read_len = len;
    download_info.write_len = 0;
    download_info.write_data = NULL;
    set_download_info(&download_info);

    sprintf(user_cmd, "otp_user tread %d %d",addr, len);

    ret = uart_download(strlen(user_cmd), user_cmd, BOOT_SUBMODE_OTP_TREAD);
    if (ret == NULL) {
        printf (LOG_TAG"User Data read fail!\n");
        return -1;
    }

    char *data_p = strchr((const char *)ret, (int)'\n');
    parse_hex_string_0x(data_p, (unsigned char *)data);

    return 0;
}


int GxwWriteUserData(int addr, unsigned char *data, int len)
{
    unsigned char *ret = NULL;
    unsigned char data_str[2 * len + 1];  // 每个字节对应2个字符 + 终止符
    memset(data_str, 0, sizeof(data_str));  // 清空字符串
    for (int i = 0; i < len; i++) {
        sprintf(&data_str[2 * i], "%02x", data[i]);  // 格式化为两位十六进制并追加到字符串
    }

    download_info_t download_info;
    download_info.read_len = 0;
    download_info.write_len = len;
    download_info.write_data = data;
    set_download_info(&download_info);

    sprintf(user_cmd, "otp_user twrite %d %s",addr, data_str);
    ret = uart_download(strlen(user_cmd), user_cmd, BOOT_SUBMODE_OTP_TWRITE);
    if (ret == NULL) {
        printf(LOG_TAG"User Data write fail!\n");
        return -1;
    }

    return 0;
}

int GxwReadDspKey(int addr, unsigned char *data, int len)
{
    unsigned char *ret = NULL;

    sprintf(user_cmd, "otp dsp_key");
    ret = uart_download(strlen(user_cmd), user_cmd, BOOT_SUBMODE_OTP_NOREPLY);
    if (ret == NULL) {
        printf (LOG_TAG"Dsp Key read fail!\n");
        return -1;
    }

    unsigned char data_hex[10];
    parse_hex_string_0x(ret, (unsigned char *)data_hex);
    memcpy(data, data_hex, len);

    return 0;
}

int GxwWriteDspKey(int addr, unsigned char *data, int len)
{
#define OTP_DSP_KEY_ADDR (0x1f8)
    unsigned char *ret = NULL;
    unsigned char data_str[2 * len + 1];  // 每个字节对应2个字符 + 终止符
    memset(data_str, 0, sizeof(data_str));  // 清空字符串
    for (int i = 0; i < len; i++) {
        sprintf(&data_str[2 * i], "%02x", data[i]);  // 格式化为两位十六进制并追加到字符串
    }

    download_info_t download_info;
    download_info.read_len = 0;
    download_info.write_len = len;
    download_info.write_data = data;
    set_download_info(&download_info);

    sprintf(user_cmd, "otp twrite 0x%x %s", OTP_DSP_KEY_ADDR+addr, data_str);
    ret = uart_download(strlen(user_cmd), user_cmd, BOOT_SUBMODE_OTP_TWRITE);
    if (ret == NULL) {
        printf(LOG_TAG"Dsp Key write fail!\n");
        return -1;
    }

    return 0;
}


int GxwGetOtpLockStatus(void)
{
    sprintf(user_cmd, "otp print lock");
    unsigned char *data = uart_download(strlen(user_cmd), user_cmd, BOOT_SUBMODE_OTP_NOREPLY);
    if (data != NULL) {
        if(strstr((char*)data, "unlocked")){
            return 0;
        } else if (strstr((char*)data, "locked")) {
            return 1;
        }
    }
    return -1;
}

int GxwSetOtpLock(void)
{
    unsigned char *ret = NULL;
    sprintf(user_cmd, "otp lock");
    ret = uart_download(strlen(user_cmd), user_cmd, BOOT_SUBMODE_OTP_NOREPLY);
    if (ret == NULL)
        return -1;

    return 0;
}

int GxwWriteBootFile(void)
{
    return uart_sendboot(leo_mini_boot, leo_mini_boot_len);
}

//====================================================================================================

