/* Voice Signal Preprocess
 * Copyright (C) 2001-2019 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * console.c: MCU CONSOLE driver
 *
 */
#include <common.h>
#include <driver/uart.h>
#include <board_config.h>

static int console_port = 0;

#define CONSOLE_PORT     CONFIG_SERIAL_PORT
#define CONSOLE_BAUDRATE CONFIG_SERIAL_BAUD_RATE

int ConsoleInit(void)
{
    console_port = CONSOLE_PORT;
    return UartInit(console_port, CONSOLE_BAUDRATE);
}

void ConsolePutChar(int ch)
{
    UartPutChar(console_port, ch);
}

int ConsoleGetChar(void)
{
    return UartGetChar(console_port);
}

void ConsoleCompatiblePutChar(int ch)
{
    UartCompatiblePutChar(console_port, ch);
}

int ConsoleTryGetChar(char *c)
{
    return UartTryGetChar(console_port, c);
}

int ConsoleTstc(void)
{
    return UartTstc(console_port);
}

void ConsoleEmptyFifo(void)
{
    UartEmptyFifo(console_port);
}
