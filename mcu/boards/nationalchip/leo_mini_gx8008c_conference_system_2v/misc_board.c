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

#include <driver/misc.h>
#include <driver/padmux.h>
#include <driver/gpio.h>
#include <driver/uart.h>
#include <driver/i2c.h>

//=================================================================================================


//=================================================================================================
// The table is for GX8008B/C
static const PADMUX_PAD_CONFIG _pad_configs[] = {
/*   id| func // function0   | function1   | function2   | function3  | function4 */
    { 1, 1},  // UART1RX     | PD1PORT01
    { 2, 1},  // UART0RX     | PD1PORT02
    { 3, 1},  // UART0TX     | PD1PORT03
#ifdef CONFIG_MCU_ENABLE_UART_PRINTF
    { 4, 0},  // UART1TX     | OTP_AVDD_EN | PD1PORT04
#else
    { 4, 2},  // UART1TX     | OTP_AVDD_EN | PD1PORT04
#endif
    { 5, 3},  // SDBGTDI     | DDBGTDI     | UART0_RTS   | SDA0       | PD1PORT05
    { 6, 3},  // SDBGTDO     | DDBGTDO     | UART0_CTS   | SCL0       | PD1PORT06
    { 7, 3},  // SDBGTMS     | DDBGTMS     | SDA1        | PCM1INBCLK | PD1PORT07
    { 8, 3},  // SDBGTCK     | DDBGTCK     | SDA1        | PCM1INLRCK | PD1PORT08
    { 9, 3},  // SDBGTRST    | DDBGTRST    | SCL1        | PCM1INDAT0 | PD1PORT09
#ifdef CONFIG_DSP_ENABLE_PRINTF
    {10, 1},  // PCMOUTMCLK  | DUARTTX     | SDA0        | SPI1SCK    | PD1PORT14
//  {11, 3},  // PCMOUTDAT0  | SPI1MOSI    | SCL0        | PD1PORT15
//  {12, 2},  // PCMOUTLRCK  | SPI1CSn     | PD1PORT16
//  {13, 2},  // PCMOUTBCLK  | SPI1MISO    | PD1PORT17
#else
    {10, 4},  // PCMOUTMCLK  | DUARTTX     | SDA0        | SPI1SCK    | PD1PORT14
    {11, 0},  // PCMOUTDAT0  | SPI1MOSI    | SCL0        | PD1PORT15
    {12, 0},  // PCMOUTLRCK  | SPI1CSn     | PD1PORT16
    {13, 0},  // PCMOUTBCLK  | SPI1MISO    | PD1PORT17
#endif
    {14, 0},  // SPI0WP      | SDA1        | PD1PORT28
    {15, 0},  // SPI0HOLD    | SCL1        | PD1PORT29
//  {16, 2},  // PCM0INDAT0  | IR          | PD1PORT31
    {17, 2},  // PCM0INMCLK  | PDMDAT1     | PD1PORT32
    {18, 3},  // PCM0INLRCK  | PDMDAT0     | PCM0OUTLRCK | PD1PORT33
    {19, 3},  // PCM0INBCLK  | PDMCLK      | PCM0OUTBCLK | PD1PORT34
};




//======================================================================================================

#define BUS_ID  0

#include "AW88298/aw_base.h"
#include "AW88298/aw_audio_common.h"
#include "AW88298/aw882xx.h"
#include "AW88298/aw_params.h"

int aw_dev0_i2c_write_func(uint16_t dev_addr, uint8_t reg_addr,
                uint8_t *pdata, uint16_t len)
{
    if (gx_i2c_tx(BUS_ID, dev_addr, reg_addr, pdata, len) != 0) {
        return -1;
    } else {
        return 0;
    }
}

int aw_dev0_i2c_read_func(uint16_t dev_addr, uint8_t reg_addr,
                uint8_t *pdata, uint16_t len)
{
    if (gx_i2c_rx(BUS_ID, dev_addr, reg_addr, pdata, len) != 0) {
        return -1;
    } else {
        return 0;
    }
}

struct aw_fill_info fill_info[] = {
        {
            .dev_index = AW_DEV_0,
            .i2c_addr =0x34,
            .mix_chip_count = AW_DEV0_MIX_CHIP_NUM,
            .prof_info = g_dev0_prof_info,
            .i2c_read_func = aw_dev0_i2c_read_func,
            .i2c_write_func = aw_dev0_i2c_write_func,
            .reset_gpio_ctl = NULL,
        },
/*
        {
            .dev_index = AW_DEV_1,
            .i2c_addr =0x37,
            .mix_chip_count = AW_DEV1_MIX_CHIP_NUM,
            .prof_info = g_dev1_prof_info,
            .i2c_read_func = aw_dev1_i2c_read_func,
            .i2c_write_func = aw_dev1_i2c_write_func,
            .reset_gpio_ctl = aw_dev1_reset_gpio_ctl,
        },
*/
};

void AW88298_Initialize(void)
{
    /*awinic:Control interface of dev0*/
    /*awinic:initialization*/
    aw88xx_hal_iface_fops->init((void *)&fill_info[AW_DEV_0]);
    /*awinic:set mode id 0, "aw_params.h" contains id information*/
    aw88xx_hal_iface_fops->set_profile_byname(AW_DEV_0, "Music");
    /*awinic:The platform needs to output I2s first, and then ctl start*/
    aw88xx_hal_iface_fops->ctrl_state(AW_DEV_0, START);
    // 设置增益
    aw882xx_set_volume(0,22);

}

//=================================================================================================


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

}

void BoardDone(void)
{

}
//-------------------------------------------------------------------------------------------------
void BoardSuspend(void)
{
    // Turn off LED Output Enable


    // Turn Down Core 1.1 Voltage
    GpioEnablePWM(5, 1000*1000, 60);
    GpioSetDirection(5, GPIO_DIRECTION_OUTPUT);
}

void BoardResume(void)
{
    // Recover Core 1.1 Voltage
    GpioSetDirection(5, GPIO_DIRECTION_INPUT);
    GpioDisablePWM(5);

    // Turn on External Amplifier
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
