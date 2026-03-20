/* Voice Signal Preprocess
 * Copyright (C) 2001-2023 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * misc_board.c: Misc settings for BOARD_GX8008_WUKONG_1V board
 *
 */

#include <autoconf.h>
#include <string.h>
#include <common.h>
#include <errno.h>
#include <misc_regs.h>

#include <driver/misc.h>
#include <driver/padmux.h>
#include <driver/gpio.h>
#include <driver/console.h>
#include <driver/extern_adc.h>

#include "include/board_config.h"

//=================================================================================================
// The table is for GX8008
static const PADMUX_PAD_CONFIG _pad_configs[] = {
/*  id | func // function0  | function1 | function2   | function3  | function4 */
    { 1, 1},  // POWERDOWN  | PD1PORT01 |
    { 2, 1},  // UART0RX    | PD1PORT02 |
    { 3, 1},  // UART0TX    | PD1PORT03 |
    { 4, 1},  // OTPAVDDEN  | PD1PORT04 |
    { 5, 3},  // SDBGTDI    | DDBGTDI   | SNDBGTDI    | PD1PORT05
    { 6, 3},  // SDBGTDO    | DDBGTDO   | SNDBGTDO    | PD1PORT06
    { 7, 4},  // SDBGTMS    | DDBGTMS   | SNDBGTMS    | PCM1INBCLK | PD1PORT07
    { 8, 4},  // SDBGTCK    | DDBGTCK   | SNDBGTCK    | PCM1INLRCK | PD1PORT08
    { 9, 4},  // SDBGTRST   | DDBGTRST  | SNBGTRST    | PCM1INDAT0 | PD1PORT09
    {14, 3},  // PCMOUTMCLK | DUARTTX   | SNUARTTX    | PD1PORT14
    {15, 2},  // PCMOUTDAT0 | SPDIF     | PD1PORT15
    {16, 1},  // PCMOUTLRCK | PD1PORT16
    {17, 1},  // PCMOUTBCLK | PD1PORT17
    {28, 0},  // SDA1       | PD1PORT28
    {29, 0},  // SCL1       | PD1PORT29
    {31, 0},  // PCM0INDAT0 | PDMDAT2   | PD1PORT31
    {32, 0},  // PCM0INMCLK | PDMDAT1   | PD1PORT32
    {33, 2},  // PCM0INLRCK | PDMDAT0   | PCM0OUTLRCK | PD1PORT33
    {34, 2},  // PCM0INBCLK | PDMCLK    | PCM0OUTBCLK | PD1PORT34
};

static int _BoardPadmuxSet(int pin_id, int function)
{

    for (int i = 0; i < ARRAY_SIZE(_pad_configs); i++) {
        int pad_function = PadMuxGetFunction(_pad_configs[i].pad_id);
        if (pin_id == _pad_configs[i].pad_id)
            if (pad_function != _pad_configs[i].pad_function) {
                PadMuxSetFunction(2, 0);
                PadMuxSetFunction(3, 0);
                ConsoleInit();
                printf("\npin %d function conflict!\n", pin_id);
                return -1;
            }
    }

    PadMuxSetFunction(pin_id, function);

    return 0;
}

void BoardSetUserPinMux(void)
{
    int ret = 0;

    // i2c1
    ret += _BoardPadmuxSet(28, 0);
    ret += _BoardPadmuxSet(29, 0);

    // uart0
    ret += _BoardPadmuxSet(2, 0);
    ret += _BoardPadmuxSet(3, 0);

    // dsp tx
    ret += _BoardPadmuxSet(14, 1);

    if (0 != ret) {
        PadMuxSetFunction(1, 0);
        PadMuxSetFunction(2, 0);
        PadMuxSetFunction(3, 0);
        PadMuxSetFunction(4, 0);
        ConsoleInit();
        printf("\n!!!pin set error!\nPlease check Board Options!!!");
        while(1);
    }

}

void BoardInit(void)
{
    int table_size = ARRAY_SIZE(_pad_configs);

    PadMuxInit(_pad_configs, table_size);

    for (int i = 0; i < table_size; i++) {
        int pad_function = PadMuxGetFunction(_pad_configs[i].pad_id);
        if (pad_function != _pad_configs[i].pad_function) {
            PadMuxSetFunction(1, 0);
            PadMuxSetFunction(2, 0);
            PadMuxSetFunction(3, 0);
            PadMuxSetFunction(4, 0);
            ConsoleInit();
            printf("Fail to setup Pad %d, should be %d, but %d!\n",
                   _pad_configs[i].pad_id,
                   _pad_configs[i].pad_function, pad_function);
        }
    }

    BoardSetUserPinMux();

    PadMuxDumpRegs();
    ConsoleInit();
#define I2C_BUS_ID (1)
    ES7210_ADC(I2C_BUS_ID, 0x40);
    ES7210_ADC(I2C_BUS_ID, 0x43);
}

void BoardDone(void)
{

}

//=================================================================================================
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
    switch (index)
    {
        case 0:
            break;
        default:
            break;
    }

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
