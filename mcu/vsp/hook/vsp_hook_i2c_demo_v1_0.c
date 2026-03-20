/* Voice Signal Preprocess
 * Copyright (C) 2001-2019 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_hook_i2c_demo.c: 注意配置管脚复用
 *
 */

#include "vsp_hook.h"
#include <stdio.h>
#include <driver/i2c.h>

#define LOG_TAG "[HOOK]"

#define RING_BUFFER_SIZE 32

typedef struct {
    unsigned int read_head;
    unsigned int write_head;
    unsigned char data[RING_BUFFER_SIZE];
} RING_BUFFER;

static RING_BUFFER s_i2c_rx_buffer;
static RING_BUFFER s_i2c_tx_buffer;


static int _ring_buffer_len(RING_BUFFER *buffer)
{
    return buffer->write_head - buffer->read_head;
}

static unsigned char _ring_buffer_read(RING_BUFFER *buffer) // buffer->read_head 可能会溢出
{
    return _ring_buffer_len(buffer) ? buffer->data[buffer->read_head++ % RING_BUFFER_SIZE] : 0;
}

static int _ring_buffer_write(RING_BUFFER *buffer, char data)
{
    return _ring_buffer_len(buffer) < RING_BUFFER_SIZE ? buffer->data[buffer->write_head++ % RING_BUFFER_SIZE] = data : -1;
}

static void _ring_buffer_clear(RING_BUFFER *buffer)
{
    buffer->read_head = buffer->write_head;
}


#define MM 1
#define SS 0

#if SS

#define SS1 0
#define SS2 1

#endif

// 注意，从设备地址是7位的，外部使用，需要自己偏移补上读或者写位。针对 S_ADDR_2 为 0x32，则0x64是地址+写，0x65是地址+读
#define S_ADDR_1 0x23

#define S_ADDR_2 0x32

#define I2C_TX_LEN 10

static char* s_str = "abcdefghijklmn\n";

static unsigned int s_i2c_bus = 1; // 测试使用i2c1
unsigned short s_i2c_chip = S_ADDR_1;
#if MM

static void _addr2buf(unsigned char *data, unsigned int addr, int alen)
{
    switch (alen) {
        case 1:
            data[0] = addr&0xff;
            break;
        case 2:
            _short2char(data, addr);
            break;
        case 3:
            _int24_2char(data, addr);
            break;
        case 4:
            _int2char(data, addr);
            break;
    }
}

static int _gx_i2c_send(unsigned int addr, int alen, unsigned char *buf, int len)
{
    int status;
    //int i2c_bus = I2C_BUS;
    struct i2c_msg msg[2];
    void *i2c_dev = 0;
    unsigned char addr_buf[4] = {0};
    //int chip = I2C_ADDR;

    _addr2buf(addr_buf, addr, alen);

    msg[0].addr  = s_i2c_chip;
    msg[0].flags = 0;
    msg[0].buf   = addr_buf;
    msg[0].len   = alen;

    msg[1].addr  = s_i2c_chip;
    msg[1].flags = 0;
    msg[1].buf   = buf;
    msg[1].len   = len;

    i2c_dev = gx_i2c_open(s_i2c_bus);
    if (!i2c_dev) {
        printf("Failed to open I2C Chip 0x%x at Bus %d!\n", s_i2c_chip, s_i2c_bus);
        return -1;
    }
    status = gx_i2c_transfer(i2c_dev, msg, 2);
    gx_i2c_close(i2c_dev);
    return status != 0 ? -1 : 0;
}

#endif

#if SS


static unsigned char s_i2c_tx_len;

int *slave_callback(struct i2c_slave_callback_param * callback_param)
{
    switch (callback_param->event) {
        case I2C_SLAVE_STOP:
            break;

        case I2C_SLAVE_RECEIVE_DATA: {
                // 主机端发写的数据，每次一个字节。例如主机端写了3个字节，该回调会触发3次
                int ret = _ring_buffer_write(&s_i2c_rx_buffer, callback_param->data);
            break;
                                     }

        case I2C_SLAVE_REQUESTED_DATA:
                // 主机端要读数据，每次一个字节。例如主机端读了3个字节，该回调会触发3次
                                     printf("@\n");
            if (callback_param->tx_index == 0)
                s_i2c_tx_len = I2C_TX_LEN;
            if (_ring_buffer_len(&s_i2c_tx_buffer) >= 0){
                callback_param->data = _ring_buffer_read(&s_i2c_tx_buffer);
            }
            break;

        default:
            break;
    }
    return 0;
}


#endif


//=================================================================================================
// Hook Event Process
int HookProcessInit(void) {


#if MM


    printf("I2C Master test 0x%x\n", S_ADDR_1);

    unsigned char *tx_data = s_str;
//    _gx_i2c_send(S_ADDR_1, 1, s_str, 14);
    gx_i2c_tx(s_i2c_bus, S_ADDR_1, 0x11, tx_data, I2C_TX_LEN);
    mdelay(50);
    gx_i2c_tx(s_i2c_bus, S_ADDR_2, 0x22, tx_data, I2C_TX_LEN);
    mdelay(50);

    unsigned char tt[16] = {0};

    printf("L:%d\n", __LINE__);
    int res = 0;
    res = gx_i2c_rx(s_i2c_bus, S_ADDR_1, 0, tt, I2C_TX_LEN + 1);

    printf("res : %d\n", res);

    for (int i=0; i < I2C_TX_LEN + 1; ++i) {
        printf("%d:0x%x,", i, tt[i]);
    }
    printf("\n");
    memset(tt, 0, sizeof(tt));

    printf("I2C Master test 0x%x\n", S_ADDR_2);

//    _gx_i2c_send(S_ADDR_2, 1, s_str, 14);
//    gx_i2c_tx(s_i2c_bus, S_ADDR_2, 0, s_str, I2C_TX_LEN);
//    mdelay(5);

    printf("L:%d\n", __LINE__);
    res = gx_i2c_rx(s_i2c_bus, S_ADDR_2, 0, tt, I2C_TX_LEN + 1);

    printf("res : %d\n", res);

    for (int i=0; i < I2C_TX_LEN + 1; ++i) {
        printf("%d:0x%x,", i, tt[i]);
    }
    printf("\n");
#endif

#if SS
#if SS1
    printf("I2C Slave test1 0x%x\n", S_ADDR_1);
    gx_i2c_slave_open(s_i2c_bus, S_ADDR_1, slave_callback);
#endif

#if SS2
    printf("I2C Slave test2 0x%x\n", S_ADDR_2);
    gx_i2c_slave_open(s_i2c_bus, S_ADDR_2, slave_callback);
#endif

#endif


    return 0;
}

int HookEventResponse(PLC_EVENT plc_event) { return 0;}

int HookProcessTick(void) {

#if SS
    while (_ring_buffer_len(&s_i2c_rx_buffer)) {
        unsigned char cc =  _ring_buffer_read(&s_i2c_rx_buffer);
        printf("%c\n", cc);

        _ring_buffer_write(&s_i2c_tx_buffer, cc);
    }
#endif


    return 0;
}

