#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include <sys/stat.h>
#include <fcntl.h>
#include <errno.h>
#include <unistd.h>


#include <driver/uart.h>
#include <driver/delay.h>


// --------------------------------------------------------------------


static int otp_uart = 0;
/*
 * nc_uart_init : uart 初始化
 *  return : 配置成功返回 0，配置失败返回负值
 */
int nc_uart_init(int port, unsigned int baudrate)
{
    otp_uart = port;
    return UartInit(port, baudrate);
}

/*
 * nc_uart_done : uart 资源释放
 *  return : 配置成功返回 0，配置失败返回负值
 */
int nc_uart_done(void)
{
    return UartDone(otp_uart);
}

/*
 * nc_uart_config :
 *  @baudrate : 波特率
 *  @databits : 数据位
 *  @stopbits : 停止位
 *  @parity : 奇偶校验
 *  return : 配置成功返回 0，配置失败返回负值
 */
int nc_uart_config(int baudrate)
{
    return UartSetBaudrate(otp_uart, baudrate);
}

/*
 * nc_uart_read : 阻塞接收串口数据
 *  @buf : 串口数据接收缓冲
 *  @len : 期望接收的数据长度
 *  return : 返回串口实际收到的数据长度，出错则返回负值
 */
int nc_uart_read(uint8_t *buf, int len)
{
    return UartSyncRecvBuffer(otp_uart, buf, len);
}

/*
 * nc_uart_try_read : 尝试从串口中读取数据（立即返回）
 *  @buf : 串口数据接收缓冲
 *  @len : 期望接收的数据长度
 *  return : 返回串口实际收到的数据长度，出错则返回负值
 */
int nc_uart_try_read(uint8_t *buf, int len)
{

    UartTryRecvByte(otp_uart, buf);

    // for (int i = 0; i < len; i++)
    // {
    //     UartTryRecvByte(otp_uart, &buf[i]);
    // }
    return 1;
}

/*
 * nc_uart_read_nonblock : 超时从串口中读取数据
 *  @buf : 串口数据接收缓冲
 *  @len : 期望接收的数据长度
 *  @timeout_ms : 超时时间设置
 *  return : 返回串口实际收到的数据长度，出错则返回负值
 */
int nc_uart_read_nonblock(uint8_t *buf, int len, int timeout_ms)
{
    int rlen = 0;
    uint32_t start;

    start = get_time_ms();
    while (rlen < len) {
        if (UartCanRecvByte(otp_uart)) {
            buf[rlen] = UartRecvByte(otp_uart);
            rlen++;
        }

        if (get_time_ms() - start > timeout_ms)
            break;
    }

    return rlen;
}

/*
 * nc_uart_write : 串口写数据
 *  @buf : 串口数据发送缓冲
 *  @len : 待发送数据的长度
 *  return : 返回串口实际发送的数据长度，出错则返回负值
 */
int nc_uart_write(uint8_t *buf, int len)
{
    UartSyncSendBuffer(otp_uart, buf, len);
    return len;
}


#include <driver/gpio.h>
/*
 * nc_reboot_chip : 重启 leo/leo mini
 */
void nc_reboot_chip(void)
{
    // printf ("please reboot the board\n");
	GpioSetLevel(6, GPIO_LEVEL_LOW);
    GpioSetLevel(34, GPIO_LEVEL_LOW);
	mdelay(1000);
    GpioSetLevel(6, GPIO_LEVEL_HIGH);
    GpioSetLevel(34, GPIO_LEVEL_HIGH);
    return ;
}


static int32_t is_little_endian(void)
{
    uint32_t a = 0x11223344;
    uint8_t *p = (unsigned char *)&a;

    return (*p == 0x44) ? 1 : 0;
}

static uint32_t switch_endian(uint32_t v)
{
    return (((v >> 0) & 0xff) << 24) | (((v >> 8) & 0xff) << 16) | (((v >> 16) & 0xff) << 8) | (((v >> 24) & 0xff) << 0);
}

uint32_t be32_to_cpu(uint32_t v)
{
    if (is_little_endian())
        return switch_endian(v);
    else
        return v;
}

uint32_t cpu_to_be32(uint32_t v)
{
    if (is_little_endian())
        return switch_endian(v);
    else
        return v;
}

uint32_t le32_to_cpu(uint32_t v)
{
    if (is_little_endian())
        return v;
    else
        return switch_endian(v);
}

uint32_t cpu_to_le32(uint32_t v)
{
    if (is_little_endian())
        return v;
    else
        return switch_endian(v);
}
#include <common.h>
unsigned int CRC32Common(unsigned char* pBuffer, unsigned int nSize)
{
	return crc32(0, pBuffer, nSize);
}
