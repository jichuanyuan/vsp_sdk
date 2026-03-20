#include <stdio.h>
#include <string.h>

#include "porting_uart.h"
#include "otp_uart.h"
#include "otp_core.h"
#include "misc.h"


#define LOG_TAG "[OTP_CORE]"

#define BOOT_HEADER_LEN 32
#define BOOT_BUF_LEN 64
#define BOOT_STAGE1_BAUD_GRUS 230400 // 大部分芯片都可以支持到 576000，不过处于通用的考虑，选择 230400
#define BOOT_STAGE2_BAUD_GRUS 1500000 // 可配置的范围 115200 ~ 1500000

#ifdef DEBUG
#define DBG(fmt, ...) printf ("[ DBG]" fmt, ##__VA_ARGS__)
#else
#define DBG(fmt, ...)
#endif

#define CHIP_VERSION_V1 0x01
#define SINGLE_CMD_MAXLEN 500

#define SERIAL_XFER_TIMEOUT_S 4000
#define SERIAL_RESULT_HEADER "[Result]:"
static char cmd_finish[]="cmd_finish";

#define OTP_RESULT_BUFFER_LEN 1024
#define SCPU_SPECIAL_STRING_LEN 256

struct boot_header {
    uint16_t chip_id;
    uint8_t  chip_type;
    uint8_t  chip_version;

    uint16_t boot_delay;
    uint8_t  baudrate;
    uint8_t  reserved_1;

    uint32_t stage1_size;
    uint32_t stage2_baud_rate; // baudrate config when downloading stage2 and coming into stage2 cmdline
    uint32_t stage2_size;
    uint32_t stage2_checksum;
    uint8_t  resv[8];
}__attribute__((packed));

static download_info_t download_info;

static void parse_hex_string(const char* str, unsigned char* buffer) {
    unsigned int value;
    size_t index = 0;
    unsigned int total_len = strlen(str) / 2;

    while (*str != '\0' && index < total_len) {
        char c_high = *str++;
        char c_low = *str++;

        if (c_high >= '0' && c_high <= '9') {
            value = c_high - '0';
        } else if (c_high >= 'a' && c_high <= 'f') {
            value = c_high - 'a' + 10;
        } else if (c_high >= 'A' && c_high <= 'F') {
            value = c_high - 'A' + 10;
        } else {
            // Invalid character, skip
            continue;
        }

        value <<= 4;

        if (c_low >= '0' && c_low <= '9') {
            value += c_low - '0';
        } else if (c_low >= 'a' && c_low <= 'f') {
            value += c_low - 'a' + 10;
        } else if (c_low >= 'A' && c_low <= 'F') {
            value += c_low - 'A' + 10;
        } else {
            // Invalid character, skip
            continue;
        }

        buffer[index++] = (unsigned char)value;
    }
}



int parse_hex_string_0x(const char* str, unsigned char* buffer) {
    unsigned int value;
    int index = 0;

    while (1) {
        const char* hex_start = strstr(str, "0x");
        if (hex_start == NULL) {
            break;
        }
        str = hex_start + 2;
        const char* next = str;
        while (*next != '\0' && ((*next >= '0' && *next <= '9') || (*next >= 'a' && *next <= 'f') || (*next >= 'A' && *next <= 'F'))) {
            next++;
        }
        if (next - str <= 0) {
            break;
        }
        char temp_str[300];
        strncpy(temp_str, str, next - str);
        temp_str[next - str] = '\0';
        value = 0;
        for (int i = 0; i < next - str; i++) {
            char c = temp_str[i];
            if (c >= '0' && c <= '9') {
                value = value * 16 + c - '0';
            } else if (c >= 'a' && c <= 'f') {
                value = value * 16 + 10 + c - 'a';
            } else if (c >= 'A' && c <= 'F') {
                value = value * 16 + 10 + c - 'A';
            }
        }
        buffer[index] = (unsigned char)value;
        index++;
        str = next;
    }

    return index;
}



static int uart_wait_strings(const char *str, int timeout_ms)
{
    int i;
    int stringlen = strlen(str);
    uint64_t start_time, current_time, remain_time;
    uint8_t ch;

    start_time = nc_get_time_ms();
    current_time = start_time;
    while (current_time < start_time + timeout_ms) {
        remain_time = start_time + timeout_ms - current_time;
        for (i = 0; i < stringlen; i++) {
            if (nc_uart_read_nonblock(&ch, 1, remain_time) == 1) {
                // printf ("%c", ch);
                if (ch == '\r')
                    ch = '\n';
                if (ch != str[i])
                    break;
            } else {
                break;
            }

            if (i + 1 == stringlen)
                return 0;
        }
        current_time = nc_get_time_ms();
    }

    return -1;
}

int uart_sendboot(unsigned char *boot, int len)
{
    int stage1_size = 0;
    uint32_t stage2_offset = 0;
    uint32_t stage2_size = 0;
    uint32_t checksum = 0;
    struct boot_header *boot_header;
    unsigned char wait_char, get_char;
    uint8_t buf[BOOT_BUF_LEN];
    unsigned char send_char = 0xef;
    const uint8_t *pdata;
    int stage1_crc_pass = 0;
#define MAX_TIMES 5
    int try_times = 0;
    int ret;

    unsigned int stage2_baud_rate = BOOT_STAGE2_BAUD_GRUS;;

    if (!boot || len < BOOT_HEADER_LEN)
        return -1;

    boot_header = (struct boot_header *)boot;
    pdata = boot;


    if (boot_header->chip_version == CHIP_VERSION_V1) {
        stage1_size = be32_to_cpu(boot_header->stage1_size);
        wait_char = 'M';
    } else {
        printf(LOG_TAG"Unsupported chip version!\n");
        return -1;
    }

    if (len < (BOOT_HEADER_LEN + stage1_size))
        return -1;

    if (nc_uart_config(BOOT_STAGE1_BAUD_GRUS) < 0) {
        printf(LOG_TAG"Uart config printfor!\n");
        return -1;
    }

    while (1) {
        nc_reboot_chip();
        // for leo mini
        nc_uart_write(&send_char, 1);
        ret = nc_uart_try_read(&get_char, 1);
        // printf(LOG_TAG"ret:%d %x  %x\n", ret, get_char, send_char);
        if (ret == 1)
            if (get_char == wait_char)
                break;
        nc_msleep(1);
    }

    stage1_size = stage1_size / 4;
    buf[0] = 'Y';
    buf[1] = (stage1_size >>  0) & 0xFF;
    buf[2] = (stage1_size >>  8) & 0xFF;
    buf[3] = (stage1_size >> 16) & 0xFF;
    buf[4] = (stage1_size >> 24) & 0xFF;
    nc_uart_write(buf, 5);

    /* Send boot stage1 */
    if (boot_header->chip_type == 0x01) {
        stage1_size = stage1_size * 4;
        while (1) {
            ret = nc_uart_write(pdata + sizeof(struct boot_header), stage1_size);
            if (ret != (int)stage1_size) {
                printf ("uart write failed! except : %d actual : %d\n", stage1_size, ret);
                return -1;
            }

            while (1) {
                ret = nc_uart_try_read(&get_char, 1);
                if (ret == 1) {
                    // printf ("recv : %x\n", get_char);
                    if (get_char == 'E' || get_char == 'F') {
                        if (get_char == 'E') {
                            printf ("CRC FAILED, recv : %c %x\n", get_char, get_char);
                            break;
                        } else {
                            DBG ("CRC SUCCESS\n");
                            stage1_crc_pass = 1;
                            break;
                        }
                    }
                }

                // 根据应用需要添加超时
                ;
            }

            if (stage1_crc_pass)
                break;

            if (++try_times >= MAX_TIMES) {
                printf ("stage1 send failed\n");
                return -1;
            }
        }
    } else {
        printf(LOG_TAG"Unsupported chip type!\n");
        return -1;
    }


    // wait for stage1 to start
    if (uart_wait_strings("wfb", 4000) != 0) {
        printf ("Wait for \"wfb\",please check UART receive !\n");
        return -1;
    }

    // ACK
    sprintf ((char *)buf, "OK");
    nc_uart_write(buf, strlen((char *)buf));

    buf[0] = (stage2_baud_rate >>  0) & 0xff;
    buf[1] = (stage2_baud_rate >>  8) & 0xff;
    buf[2] = (stage2_baud_rate >> 16) & 0xff;
    buf[3] = (stage2_baud_rate >> 24) & 0xff;
    nc_uart_write(&buf[0], 4);

    // Wait for the completion of the previous data transmission
    if (uart_wait_strings("OK", 4000) != 0) {
        printf ("Wait for \"OK\",please check UART receive !\n");
        return -1;
    }

    DBG ("baud :  %d\n", stage2_baud_rate);
    if (nc_uart_config(stage2_baud_rate) < 0) {
        printf(LOG_TAG"Uart config printfor!\n");
        return -1;
    }

    if (uart_wait_strings("GET", 4000) < 0) {
        printf(LOG_TAG"Wait 'GET' string printfor!\n");
        return -1;
    }

    sprintf ((char *)buf, "OK");
    nc_uart_write(buf, strlen((char *)buf));


    DBG ("stage1 finished\n");

    buf[0] = 'S';
    nc_uart_write(buf, 1);

    stage2_offset = BOOT_HEADER_LEN + stage1_size;
    stage2_size = len - BOOT_HEADER_LEN - stage1_size;

    stage2_size = be32_to_cpu(boot_header->stage2_size);
    checksum    = be32_to_cpu(boot_header->stage2_checksum);


    if (boot_header->chip_type == 0x01) {
        nc_uart_write((uint8_t *)&checksum, 4);
        nc_uart_write((uint8_t *)&stage2_size, 4);
    } else {
        printf(LOG_TAG"Unsupported chip type!\n");
        return -1;
    }

    while (1) {

        // 由于下载速率的提高，pc 需要等待 mcu 准备好 dma 后，再发送数据，不然 mcu 会来不及处理
        if (uart_wait_strings("ready", 1000) < 0) {
            printf(LOG_TAG"Wait ready string printfor!\n");
            return -1;
        }

        nc_uart_write(pdata + stage2_offset, stage2_size);

        nc_uart_read(buf, 1);
        if (buf[0] == 'O') {
            break;
        } else if (buf[0] == 'E') {
            continue;
        } else {
            printf(LOG_TAG"Unknown character!\n");
            return -1;
        }
    }

    if (uart_wait_strings("boot> ", 3000) < 0) {
        printf(LOG_TAG"Wait 'boot> ' string printfor!\n");
        return -1;
    }

    DBG ("stage2 finished\n");

    return 0;
}

static int ReadAndCompare(const char *str, unsigned int len) {
    int ret;
    unsigned int i = 0;
    unsigned char v;

    while (i < len) {
        ret = nc_uart_read(&v, 1);
        if (ret != 1 || str[i] != v)
            return -1;

        i++;
    }

    return 0;
}

void set_download_info(download_info_t *di)
{
    download_info.read_len = di->read_len;
    download_info.write_len = di->write_len;
    download_info.write_data = di->write_data;
}

#define RUN_CMD_FAILED NULL
#define GENERAL_SEND_CMD()                                                                                            \
    do                                                                                                                \
    {                                                                                                                 \
        {                                                                                                             \
            nc_uart_write((const uint8_t *)uart_cmd, len);                                                                             \
            if (uart_cmd[len - 1] != '\n')                                                                            \
                nc_uart_write((const uint8_t *)"\n", 1);                                                                               \
                                                                                                                      \
            if (uart_wait_strings(uart_cmd, SERIAL_XFER_TIMEOUT_S) != 0) {                                            \
                printf ("Command Excute Failed, get cmd failed \n");                                                     \
                return RUN_CMD_FAILED;                                                                                \
            }                                                                                                         \
            /* 去除回显，当命令发送完，最后发送的 '\n' 会导致板子发送两个字符 '\r' '\n'*/ \
            for (i = 0; i < 2; i++)                                                                             \
                nc_uart_read(&buffer[0], 1);                                                                          \
        }                                                                                                             \
    } while (0)

static uint8_t data[OTP_RESULT_BUFFER_LEN];
unsigned char* uart_download(int len, char *uart_cmd, int mode)
{
    printf(LOG_TAG"uart_cmd: %s\n",uart_cmd);
    unsigned int crc_cal, crc_recv;
    uint8_t buffer[SCPU_SPECIAL_STRING_LEN];
    int wait_cmd_finish;

    wait_cmd_finish = 1;
    int32_t ret;
    int32_t i;
    switch (mode) {
    case BOOT_SUBMODE_OTP_NOREPLY:
        {
            unsigned int pos = 0;
            uint32_t data_offset = 0;

            // send uart_cmd
            GENERAL_SEND_CMD();

            // recv result
            while ( pos < strlen(cmd_finish) && pos < 1024) {

                ret = nc_uart_read(buffer + pos, 1);

                if (ret) {
                    if (cmd_finish[pos] == buffer[pos]) {
                        pos ++;
                    }else {
                        unsigned int i;
                        for(i = 0; i <= pos; i++){
                            // printf(LOG_TAG"%c", buffer[i]);
                            data[data_offset++] = buffer[i];
                        }
                        pos = 0;
                    }
                } else {
                    printf ("Serial Read Failed\n");
                    return RUN_CMD_FAILED;
                }
            }

            wait_cmd_finish = 0;
            // for (int i = 0; i < data_offset; i++) {
            //     printf("%c", data[i]);
            // }
        }
        break;
    case BOOT_SUBMODE_OTP_TREAD:
        {
            int read_len = download_info.read_len;
            unsigned int pos = 0;
            uint32_t data_offset = 0;
            const char *data_p;

            memset(data, 0, OTP_RESULT_BUFFER_LEN);

            // send uart_cmd
            GENERAL_SEND_CMD();

            // recv crc

            nc_uart_read((unsigned char*)&crc_recv, 4);

            // recv data
            while ( pos < strlen(cmd_finish) && pos < 1024) {

                ret = nc_uart_read(buffer + pos, 1);
                if (ret == 1) {
                    if (cmd_finish[pos] == buffer[pos]) {
                        pos ++;
                    }else {
                        unsigned int i;
                        for(i = 0; i <= pos; i++)
                            data[data_offset++] = buffer[i];
                        pos = 0;
                    }
                } else {
                    printf ("Serial Read Failed\n");
                    return RUN_CMD_FAILED;
                }
            }

            // convert hex str to binary and cal crc
            data_p = strchr((const char *)data, (int)'\n');

            DBG ("len %d data_p:%s\n", read_len, data_p);
            if (data_p) {
                parse_hex_string_0x(data_p, (unsigned char *)buffer);

                // for (int i = 0; i < read_len; i++)
				// {
				// 	/* code */
				// 	printf("%x ", buffer[i]);
				// }
                // printf("\n");
                crc_cal = CRC32Common(buffer, read_len);
                DBG("%d recv:%x clac:%x\n", read_len, crc_recv, crc_cal);
                if (crc_cal != crc_recv) {
                    printf(LOG_TAG"crc check failed\n");
                    return RUN_CMD_FAILED;
                }
            }
            // release resource
            wait_cmd_finish = 0;
            // for (int i = 0; i < data_offset; i++) {
            //     printf("%c", data[i]);
            // }
            // printf(LOG_TAG"%s\n", data);
        }
        break;
    case BOOT_SUBMODE_OTP_TWRITE:
        {
            int write_len = download_info.write_len;
            char *write_data = download_info.write_data;
            unsigned int pos = 0;
            uint32_t data_offset = 0;

            // memset(data, 0, OTP_RESULT_BUFFER_LEN);
            // parse_hex_string(write_data, data);
            crc_cal = CRC32Common(write_data, write_len);
            // printf(LOG_TAG"data:%s\n",write_data);
            // printf(LOG_TAG"file:%s len:%d\n",write_data,write_len);
            // printf(LOG_TAG"crc_cal: %x\n",crc_cal);
            // send uart_cmd
            GENERAL_SEND_CMD();

            // 发送 crc
            nc_uart_write((const unsigned char*)&crc_cal, sizeof(crc_cal));

            // recv data
            while ( pos < strlen(cmd_finish) && pos < 1024) {
                ret = nc_uart_read(buffer + pos, 1);
                if (ret == 1) {
                    if (cmd_finish[pos] == buffer[pos]) {
                        pos ++;
                    }else {
                        unsigned int i;
                        for(i = 0; i <= pos; i++)
                            data[data_offset++] = buffer[i];
                        pos = 0;
                    }
                } else {
                    printf ("Serial Read Failed\n");
                    return RUN_CMD_FAILED;
                }
            }

            // release resource
            wait_cmd_finish = 0;
            // printf("recv:");
            // for (int i = 0; i < data_offset; i++) {
            // printf("%c", data[i]);
            // }
            // printf(LOG_TAG"%s", data);
        }
        break;
    default :
        printf(LOG_TAG"unknow otp sub mode : %d\n",1);
        break;
    }
    // wait finish

    if (wait_cmd_finish && uart_wait_strings(cmd_finish, SERIAL_XFER_TIMEOUT_S) != 0) {
        printf ("Command Excute Failed\n");
        return RUN_CMD_FAILED;
    }

    if (uart_wait_strings(SERIAL_RESULT_HEADER, SERIAL_XFER_TIMEOUT_S) != 0 || ReadAndCompare("SUCC", 4) != 0) {
        printf ("Command Excute Failed, CRC printfor\n");
        return RUN_CMD_FAILED;
    }

    // printf("done\n");
    return data;
}
