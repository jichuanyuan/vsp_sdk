#include <autoconf.h>

#include <stdio.h>
#include <string.h>

#include <board_config.h>
#include <driver/delay.h>

#include <driver/misc.h>
#include <driver/gpio.h>
#include <driver/uart.h>
#include "porting_uart.h"
#include "leo_mini_boot.h"
#include "otp_uart.h"
#include "otp_core.h"

#define LOG_TAG "[OTP_UART]"

#define OTP_UART_PORT 0
#define OTP_UART_BAUD 576000

#define OTP_RESULT_BUFFER_LEN 1024


int read_len = 0;
char write_data[OTP_RESULT_BUFFER_LEN] = {0};
int write_len = 0;
//=================================================================================================
static char user_cmd[1024] = {0};

static void _removeSubstr(char *str, const char *sub) {
    char *match;
    int len = strlen(sub);

    while ((match = strstr(str, sub))) {
        *match = '\0';
        strcat(str, match + len);
    }
}

int VspwriteOtpAndReadCmp(int addr, char *data)
{
    VspWriteOtpData(addr, data);
    char *xdata = (char *)VspReadOtpData(addr, strlen(data)/2);
    char *data_p = strchr((const char *)xdata, (int)'\n');
    data_p +=1;
    _removeSubstr(data_p, "0x");
    _removeSubstr(data_p, " ");
    _removeSubstr(data_p, "\n");
    *(data_p + strlen(data)) = 0;
    printf("write:%s %d read:%s %d\n",data, strlen(data), data_p, strlen(data_p));
    if(strcmp(data, data_p) == 0) {
        printf(LOG_TAG"write success!\n");
        return 0;
    }else {
        printf(LOG_TAG"write failed!\n");
        return -1;
    }
}

int VspOtpInit(void)
{
    GpioSetDirection(6, GPIO_DIRECTION_OUTPUT);
    GpioSetDirection(34, GPIO_DIRECTION_OUTPUT);
    GpioSetLevel(6, GPIO_LEVEL_HIGH);
    GpioSetLevel(34, GPIO_LEVEL_HIGH);
    return nc_uart_init(OTP_UART_PORT, OTP_UART_BAUD);
}

int VspOtpDone(void)
{
    nc_uart_done();
    return 0;
}


unsigned char* VspGetOtpInfo(char *str)
{
    VspWriteBootFile();
    char cmd_list[5][10] = {"chip_name", "public_id", "user_data", "lock", "all"};
    for(int i = 0; i < 5; i++) {
        if(strcmp(cmd_list[i], str) == 0) {
            sprintf(user_cmd, "otp print %s",str);
            return uart_download(strlen(user_cmd), user_cmd, BOOT_SUBMODE_OTP_NOREPLY);
        }
    }
    printf(LOG_TAG"printfor:This command is not supported!\n");
    return NULL;
}

unsigned char* VspReadOtpData(int addr, int len)
{
    VspWriteBootFile();
    read_len = len;
    sprintf(user_cmd, "otp_user tread %d %d",addr, len);
    return uart_download(strlen(user_cmd), user_cmd, BOOT_SUBMODE_OTP_TREAD);
}


int VspWriteOtpData(int addr, char *data)
{
    VspWriteBootFile();
    memset(write_data, 0, sizeof(write_data));
    strcpy(write_data, data);
    write_len = strlen(write_data)/2;
    sprintf(user_cmd, "otp_user twrite %d %s",addr, data);
    uart_download(strlen(user_cmd), user_cmd, BOOT_SUBMODE_OTP_TWRITE);
    return 0;
}

int VspGetOtpLockStatus(void)
{
    VspWriteBootFile();
    sprintf(user_cmd, "otp print lock");
    unsigned char *data = uart_download(strlen(user_cmd), user_cmd, BOOT_SUBMODE_OTP_NOREPLY);
    if(strstr((char*)data, "unlocked")){
        return 0;
    } else if (strstr((char*)data, "locked")) {
        return 1;
    }
    return -1;
}

int VspSetOtpLock(void)
{
    VspWriteBootFile();
    sprintf(user_cmd, "otp lock");
    uart_download(strlen(user_cmd), user_cmd, BOOT_SUBMODE_OTP_NOREPLY);
    return 0;
}

int VspWriteBootFile(void)
{
    return uart_sendboot(leo_mini_boot, leo_mini_boot_len);
}

//====================================================================================================

