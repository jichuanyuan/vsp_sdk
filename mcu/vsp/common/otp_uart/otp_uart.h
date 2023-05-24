#ifndef __OPT_UART_H__
#define __OPT_UART_H__

typedef enum {
    BOOT_SUBMODE_OTP_TREAD   = 0x102,
    BOOT_SUBMODE_OTP_TWRITE  = 0x103,
    BOOT_SUBMODE_OTP_NOREPLY = 0x104,
} boot_info_submode_t;



/**
 * VspOtpInit() - Initializes the OTP module
 *
 * Returns: an integer value representing the success or failure of the operation
 **/
int VspOtpInit(void);
/**
 * VspOtpDone() - stop the OTP module
 *
 * Returns: an integer value representing the success or failure of the operation
 **/
int VspOtpDone(void);

/********************************************************
 * VspWriteBootFile() - Writes bootfile
 *
 * Returns: an integer value representing the success or failure of the operation
 *********************************************************/
int VspWriteBootFile(void);

/*********************************************************
 * VspGetOtpInfo() - 传入读取命令获取相关信息
 *
 * Parameters:
 * 参数： str - 指令字符串
 * 支持的命令："chip_name", "public_id", "user_data", "lock", "all"
 * 返回值: 返回读取到的信息字符串地址
 **********************************************************/
unsigned char* VspGetOtpInfo(char *str);

/**
 * VspReadOtpData() -- 通过传入的地址和长度读取对应的user data数据，
 *
 * 参数:
 *     addr - the address to start reading from
 *     len - the length of data to read
 * 示例：VspReadOtpData(0,0x40);
 * 返回值: 返回读取到的内容字符串地址
 **/
// int VspReadOtpData(int addr, int len);
unsigned char* VspReadOtpData(int addr, int len);

/**
 * VspWriteOtpData() - 烧录otp数据
 *
 * 参数:
 *     addr - 写入的起始地址
 *     data - 要烧录的内容字符串
 * 示例：VspWriteOtpData(0, "11223344");
 * 返回值: an integer value representing the success or failure of the operation
 **/
int VspWriteOtpData(int addr, char *data);

/**
 * VspGetOtpLockStatus() - Gets the lock status of OTP memory
 *
 * Returns: an integer value representing the OTP lock status, 1 if locked, 0 if unlocked, -1 if error occurred
 **/
int VspGetOtpLockStatus(void);

/**
 * VspSetOtpLock() - 锁定otp
 * 锁定之后只读，无法在修改
 * Returns: an integer value representing the success or failure of the operation
 **/
int VspSetOtpLock(void);


/**
 * VspwriteOtpAndReadCmp() - 写一些数据，并读出来对比是否一致
 * addr：写入的地址
 * data: 要写入的数据
 * 返回值: 内容一致表示写入成功，并返回0，不一致返回-1
 **/

int VspwriteOtpAndReadCmp(int addr, char *data);


#endif
