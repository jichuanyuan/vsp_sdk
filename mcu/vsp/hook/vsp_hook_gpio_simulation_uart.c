/* Voice Signal Preprocess
 * Copyright (C) 2001-2019 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_hook_gpio_simulation_uart.c
 *
 */

#include "vsp_hook.h"
#include <stdio.h>
#include <string.h>
#include <types.h>
#include <driver/uart.h>
#include <driver/gpio.h>
#include <driver/delay.h>
#include <driver/irq.h>
#define LOG_TAG "[HOOK]"

#define TX_GPIO 5

#define BAUD_RATE 9600
#define BIT_TIME (1000000 / BAUD_RATE)

unsigned char buf[4];
unsigned char *buf2 = "hello world";
//=================================================================================================

// GPIO模拟UART发送数据
int gpio_uart_send_buffer(unsigned char *buffer, int length)
{
    uint32_t irq = gx_lock_irq_save(); // 保存中断并关闭中断，中断会影响延时

    for (int i = 0; i < length; i++)
    {
        // 发送起始位（低电平）
        GpioSetLevel(TX_GPIO, GPIO_LEVEL_LOW);
        udelay(BIT_TIME);
        // 发送数据位
        for (int k = 0; k < 8; k++)
        {
            unsigned char bit = (buffer[i] >> k) & 0x01;
            if (bit)
            {
                GpioSetLevel(TX_GPIO, GPIO_LEVEL_HIGH);
            }
            else
            {
                GpioSetLevel(TX_GPIO, GPIO_LEVEL_LOW);
            }
            udelay(BIT_TIME);
        }
        // 发送停止位（高电平）
        GpioSetLevel(TX_GPIO, GPIO_LEVEL_HIGH);
        udelay(BIT_TIME);
    }
    gx_unlock_irq_restore(irq);// 恢复中断
    return 0;
}

// Hook Event Process
int HookProcessInit(void)
{
    GpioSetDirection(TX_GPIO,GPIO_DIRECTION_OUTPUT);
    GpioSetLevel(TX_GPIO,GPIO_LEVEL_HIGH);
    return 0;
}

int HookEventResponse(PLC_EVENT plc_event)
{
    if(plc_event.event_id == 100)
    {
        printf(LOG_TAG"event_id = %d\n", plc_event.event_id);
#if 1
        //测试简单数据
        buf[0] = 0x01;
        buf[1] = 0x02;
        buf[2] = 0x03;
        buf[3] = 0x04;
        gpio_uart_send_buffer((unsigned char *)buf, 4);
#endif
#if 0
        //测试字符串
        gpio_uart_send_buffer((unsigned char *)buf2, strlen(buf2));
#endif
    }
    return 0;
}

int HookProcessTick(void) { return 0; }