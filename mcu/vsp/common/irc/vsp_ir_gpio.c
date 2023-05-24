#include <stdio.h>
#include <driver/device.h>
#include <driver/delay.h>
#include <driver/clock.h>
#include <driver/padmux.h>
#include <driver/timer.h>
#include <driver/irq.h>
#include <driver/gpio.h>

#include "vsp_ir_gpio.h"

#define IR_GPIO_WAVE_PULSE    0
#define IR_GPIO_WAVE_SPACE    1

const u8 byte_rev_table[256] = {
    0x00, 0x80, 0x40, 0xc0, 0x20, 0xa0, 0x60, 0xe0,
    0x10, 0x90, 0x50, 0xd0, 0x30, 0xb0, 0x70, 0xf0,
    0x08, 0x88, 0x48, 0xc8, 0x28, 0xa8, 0x68, 0xe8,
    0x18, 0x98, 0x58, 0xd8, 0x38, 0xb8, 0x78, 0xf8,
    0x04, 0x84, 0x44, 0xc4, 0x24, 0xa4, 0x64, 0xe4,
    0x14, 0x94, 0x54, 0xd4, 0x34, 0xb4, 0x74, 0xf4,
    0x0c, 0x8c, 0x4c, 0xcc, 0x2c, 0xac, 0x6c, 0xec,
    0x1c, 0x9c, 0x5c, 0xdc, 0x3c, 0xbc, 0x7c, 0xfc,
    0x02, 0x82, 0x42, 0xc2, 0x22, 0xa2, 0x62, 0xe2,
    0x12, 0x92, 0x52, 0xd2, 0x32, 0xb2, 0x72, 0xf2,
    0x0a, 0x8a, 0x4a, 0xca, 0x2a, 0xaa, 0x6a, 0xea,
    0x1a, 0x9a, 0x5a, 0xda, 0x3a, 0xba, 0x7a, 0xfa,
    0x06, 0x86, 0x46, 0xc6, 0x26, 0xa6, 0x66, 0xe6,
    0x16, 0x96, 0x56, 0xd6, 0x36, 0xb6, 0x76, 0xf6,
    0x0e, 0x8e, 0x4e, 0xce, 0x2e, 0xae, 0x6e, 0xee,
    0x1e, 0x9e, 0x5e, 0xde, 0x3e, 0xbe, 0x7e, 0xfe,
    0x01, 0x81, 0x41, 0xc1, 0x21, 0xa1, 0x61, 0xe1,
    0x11, 0x91, 0x51, 0xd1, 0x31, 0xb1, 0x71, 0xf1,
    0x09, 0x89, 0x49, 0xc9, 0x29, 0xa9, 0x69, 0xe9,
    0x19, 0x99, 0x59, 0xd9, 0x39, 0xb9, 0x79, 0xf9,
    0x05, 0x85, 0x45, 0xc5, 0x25, 0xa5, 0x65, 0xe5,
    0x15, 0x95, 0x55, 0xd5, 0x35, 0xb5, 0x75, 0xf5,
    0x0d, 0x8d, 0x4d, 0xcd, 0x2d, 0xad, 0x6d, 0xed,
    0x1d, 0x9d, 0x5d, 0xdd, 0x3d, 0xbd, 0x7d, 0xfd,
    0x03, 0x83, 0x43, 0xc3, 0x23, 0xa3, 0x63, 0xe3,
    0x13, 0x93, 0x53, 0xd3, 0x33, 0xb3, 0x73, 0xf3,
    0x0b, 0x8b, 0x4b, 0xcb, 0x2b, 0xab, 0x6b, 0xeb,
    0x1b, 0x9b, 0x5b, 0xdb, 0x3b, 0xbb, 0x7b, 0xfb,
    0x07, 0x87, 0x47, 0xc7, 0x27, 0xa7, 0x67, 0xe7,
    0x17, 0x97, 0x57, 0xd7, 0x37, 0xb7, 0x77, 0xf7,
    0x0f, 0x8f, 0x4f, 0xcf, 0x2f, 0xaf, 0x6f, 0xef,
    0x1f, 0x9f, 0x5f, 0xdf, 0x3f, 0xbf, 0x7f, 0xff,
};

static unsigned int ir_gpio_read_rx_buf(IR_GPIO_WAVE_T *msg_buf, volatile unsigned int *wpos, volatile unsigned int *rpos,
                                        IR_GPIO_WAVE_T *msg, unsigned int len)
{
    unsigned int i = 0;

    if (len > IR_GPIO_RX_BUFF_LENGTH)
        len = IR_GPIO_RX_BUFF_LENGTH;

    for (i = 0; i < len; i++)
    {
        if (*wpos == *rpos)
            break;
        memcpy(&msg[i], &msg_buf[*rpos], sizeof(IR_GPIO_WAVE_T));
        *rpos = (*rpos + 1) & IR_GPIO_RX_BUFF_LENGTH_MASK;
    }
    return i;
}

static unsigned int ir_gpio_write_rx_buf(IR_GPIO_WAVE_T *msg_buf, volatile unsigned int *wpos, volatile unsigned int *rpos,
                                         IR_GPIO_WAVE_T *msg, unsigned int len)
{
    unsigned int i = 0;

    if (len > IR_GPIO_RX_BUFF_LENGTH)
        len = IR_GPIO_RX_BUFF_LENGTH;

    for (i = 0; i < len; i++)
    {
        memcpy(&msg_buf[*wpos], &msg[i], sizeof(IR_GPIO_WAVE_T));
        *wpos = (*wpos + 1) & IR_GPIO_RX_BUFF_LENGTH_MASK;
        if (*wpos == *rpos)
            *rpos = (*rpos + 1) & IR_GPIO_RX_BUFF_LENGTH_MASK;
    }

    return i;
}

unsigned int ir_gpio_get_recv_data(IR_GPIO_T *ir_gpio_dev, IR_GPIO_WAVE_T *data, unsigned int len)
{
    IR_GPIO_RING_BUFFER_T *ring_buf = &ir_gpio_dev->ring_buf;
    if ((data == NULL) || (len == 0) || (ring_buf->w == ring_buf->r))
        return 0;

    return ir_gpio_read_rx_buf(ring_buf->wave, &ring_buf->w, &ring_buf->r, data, len);
}

unsigned int ir_gpio_write_recv_data(IR_GPIO_T *ir_gpio_dev, IR_GPIO_WAVE_T *data, unsigned int len)
{
    IR_GPIO_RING_BUFFER_T *ring_buf = &ir_gpio_dev->ring_buf;
    if ((data == NULL) || (len == 0))
        return 0;

    return ir_gpio_write_rx_buf(ring_buf->wave, &ring_buf->w, &ring_buf->r, data, len);
}

static int ir_gpio_isr(unsigned int port, void *pdata)
{
    IR_GPIO_T *ir_gpio_dev = (IR_GPIO_T *)pdata;
    unsigned long long tim = get_time_us();
    IR_GPIO_WAVE_T wave = {0};
    wave.level = !GpioGetLevel(port);
    wave.times = tim - ir_gpio_dev->time_count;
    ir_gpio_dev->time_count = tim;
    ir_gpio_write_rx_buf(ir_gpio_dev->ring_buf.wave, &ir_gpio_dev->ring_buf.w,
                         &ir_gpio_dev->ring_buf.r, &wave, 1);

    return 0;
}

int ir_gpio_init(IR_GPIO_T *ir_gpio_dev, IR_GPIO_INIT_CFG_T *cfg)
{
    int ret = 0;

    ret |= GpioSetDirection(cfg->gpio_num, GPIO_DIRECTION_INPUT);
    ret |= GpioEnableTrigger(cfg->gpio_num, GPIO_TRIGGER_EDGE_BOTH, ir_gpio_isr, ir_gpio_dev);

    ir_gpio_dev->irc_dev.keydown = cfg->keydown;
    ir_gpio_dev->irc_dev.repeat = cfg->repeat;

    return ret;
}

static IR_GPIO_WAVE_T wave = {0};
static struct ir_raw_event ev = {0};
static volatile uint8_t has_recvd = 0;
static uint32_t len = 0;
static unsigned long long last_recv_tim = 0;
static int iret = 0;

int ir_gpio_recv_nec_tick(IR_GPIO_T *ir_gpio_dev, uint32_t over_timeout_us)
{
    if ((len = ir_gpio_get_recv_data(ir_gpio_dev, &wave, 1)))
    {
        ev.duration = wave.times;
        ev.pulse = !wave.level;

        iret = ir_nec_decode(&ir_gpio_dev->irc_dev, ev);

        has_recvd = 1;
        last_recv_tim = get_time_us();
    }
    else if (has_recvd)
    {
        if(over_timeout_us && ((get_time_us() - last_recv_tim) > over_timeout_us))
        {
            ev.duration = over_timeout_us;
            ev.pulse = IR_GPIO_WAVE_PULSE;

            iret = ir_nec_decode(&ir_gpio_dev->irc_dev, ev);
            len = 0;
            has_recvd = 0;
        }
    }

    return iret;
}
