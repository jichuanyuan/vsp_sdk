/* Voice Signal Preprocess
 * Copyright (C) 2001-2019 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * misc_board.c: Misc settings for for GX8008C_CARKIT_V1.0_20190620 board
 *
 */

#include <string.h>
#include <common.h>
#include <errno.h>
#include <misc_regs.h>
#include <board_config.h>

#include <driver/misc.h>
#include <driver/padmux.h>
#include <driver/gpio.h>
#include <driver/uart.h>

#include <driver/uart_message.h>

#define BT_CODE_ADDR_START 0x200000
#define BT_FLASH_LEN 253

#define MSG_SERIAL_PORT 0
#define MSG_SERIAL_BAUD_RATE 460800

//=================================================================================================
// The table is for GX8008B/C
static const PADMUX_PAD_CONFIG _pad_configs[] = {
/*   id| func // function0   | function1   | function2   | function3  | function4 */
    { 1, 0},  // UART1RX     | PD1PORT01
    { 2, 0},  // UART0RX     | PD1PORT02
    { 3, 0},  // UART0TX     | PD1PORT03
    { 4, 0},  // UART1TX     | OTP_AVDD_EN | PD1PORT04
    { 5, 4},  // SDBGTDI     | DDBGTDI     | UART0_RTS   | SDA0       | PD1PORT05
//  { 6, 4},  // SDBGTDO     | DDBGTDO     | UART0_CTS   | SCL0       | PD1PORT06
//  { 7, 4},  // SDBGTMS     | DDBGTMS     | SDA1        | PCM1INBCLK | PD1PORT07
//  { 8, 4},  // SDBGTCK     | DDBGTCK     | SDA1        | PCM1INLRCK | PD1PORT08
//  { 9, 4},  // SDBGTRST    | DDBGTRST    | SCL1        | PCM1INDAT0 | PD1PORT09
    {10, 1},  // PCMOUTMCLK  | DUARTTX     | SDA0        | SPI1SCK    | PD1PORT14
//  {11, 3},  // PCMOUTDAT0  | SPI1MOSI    | SCL0        | PD1PORT15
//  {12, 2},  // PCMOUTLRCK  | SPI1CSn     | PD1PORT16
//  {13, 2},  // PCMOUTBCLK  | SPI1MISO    | PD1PORT17
    {14, 2},  // SPI0WP      | SDA1        | PD1PORT28
    {15, 0},  // SPI0HOLD    | SCL1        | PD1PORT29
//  {16, 2},  // PCM0INDAT0  | IR          | PD1PORT31
//  {17, 2},  // PCM0INMCLK  | PDMDAT1     | PD1PORT32
//  {18, 3},  // PCM0INLRCK  | PDMDAT0     | PCM0OUTLRCK | PD1PORT33
//  {19, 3},  // PCM0INBCLK  | PDMCLK      | PCM0OUTBCLK | PD1PORT34
};

void BoardInit(void)
{
    int table_size = ARRAY_SIZE(_pad_configs);

    PadMuxInit(_pad_configs, table_size);

    for (int i = 0; i < table_size; i++) {
        int pad_function = PadMuxGetFunction(_pad_configs[i].pad_id);
        if (pad_function != _pad_configs[i].pad_function)
            printf("Fail to setup Pad %d, should be %d, but %d!\n",
                   _pad_configs[i].pad_id,
                   _pad_configs[i].pad_function, pad_function);
    }

    PadMuxDumpRegs();

    // Init Uart0 for serial protocol interaction
    UartInit(UART_PORT0, 460800);

    GpioSetDirection(CONFIG_BOARD_GPIO_RESET_BT, GPIO_DIRECTION_OUTPUT);
    GpioSetDirection(CONFIG_BOARD_GPIO_LED01, GPIO_DIRECTION_OUTPUT);
    GpioSetLevel(CONFIG_BOARD_GPIO_RESET_BT, GPIO_LEVEL_HIGH);
    GpioSetLevel(CONFIG_BOARD_GPIO_LED01, GPIO_LEVEL_HIGH);
}

void BoardDone(void)
{

}
//-------------------------------------------------------------------------------------------------
void BoardSuspend(void)
{

}

void BoardResume(void)
{

}
//=================================================================================================
// LED
int LedInit(void)
{
    return 0;
}

int LedSetPixel(unsigned int index, LED_PIXEL pixel)
{
    return 0;
}

int LedFlush(void)
{
    return 0;
}

int LedDone(void)
{
    return 0;
}

