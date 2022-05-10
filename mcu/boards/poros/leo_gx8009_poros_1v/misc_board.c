/* Voice Signal Preprocess
 * Copyright (C) 2001-2019 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * misc_board.c: Misc settings
 *
 */

#include <autoconf.h>

#include <string.h>
#include <common.h>
#include <errno.h>
#include <misc_regs.h>

#include <driver/misc.h>

#include <driver/gpio.h>
#include <driver/i2c.h>
#include <driver/padmux.h>
#include <driver/pmu.h>
#include <driver/led_is31fl3236a.h>

#define LOG_TAG "[MISC]"

//=================================================================================================
// The table is for GX8010
static const PADMUX_PAD_CONFIG _pad_configs[] = {
/*   id| func // function0  | function1 | function2   | function3  | function4 */
    { 1, 0},  // POWERDOWN  | PD1PORT01 |
    { 2, 0},  // UART0RX    | PD1PORT02 |
    { 2, 1},  // UART0RX    | PD1PORT02 |
    { 3, 0},  // UART0TX    | PD1PORT03 |
  //{ 4, 1},  // OTPAVDDEN  | PD1PORT04 |
  //{ 5, 3},  // SDBGTDI    | DDBGTDI   | SNDBGTDI    | PD1PORT05
  //{ 6, 3},  // SDBGTDO    | DDBGTDO   | SNDBGTDO    | PD1PORT06
  //{ 7, 4},  // SDBGTMS    | DDBGTMS   | SNDBGTMS    | PCM1INBCLK | PD1PORT07
  //{ 8, 4},  // SDBGTCK    | DDBGTCK   | SNDBGTCK    | PCM1INLRCK | PD1PORT08
  //{ 9, 4},  // SDBGTRST   | DDBGTRST  | SNBGTRST    | PCM1INDAT0 | PD1PORT09
    {11, 0},  // PCM1INBCLK | PD1PORT11
    {12, 0},  // PCM1INLRCK | PD1PORT12
    {13, 0},  // PCM1INDAT0 | PD1PORT13
    {14, 0},  // PCMOUTMCLK | DUARTTX   | SNUARTTX    | PD1PORT14
    {15, 0},  // PCMOUTDAT0 | SPDIF     | PD1PORT15
    {16, 0},  // PCMOUTLRCK | PD1PORT16
    {17, 0},  // PCMOUTBCLK | PD1PORT17
  //{18, 1},  // UART1RX    | PD1PORT18
  //{19, 1},  // UART1TX    | PD1PORT19
  //{20, 2},  // DDBGTDI    | SNDBGTDI  | PD1PORT20
  //{21, 2},  // DDBGTDO    | SNDBGTDO  | PD1PORT21
  //{22, 2},  // DDBGTMS    | SNDBGTMS  | PD1PORT22
  //{23, 2},  // DDBGTCK    | SNDBGTCK  | PD1PORT23
  //{24, 2},  // DDBGTRST   | SNDBGTRST | PD1PORT24
  //{25, 2},  // DUARTTX    | SNUARTTX  | PD1PORT25
  //{26, 1},  // SDA0       | PD1PORT26
  //{27, 1},  // SCL0       | PD1PORT27
    {28, 0},  // SDA1       | PD1PORT28
    {29, 0},  // SCL1       | PD1PORT29
    {30, 0},  // PCM0INDAT1 | PDMDAT3   | PD1PORT30
    {31, 0},  // PCM0INDAT0 | PDMDAT2   | PD1PORT31
    {32, 0},  // PCM0INMCLK | PDMDAT1   | PD1PORT32
    {33, 0},  // PCM0INLRCK | PDMDAT0   | PCM0OUTLRCK | PD1PORT33
    {34, 0},  // PCM0INBCLK | PDMCLK    | PCM0OUTBCLK | PD1PORT34
  //{35, 1},  // IR         | PD1PORT35
};

#define BUS_ID  1
static int WriteReg(unsigned int chip_address, unsigned int reg_address, unsigned char tx_data)
{
    int ret = 0;
    ret = gx_i2c_tx(BUS_ID, chip_address, reg_address, &tx_data, 1);
//    printf ("0x%x,tx %x -- ret: %d\n", reg_address, tx_data, ret);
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

#define ES7243_CHIP_ADR_BASE 0x13  //ES7243 I2C ADDRESS 8λ��ַ��0x20
/*ES7243*/
void es7243_init(void)
{
    //set i2c bus speed to 20 kb/s
//    if (gx_i2c_set_speed(BUS_ID, 20) != 0) {
//        printf("set i2c bus speed error!");
//        return -1;
//    }

    // WriteReg(0x00, 0x01); //slave mode, software mode
    // WriteReg(0x06, 0x00);
    // WriteReg(0x05, 0x1B); //Mute ADC
    // WriteReg(0x01, 0x0C); //i2s -16bit
    // WriteReg(0x08, 0x43); //enable AIN, PGA GAIN = 27DB
    // WriteReg(0x05, 0x13); //un Mute ADC
    WriteReg(ES7243_CHIP_ADR_BASE, 0x00, 0x03); //master mode, software mode, single speed mode, mclk div = 1
    // WriteReg(0x05, 0x1B); //Mute ADC
    // WriteReg(0x06, 0x10); //RESET ADC
    WriteReg(ES7243_CHIP_ADR_BASE, 0x01, 0x0C); //i2s -16bit
    // WriteReg(0x02, 0x10); //MCLK / LRCK = 256
    // WriteReg(0x03, 0x04); //MCLK / BCLK = 4
    // WriteReg(0x04, 0x02); //CLK_ADC_DIV=2
    // WriteReg(0x0D, 0Xa0); //CSM in normal mode, OSR = 32
    WriteReg(ES7243_CHIP_ADR_BASE, 0x08, 0x43); //enable AIN, PGA GAIN = 27DB
    // WriteReg(0x06, 0x00); //UN RESET ADC
    // WriteReg(0x05, 0x13); //un Mute ADC

    // codec_write(ES7243_CHIP_ADR_BASE, 0x00, 0x01);//enter into hardware mode, internal ratio = 256
    // codec_write(ES7243_CHIP_ADR_BASE, 0x06, 0x18); //soft reset codec
    // codec_write(ES7243_CHIP_ADR_BASE, 0x07, 0x3f); //soft reset codec
    // codec_write(ES7243_CHIP_ADR_BASE, 0x08, 0x00); //soft reset codec
    // codec_write(ES7243_CHIP_ADR_BASE, 0x09, 0x80); //soft reset codec
    // codec_write(ES7243_CHIP_ADR_BASE, 0x01, 0x8f); //dsp for tdm mode, DSP-A, 16BIT, bclk normal
    // //codec_write(ES7243_CHIP_ADR_BASE+cnt, 0x01, 0xCF); //dsp for tdm mode, DSP-A, 16BIT, bclk invert
    // codec_write(ES7243_CHIP_ADR_BASE, 0x02, 0x10);
    // codec_write(ES7243_CHIP_ADR_BASE, 0x03, 0x04);
    // codec_write(ES7243_CHIP_ADR_BASE, 0x04, 0x02);
    // codec_write(ES7243_CHIP_ADR_BASE, 0x05, 0x1a);
    // codec_write(ES7243_CHIP_ADR_BASE, 0x07, 0x80);
    // codec_write(ES7243_CHIP_ADR_BASE, 0x08, 0x4b);//enable microphone input and pga gain for 27db, low power mode
    // codec_write(ES7243_CHIP_ADR_BASE, 0x09, 0x0F);
    // codec_write(ES7243_CHIP_ADR_BASE, 0x06, 0x00);
    // codec_write(ES7243_CHIP_ADR_BASE, 0x05, 0x13);
}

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

    es7243_init();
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

