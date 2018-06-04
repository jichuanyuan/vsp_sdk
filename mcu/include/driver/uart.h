/* Voice Signal Preprocess
 * Copyright (C) 1991-2017 NationalChip Co., Ltd
 *
 * uart.h: MCU UART driver
 *
 */

#ifndef __MCU_UART__
#define __MCU_UART__

// TODO: should support multiple channel

void UartInit(void);
void UartPut(int ch);
int UartGet(void);
int UartTryGet(char *c);

#endif
