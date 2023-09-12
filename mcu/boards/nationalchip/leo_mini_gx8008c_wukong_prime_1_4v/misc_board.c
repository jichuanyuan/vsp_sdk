/* Voice Signal Preprocess
 * Copyright (C) 2001-2022 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * misc_board.c: Misc settings for for GX8008C_WUKONG_PRIME_V1.0_20190522 board
 *
 */

#include <string.h>
#include <common.h>
#include <errno.h>
#include <misc_regs.h>

#include "include/board_config.h"
#include <driver/misc.h>
#include <driver/padmux.h>
#include <driver/gpio.h>
#include <driver/uart.h>
#include <driver/console.h>

//=================================================================================================
// GPIO For LED
#define UAC_LED_PORT_R 15
#define UAC_LED_PORT_G 16
#define UAC_LED_PORT_B 17

//=================================================================================================
// The table is for GX8008B/C
static const PADMUX_PAD_CONFIG _pad_configs[] = {
/*   id| func // function0   | function1   | function2   | function3  | function4 */
    { 1, 1},  // UART1RX     | PD1PORT01
    { 2, 1},  // UART0RX     | PD1PORT02
    { 3, 1},  // UART0TX     | PD1PORT03
    { 4, 2},  // UART1TX     | OTP_AVDD_EN | PD1PORT04
    { 5, 4},  // SDBGTDI     | DDBGTDI     | UART0_RTS   | SDA0       | PD1PORT05
    { 6, 4},  // SDBGTDO     | DDBGTDO     | UART0_CTS   | SCL0       | PD1PORT06
    { 7, 4},  // SDBGTMS     | DDBGTMS     | SDA1        | PCM1INBCLK | PD1PORT07
    { 8, 4},  // SDBGTCK     | DDBGTCK     | SDA1        | PCM1INLRCK | PD1PORT08
    { 9, 4},  // SDBGTRST    | DDBGTRST    | SCL1        | PCM1INDAT0 | PD1PORT09
    {10, 4},  // PCMOUTMCLK  | DUARTTX     | SDA0        | SPI1SCK    | PD1PORT14
    {11, 3},  // PCMOUTDAT0  | SPI1MOSI    | SCL0        | PD1PORT15
    {12, 2},  // PCMOUTLRCK  | SPI1CSn     | PD1PORT16
    {13, 2},  // PCMOUTBCLK  | SPI1MISO    | PD1PORT17
    {14, 0},  // SPI0WP      | SDA1        | PD1PORT28
    {15, 0},  // SPI0HOLD    | SCL1        | PD1PORT29
    {16, 2},  // PCM0INDAT0  | IR          | PD1PORT31
    {17, 2},  // PCM0INMCLK  | PDMDAT1     | PD1PORT32
    {18, 3},  // PCM0INLRCK  | PDMDAT0     | PCM0OUTLRCK | PD1PORT33
    {19, 3},  // PCM0INBCLK  | PDMCLK      | PCM0OUTBCLK | PD1PORT34
};
static const char s_gpio_fun[] = {1, 1, 1, 2, 4, 4, 4, 4, 4, 4, 3, 2, 2, 2, 2, 2, 2, 3, 3};

static int _BoardPadmuxSet(int pin_id, int function)
{

    for (int i = 0; i < ARRAY_SIZE(_pad_configs); i++) {
        int pad_function = PadMuxGetFunction(_pad_configs[i].pad_id);
        if (pin_id == _pad_configs[i].pad_id)
            if (pad_function != _pad_configs[i].pad_function) {
                PadMuxSetFunction(1, 0);
                PadMuxSetFunction(2, 0);
                PadMuxSetFunction(3, 0);
                PadMuxSetFunction(4, 0);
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

#if (defined CONFIG_BOARD_HAS_DMIC) || (defined CONFIG_BOARD_HAS_DMIC_REF)
    ret += _BoardPadmuxSet(17, 1);
    ret += _BoardPadmuxSet(18, 1);
    ret += _BoardPadmuxSet(19, 1);

#endif

#ifdef CONFIG_BOARD_HAS_I2S_REF
    ret += _BoardPadmuxSet(7, 3);
    ret += _BoardPadmuxSet(8, 3);
    ret += _BoardPadmuxSet(9, 3);
#endif

#ifdef CONFIG_BOARD_HAS_I2S_OUT
    ret += _BoardPadmuxSet(10, 0);
    ret += _BoardPadmuxSet(11, 0);
    ret += _BoardPadmuxSet(12, 0);
    ret += _BoardPadmuxSet(13, 0);
#endif

#ifdef CONFIG_BOARD_HAS_I2C0
    ret += _BoardPadmuxSet(5, 3);
    ret += _BoardPadmuxSet(6, 3);

#endif

#ifdef CONFIG_BOARD_HAS_I2C1
    ret += _BoardPadmuxSet(8, 2);
    ret += _BoardPadmuxSet(9, 2);
#endif

#ifdef CONFIG_BOARD_HAS_UART0
    ret += _BoardPadmuxSet(2, 0);
    ret += _BoardPadmuxSet(3, 0);
#endif

#ifdef CONFIG_BOARD_HAS_UART1
    ret += _BoardPadmuxSet(1, 0);
    ret += _BoardPadmuxSet(4, 0);
#endif

#ifdef CONFIG_BOARD_HAS_DSP_UART
    ret += _BoardPadmuxSet(10, 1);
#endif

#ifdef CONFIG_BOARD_HAS_SPI1
    ret += _BoardPadmuxSet(10, 3);
    ret += _BoardPadmuxSet(11, 1);
    ret += _BoardPadmuxSet(12, 1);
    ret += _BoardPadmuxSet(13, 1);
#endif

#ifdef CONFIG_BOARD_HAS_LED_G
    ret += _BoardPadmuxSet(16, 2);
#endif

#ifdef CONFIG_BOARD_HAS_LED_B
    ret += _BoardPadmuxSet(17, 2);
#endif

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

static const char s_gpio_port[] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 14, 15, 16, 17, 28, 29, 31, 32, 33, 34};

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

    for (int i = (sizeof(s_gpio_port) - 1); i >= 0 ; --i) {
        GpioSetDirection(s_gpio_port[i], GPIO_DIRECTION_OUTPUT);
        GpioSetLevel(s_gpio_port[i], GPIO_LEVEL_LOW);
    }

    BoardSetUserPinMux();

    // 重设外部flash所必须的SPI0管脚复用
    PadMuxSetFunction(14, 0);
    PadMuxSetFunction(15, 0);

    PadMuxDumpRegs();

    // Init Uart0 for serial protocol interaction
    UartInit(UART_PORT0, 460800);
}

void BoardDone(void)
{

}
//-------------------------------------------------------------------------------------------------
void BoardSuspend(void)
{
    // Turn off External Amplifier
    GpioSetDirection(CONFIG_BOARD_GPIO_MUTE_SPK, GPIO_DIRECTION_INPUT);

    // Turn off LED Output Enable
    // GpioSetDirection(UAC_LED_PORT_R, GPIO_DIRECTION_OUTPUT);
    GpioSetDirection(UAC_LED_PORT_G, GPIO_DIRECTION_OUTPUT);
    GpioSetDirection(UAC_LED_PORT_B, GPIO_DIRECTION_OUTPUT);
    // GpioSetLevel(UAC_LED_PORT_R, GPIO_LEVEL_HIGH);
    GpioSetLevel(UAC_LED_PORT_G, GPIO_LEVEL_HIGH);
    GpioSetLevel(UAC_LED_PORT_B, GPIO_LEVEL_HIGH);
}

void BoardResume(void)
{
    // Turn on External Amplifier
    GpioSetDirection(CONFIG_BOARD_GPIO_MUTE_SPK, GPIO_DIRECTION_OUTPUT);
}
//=================================================================================================
// LED
int LedInit(void)
{
    // GpioSetDirection(UAC_LED_PORT_R, GPIO_DIRECTION_OUTPUT);
    GpioSetDirection(UAC_LED_PORT_G, GPIO_DIRECTION_OUTPUT);
    GpioSetDirection(UAC_LED_PORT_B, GPIO_DIRECTION_OUTPUT);
    // GpioSetLevel(UAC_LED_PORT_R, GPIO_LEVEL_HIGH);
    GpioSetLevel(UAC_LED_PORT_G, GPIO_LEVEL_HIGH);
    GpioSetLevel(UAC_LED_PORT_B, GPIO_LEVEL_HIGH);

    return 0;
}

int LedSetPixel(unsigned int index, LED_PIXEL pixel)
{
    switch (index)
    {
        case 0:
            GpioEnablePWM(UAC_LED_PORT_G, 25500, (unsigned int)(100 * (0xff - (pixel.bits.g ? pixel.bits.g : -1))) >> 8);
            GpioEnablePWM(UAC_LED_PORT_B, 25500, (unsigned int)(100 * (0xff - (pixel.bits.b ? pixel.bits.b : -1))) >> 8);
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
    // GpioSetLevel(UAC_LED_PORT_R, GPIO_LEVEL_HIGH);
    GpioSetLevel(UAC_LED_PORT_G, GPIO_LEVEL_HIGH);
    GpioSetLevel(UAC_LED_PORT_B, GPIO_LEVEL_HIGH);

    return 0;
}

