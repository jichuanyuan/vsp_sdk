#ifndef __OPT_UART_H__
#define __OPT_UART_H__

typedef enum {
    BOOT_SUBMODE_OTP_TREAD   = 0x102,
    BOOT_SUBMODE_OTP_TWRITE  = 0x103,
    BOOT_SUBMODE_OTP_NOREPLY = 0x104,
} boot_info_submode_t;



/**
 * GxwWriteBootFile() - Writes the boot file to the OTP memory
 *
 * Returns:
 *     0 if the boot file was successfully written, -1 if an error occurred
 **/
int GxwWriteBootFile(void);


/**
 * GxwGetOtpInfo() - Retrieves information from the OTP (One-Time Programmable) memory
 *
 * Parameters:
 *     str - The command string specifying the information to retrieve. Supported commands are:
 *           "chip_name", "public_id", "user_data", "lock", "all"
 *
 * Returns:
 *     A pointer to a string containing the requested OTP information, or NULL if an error occurred.
 **/
unsigned char* GxwGetOtpInfo(unsigned char *str);


/**
 * GxwGetPublicID() - Retrieves the public ID from the OTP memory
 *
 * Parameters:
 *     public_id - Pointer to a buffer to store the retrieved public ID
 *
 * Returns:
 *     0 if the public ID was successfully retrieved, -1 if an error occurred
 **/
int GxwGetPublicID(unsigned char *public_id);

/**
 * GxwReadUserData() - Reads user data from the specified address
 *
 * Parameters:
 *     addr - the address to start reading from
 *     data - a buffer to store the read user data
 *     len - the length of data to read
 *
 * Returns:
 *    0 if the user data was successfully read, -1 if an error occurred
 **/
int GxwReadUserData(int addr, unsigned char *data, int len);

/**
 * GxwWriteUserData() - Writes user data to the specified address
 *
 * Parameters:
 *     addr - the address to start writing to
 *     data - the user data to write
 *     len - the length of data to write
 *
 * Returns:
 *    0 if the user data was successfully written, -1 if an error occurred
 **/
int GxwWriteUserData(int addr, unsigned char *data, int len);

/**
 * GxwReadDspKey() - Reads the DSP key from the specified address
 *
 * Parameters:
 *     addr - The address to read the DSP key from
 *     data - A buffer to store the read DSP key data
 *     len - The length of the DSP key data to read
 *
 * Returns:
 *     0 if the DSP key was successfully read, -1 if an error occurred
 **/
int GxwReadDspKey(int addr, unsigned char *data, int len);

/**
 * GxwWriteDspKey() - Writes the DSP key to the specified address
 *
 * Parameters:
 *     addr - The address to write the DSP key to
 *     data - The DSP key data to write
 *     len - The length of the DSP key data to write
 *
 * Returns:
 *     0 if the DSP key was successfully written, -1 if an error occurred
 **/
int GxwWriteDspKey(int addr, unsigned char *data, int len);


/**
 * GxwGetOtpLockStatus() - Retrieves the lock status of the OTP memory
 *
 * Returns:
 *     0 if the OTP memory is unlocked, 1 if the OTP memory is locked, or -1 if an error occurred
 **/
int GxwGetOtpLockStatus(void);


/**
 * GxwSetOtpLock() - Locks the OTP memory
 *
 * Returns:
 *     0 if the OTP memory was successfully locked, -1 if an error occurred
 **/
int GxwSetOtpLock(void);

#endif
