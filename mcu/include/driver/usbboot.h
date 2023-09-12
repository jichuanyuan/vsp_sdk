/* Voice Signal Preprocess
 * Copyright (C) 2001-2019 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * usb_gadget.h: usb gadget
 *
 */

#ifndef __USB_BOOT_H__
#define __USB_BOOT_H__

/*  ---------------   api   ------------------- */

/*
 * 使用注意：当前接口会阻塞(除了由于错误原因返回)，直至 host 端发送数据
 */
int usbslave_read(unsigned char *buff, unsigned int len);

/*
 * 使用注意：当前接口会阻塞(除了由于错误原因返回)，直至 host 端准备接收该数据
 */
int usbslave_write(unsigned char *buff, unsigned int len);

/*
 * 配置用于 dma 的 buff 地址和 size, 这个地址必须是可以用来做 dma 的地址，需保证 64(32/16/8/4 可能也行, 没试过) 字节对齐
 */
int usbslave_fsg_init(unsigned int in_buff_size, void *in_buff, unsigned int out_buff_size, void *out_buff);

/*
 * 清除之前关于 fsg buff 的配置
 */
int usbslave_fsg_destroy(void);

/*
 * stage:
 *  1 -> stage 1
 *  2 -> stage 2
 * send_stage_info:
 *  0 -> not send
 *  1 -> send
 */

int usbslave_fsg_start(int stage, int send_stage_info);

#endif