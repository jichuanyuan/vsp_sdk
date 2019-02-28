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
void UartSetBaudrate(int baudrate);

/**
 * Get free tx fifo length, that can be wrote by user
 * @return      < 0: failure; >= 0: free tx fifo length
 */
int UartGetFreeTxFifoLen(void);

/**
 * Write data to tx fifo
 * @param[in]   data : buffer start addr used for write
 *              len  : buffer length used for write
 * @return      < 0: failure; >= 0: actual size of the write
 */
int UartWrite(char *data, unsigned int len);

/**
 * Get received data length in rx fifo, that has't been read by user
 * @return      < 0: failure; >= 0: received data length
 */
int UartGetUsedRxFifoLen(void);

/**
 * Read data from rx fifo
 * @param[in]   data : buffer start addr used for read
 *              len  : buffer length used for read
 * @return      < 0: failure; >= 0: actual size of the read
 */
int UartRead(char *data, unsigned int len);

#endif
