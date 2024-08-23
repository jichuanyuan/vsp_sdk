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

#include "include/board_config.h"

//=================================================================================================
// GPIO For LED
#if defined (CONFIG_BOARD_GX8008_WUKONG_1V0)
# define UAC_LED_PORT_R             5
# define UAC_LED_PORT_G             6
# define UAC_LED_PORT_B             7
# define CONFIG_LED_BRIGHT_LEVEL    0   /* 0:低电平亮, 1:高电平亮 */
#endif

//=================================================================================================
// The table is for GX8008
#if defined (CONFIG_BOARD_GX8008_WUKONG_1V0)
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
    {28, 1},  // SDA1       | PD1PORT28
    {29, 1},  // SCL1       | PD1PORT29
    {31, 2},  // PCM0INDAT0 | PDMDAT2   | PD1PORT31
    {32, 2},  // PCM0INMCLK | PDMDAT1   | PD1PORT32
    {33, 3},  // PCM0INLRCK | PDMDAT0   | PCM0OUTLRCK | PD1PORT33
    {34, 3},  // PCM0INBCLK | PDMCLK    | PCM0OUTBCLK | PD1PORT34
};
#endif
//=================================================================================================


#ifdef CONFIG_BOARD_HAS_ES8156
#define BUS_ID  1

//#define ES8156_CHIP_ADR_BASE 0x08    //ES8156 I2C ADDRESS 8bit 0x10
#define ES8156_CHIP_ADR_BASE CONFIG_ES8156_I2C_CHIP_ADDR    //ES8156 I2C ADDRESS 8bit 0x10


static int WriteReg(unsigned int chip_address, unsigned int reg_address, unsigned char tx_data)
{
    int ret = 0;
    ret = gx_i2c_tx(BUS_ID, chip_address, reg_address, &tx_data, 1);
    // printf ("0x%x,tx %x -- ret: %d\n", reg_address, tx_data, ret);
    return ret;
}

static int ReadReg(unsigned int chip_address, unsigned int reg_address, unsigned char *rx_data)
{
    unsigned char rx;
    if (rx_data == NULL)
        rx_data = &rx;

    int ret = 0;
    ret = gx_i2c_rx(BUS_ID, chip_address, reg_address, rx_data, 1);
//    printf("0x%x,rx %x -- ret: %d\n", reg_address, *rx_data, ret);
    return ret;

}

void es8156_Initialize(void)
{
    WriteReg(ES8156_CHIP_ADR_BASE, 0x18,0x00);
    WriteReg(ES8156_CHIP_ADR_BASE, 0x20,0x2A);
    WriteReg(ES8156_CHIP_ADR_BASE, 0x21,0x16);
    WriteReg(ES8156_CHIP_ADR_BASE, 0x22,0x08);
    WriteReg(ES8156_CHIP_ADR_BASE, 0x23,0x8A);
    WriteReg(ES8156_CHIP_ADR_BASE, 0x0A,0x01);
    WriteReg(ES8156_CHIP_ADR_BASE, 0x0B,0x01);
    WriteReg(ES8156_CHIP_ADR_BASE, 0x14,0xCB);
    WriteReg(ES8156_CHIP_ADR_BASE, 0x01,0xA1);
    WriteReg(ES8156_CHIP_ADR_BASE, 0x09,0x02);
    WriteReg(ES8156_CHIP_ADR_BASE, 0x02,0x84);
    WriteReg(ES8156_CHIP_ADR_BASE, 0x0D,0x14);
    WriteReg(ES8156_CHIP_ADR_BASE, 0x08,0x3F);
    WriteReg(ES8156_CHIP_ADR_BASE, 0x00,0x02);
    WriteReg(ES8156_CHIP_ADR_BASE, 0x00,0x03);
    WriteReg(ES8156_CHIP_ADR_BASE, 0x25,0x20);

}
#endif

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

#if (defined CONFIG_BOARD_GX8008_WUKONG_HAS_DMIC) || (defined CONFIG_BOARD_GX8008_WUKONG_HAS_DMIC_REF)
    ret += _BoardPadmuxSet(31, 1);
    ret += _BoardPadmuxSet(32, 1);
    ret += _BoardPadmuxSet(33, 1);
    ret += _BoardPadmuxSet(34, 1);

#endif

#ifdef CONFIG_BOARD_HAS_I2S_REF
    ret += _BoardPadmuxSet(7, 3);
    ret += _BoardPadmuxSet(8, 3);
    ret += _BoardPadmuxSet(9, 3);
#endif

#ifdef CONFIG_BOARD_HAS_I2S_OUT
    ret += _BoardPadmuxSet(14, 0);
    ret += _BoardPadmuxSet(15, 0);
    ret += _BoardPadmuxSet(16, 0);
    ret += _BoardPadmuxSet(17, 0);
#endif

#ifdef CONFIG_BOARD_HAS_DAC_OUT
    ret += _BoardPadmuxSet(9, 4);
#endif

#ifdef CONFIG_BOARD_HAS_I2C1
    ret += _BoardPadmuxSet(28, 0);
    ret += _BoardPadmuxSet(29, 0);
#endif

#ifdef CONFIG_BOARD_HAS_UART0
    ret += _BoardPadmuxSet(2, 0);
    ret += _BoardPadmuxSet(3, 0);
#endif

#ifdef CONFIG_BOARD_HAS_DSP_UART
    ret += _BoardPadmuxSet(14, 1);
#endif

#ifdef CONFIG_BOARD_HAS_LED_R
    ret += _BoardPadmuxSet(5, 3);
#endif

#ifdef CONFIG_BOARD_HAS_LED_G
    ret += _BoardPadmuxSet(6, 3);
#endif

#ifdef CONFIG_BOARD_HAS_LED_B
    ret += _BoardPadmuxSet(7, 4);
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

    PadMuxDumpRegs();

#ifdef CONFIG_BOARD_HAS_ES8156
    es8156_Initialize();
#endif
}

void BoardDone(void)
{

}

//=================================================================================================
void BoardSuspend(void)
{
    // Turn off External Amplifier
    GpioSetDirection(CONFIG_BOARD_GPIO_MUTE_SPK, GPIO_DIRECTION_INPUT);

    // Turn off LED Output Enable
    GpioSetDirection(UAC_LED_PORT_R, GPIO_DIRECTION_OUTPUT);
    GpioSetDirection(UAC_LED_PORT_G, GPIO_DIRECTION_OUTPUT);
    GpioSetDirection(UAC_LED_PORT_B, GPIO_DIRECTION_OUTPUT);
    GpioSetLevel(UAC_LED_PORT_R, !CONFIG_LED_BRIGHT_LEVEL);
    GpioSetLevel(UAC_LED_PORT_G, !CONFIG_LED_BRIGHT_LEVEL);
    GpioSetLevel(UAC_LED_PORT_B, !CONFIG_LED_BRIGHT_LEVEL);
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
    GpioSetDirection(UAC_LED_PORT_R, GPIO_DIRECTION_OUTPUT);
    GpioSetDirection(UAC_LED_PORT_G, GPIO_DIRECTION_OUTPUT);
    GpioSetDirection(UAC_LED_PORT_B, GPIO_DIRECTION_OUTPUT);
    GpioSetLevel(UAC_LED_PORT_R, !CONFIG_LED_BRIGHT_LEVEL);
    GpioSetLevel(UAC_LED_PORT_G, !CONFIG_LED_BRIGHT_LEVEL);
    GpioSetLevel(UAC_LED_PORT_B, !CONFIG_LED_BRIGHT_LEVEL);

    return 0;
}

int LedSetPixel(unsigned int index, LED_PIXEL pixel)
{
    switch (index)
    {
        case 0:
            GpioEnablePWM(UAC_LED_PORT_R, 25500, (unsigned int)(100 * (0xff - (pixel.bits.r ? pixel.bits.r : -1))) >> 8);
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
    GpioDisablePWM(UAC_LED_PORT_R);
    GpioDisablePWM(UAC_LED_PORT_G);
    GpioDisablePWM(UAC_LED_PORT_B);

    return 0;
}
