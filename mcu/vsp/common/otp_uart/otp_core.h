#ifndef __OTP_CORE_H__
#define __OTP_CORE_H__
int uart_sendboot(unsigned char *boot, int len);
unsigned char* uart_download(int len, char *uart_cmd, int mode);

#endif