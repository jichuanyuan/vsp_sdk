#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <termios.h>
#include <signal.h>
#include <stdbool.h> 
#include <fcntl.h>
#include <sys/stat.h>
 #include <unistd.h>
#include <sys/time.h>

/* The following API need to be ported */
int uart_config(char *com, int baudrate, int databits, int stopbits, char parity);
int uart_read(uint8_t *buf, int len);
int uart_read_nonblock(uint8_t *buf, int timeout_ms);
int uart_write(const uint8_t *buf, int len);
void msleep(int ms);
uint64_t get_time_ms(void);
int sys_init(void);
int UartTest(void); 
void reboot_chip(void);
void read_flash(unsigned char* address, char* buffer, int len);
int uart_try_read(uint8_t *buf, int size);

/* crc32.c */
uint32_t crc32 (uint32_t crc, const unsigned char/*Bytef*/ *p, unsigned int/*uInt*/ len);             
unsigned int CRC32_OTA(unsigned char* pBuffer, unsigned int nSize);

# define cpu_to_le32(x)		(x)
# define le32_to_cpu(x)		(x)
