/* Voice Signal Preprocess
 * Copyright (C) 1991-2017 NationalChip Co., Ltd
 *
 * uart.h: MCU UART driver header
 *
 */

#ifndef __MCU_UART__
#define __MCU_UART__

#include <common.h>

#define UART_PORT0 0
#define UART_PORT1 1

int UartInit(int port, uint32_t baudrate);
int UartSetBaudrate(int port, uint32_t baudrate);
void UartPutChar(int port, int ch);
int UartGetChar(int port);
int UartTryGetChar(int port, char *c);
void UartCompatiblePutChar(int port, int ch);
void UartEmptyFifo(int port);
int UartTstc(int port);

/**
 * Get free tx fifo length, that can be wrote by user
 * @param[in]   port : port number
 * @return      < 0: failure; >= 0: free tx fifo length
 */
int UartGetFreeTxFifoLen(int port);

/**
 * Write data to tx fifo
 * @param[in]   port : port number
 *              data : buffer start addr used for write
 *              len  : buffer length used for write
 * @return      < 0: failure; >= 0: actual size of the write
 */
int UartWrite(int port, const uint8_t *data, uint32_t len);

/**
 * Get received data length in rx fifo, that has't been read by user
 * @param[in]   port : port number
 * @return      < 0: failure; >= 0: received data length
 */
int UartGetUsedRxFifoLen(int port);

/**
 * Read data from rx fifo
 * @param[in]   port : port number
 *              data : buffer start addr used for read
 *              len  : buffer length used for read
 * @return      < 0: failure; >= 0: actual size of the read
 */
int UartRead(int port, uint8_t *data, uint32_t len);


int ConsoleInit(void);
void ConsolePutChar(int ch);
int ConsoleGetChar(void);
void ConsoleCompatiblePutChar(int ch);
int ConsoleTryGetChar(char *c);
int ConsoleTstc(void);
void ConsoleEmptyFifo(void);

#endif
