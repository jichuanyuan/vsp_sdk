#ifndef __OTP_CORE_H__
#define __OTP_CORE_H__

typedef struct {
    unsigned int write_len;
    unsigned int read_len;
    char *write_data;
} download_info_t;


int uart_sendboot(unsigned char *boot, int len);
unsigned char* uart_download(int len, char *uart_cmd, int mode);
int parse_hex_string_0x(const char* str, unsigned char* buffer);

void set_download_info(download_info_t *download_info);

#endif
