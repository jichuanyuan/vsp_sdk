/*
 *      Hardware Abstract Layer
 * Copyright (C) 2001-2023 NationalChip Co., Ltd
 *              ALL RIGHTS RESERVED
 *
 * ir_gpio.h: ir_gpio.c header file
 */
#ifndef __IR_GPIO_H__
#define __IR_GPIO_H__

#include "vsp_ir_rc-core-priv.h"

#define IR_GPIO_RX_BUFF_LENGTH  256   // 2 的 n 次方
#define IR_GPIO_RX_BUFF_LENGTH_MASK  (IR_GPIO_RX_BUFF_LENGTH-1)

typedef struct {
    uint32_t level : 1;
    uint32_t times : 31;
} IR_GPIO_WAVE_T;


typedef struct {
    volatile uint32_t r;                                 /*!< 接收自定模式波形 buffer 的读位置指示 */
    volatile uint32_t w;                                 /*!< 接收自定模式波形 buffer 的写位置指示 */
    IR_GPIO_WAVE_T wave[IR_GPIO_RX_BUFF_LENGTH];         /*!< 接收自定模式波形 buffer */
} IR_GPIO_RING_BUFFER_T;

typedef struct {
    uint64_t time_count;
    IR_GPIO_RING_BUFFER_T ring_buf;
    struct rc_dev irc_dev;
}IR_GPIO_T;

typedef struct {
    void (*keydown)(struct rc_dev *dev, enum rc_proto protocol, u64 scancode, u8 toggle);
    void (*repeat)(struct rc_dev *dev);
    uint8_t gpio_num;
}IR_GPIO_INIT_CFG_T;

extern unsigned int ir_gpio_get_recv_data(IR_GPIO_T *ir_gpio_dev, IR_GPIO_WAVE_T *data, unsigned int len);
extern unsigned int ir_gpio_write_recv_data(IR_GPIO_T *ir_gpio_dev, IR_GPIO_WAVE_T *data, unsigned int len);
extern int ir_gpio_init(IR_GPIO_T *ir_gpio_dev, IR_GPIO_INIT_CFG_T *cfg);

/**
 * @brief GPIO模拟红外接收函数
 *
 * @param ir_gpio_dev:
 *      设备的 IR_GPIO_T 结构体描述符
 * @param over_timeout_us：
        根据实际的情况来配。看发送的数据和后面的repeat波形间隔时间，假如在80ms，则如果配的比80小会识别成两包，配的大会识别成1包。
        看应用上是想把数据和repeat分成1包处理还是2包处理，通过调整这个超时时间就能实现这个目的。

 * @retval  解码结果
 */
extern int ir_gpio_recv_nec_tick(IR_GPIO_T *ir_gpio_dev, uint32_t over_timeout_us);

#endif /* __IR_GPIO_H__ */
