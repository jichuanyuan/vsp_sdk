/* Voice Signal Preprocess
 * Copyright (C) 2001-2021 NationalChip Co., Ltd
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
// The table is for GX8008B/C
static const PADMUX_PAD_CONFIG _pad_configs[] = {
/*   id| func // function0   | function1   | function2   | function3  | function4 */
    { 1, 0},  // UART1RX     | PD1PORT01
    { 2, 0},  // UART0RX     | PD1PORT02
    { 3, 0},  // UART0TX     | PD1PORT03
    { 4, 0},  // UART1TX     | OTP_AVDD_EN | PD1PORT04
    { 5, 3},  // SDBGTDI     | DDBGTDI     | UART0_RTS   | SDA0       | PD1PORT05
    { 6, 3},  // SDBGTDO     | DDBGTDO     | UART0_CTS   | SCL0       | PD1PORT06
    { 7, 3},  // SDBGTMS     | DDBGTMS     | SDA1        | PCM1INBCLK | PD1PORT07
    { 8, 3},  // SDBGTCK     | DDBGTCK     | SDA1        | PCM1INLRCK | PD1PORT08
    { 9, 3},  // SDBGTRST    | DDBGTRST    | SCL1        | PCM1INDAT0 | PD1PORT09
    {10, 0},  // PCM0OUTMCLK | DUARTTX     | SDA0        | SPI1SCK    | PD1PORT14
  {11, 0},  // PCM0OUTAT0  | SPI1MOSI    | SCL0        | PD1PORT15
  {12, 0},  // PCM0OUTLRCK | SPI1CSn     | PD1PORT16
    {13, 0},  // PCM0OUTBCLK | SPI1MISO    | PD1PORT17
    {14, 0},  // SPI0WP      | SDA1        | PD1PORT28
    {15, 0},  // SPI0HOLD    | SCL1        | PD1PORT29
//  {16, 2},  // PCM0INDAT0  | IR          | PD1PORT31
    {17, 2},  // PCM0INMCLK  | PDMDAT1     | PD1PORT32
    {18, 3},  // PCM0INLRCK  | PDMDAT0     | PCM0OUTLRCK | PD1PORT33
    {19, 3},  // PCM0INBCLK  | PDMCLK      | PCM0OUTBCLK | PD1PORT34
};


#define BUS_ID  0
#define ES7243_CHIP_ADR_BASE 0x13  //ES7243 I2C ADDRESS 8λ��ַ��0x20
#define ES8156_CHIP_ADR_BASE 0x08    //ES8156 I2C ADDRESS 8λ��ַ��0x20
#define ES7243E_CHIP_ADR_BASE 0x14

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

void es7243e_init(void)
{
    //set i2c bus speed to 20 kb/s
    if (gx_i2c_set_speed(BUS_ID, 20) != 0) {
        printf("set i2c bus speed error!");
        return;
    }

    WriteReg(ES7243E_CHIP_ADR_BASE, 0x02, 0x00);
    WriteReg(ES7243E_CHIP_ADR_BASE, 0x03, 0x20);
    WriteReg(ES7243E_CHIP_ADR_BASE, 0x0D, 0x00);
    WriteReg(ES7243E_CHIP_ADR_BASE, 0x04, 0x01);//MCLK/LRCLK=256
    WriteReg(ES7243E_CHIP_ADR_BASE, 0x05, 0x00);
    WriteReg(ES7243E_CHIP_ADR_BASE, 0x07, 0x00);
    WriteReg(ES7243E_CHIP_ADR_BASE, 0x09, 0xe0);
    WriteReg(ES7243E_CHIP_ADR_BASE, 0x0a, 0xa0);
    WriteReg(ES7243E_CHIP_ADR_BASE, 0x0b, 0x0C);//0x0c:i2s-16bit   0x0f:dsp for tdm mode, DSP-A, 16BIT, bclk normal
    WriteReg(ES7243E_CHIP_ADR_BASE, 0x0c, 0x00);//0x08:NFS mode
    WriteReg(ES7243E_CHIP_ADR_BASE, 0x0e, 0xbf);
    WriteReg(ES7243E_CHIP_ADR_BASE, 0x0f, 0x80);
    WriteReg(ES7243E_CHIP_ADR_BASE, 0x14, 0x0c);
    WriteReg(ES7243E_CHIP_ADR_BASE, 0x15, 0x0c);
    WriteReg(ES7243E_CHIP_ADR_BASE, 0x18, 0x06);
    WriteReg(ES7243E_CHIP_ADR_BASE, 0x19, 0x77);
    WriteReg(ES7243E_CHIP_ADR_BASE, 0x1a, 0xf4);
    WriteReg(ES7243E_CHIP_ADR_BASE, 0x1b, 0x66);
    WriteReg(ES7243E_CHIP_ADR_BASE, 0x1c, 0x44);
    WriteReg(ES7243E_CHIP_ADR_BASE, 0x1e, 0x00);
    WriteReg(ES7243E_CHIP_ADR_BASE, 0x1f, 0x0c);
    WriteReg(ES7243E_CHIP_ADR_BASE, 0x20, 0x1e);
    WriteReg(ES7243E_CHIP_ADR_BASE, 0x21, 0x1e);
    WriteReg(ES7243E_CHIP_ADR_BASE, 0x00, 0xc0);
    WriteReg(ES7243E_CHIP_ADR_BASE, 0x01, 0x3a);
    WriteReg(ES7243E_CHIP_ADR_BASE, 0x16, 0x3f);
    WriteReg(ES7243E_CHIP_ADR_BASE, 0x16, 0x00);
}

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
void es8156_Initialize(void)
{
    WriteReg(ES8156_CHIP_ADR_BASE, 0x18,0x00);
    WriteReg(ES8156_CHIP_ADR_BASE, 0x20,0x2A);
    WriteReg(ES8156_CHIP_ADR_BASE, 0x21,0x16);
    WriteReg(ES8156_CHIP_ADR_BASE, 0x22,0x08);
    WriteReg(ES8156_CHIP_ADR_BASE, 0x23,0x8A);
    WriteReg(ES8156_CHIP_ADR_BASE, 0x0A,0x01);
    WriteReg(ES8156_CHIP_ADR_BASE, 0x0B,0x01);
    WriteReg(ES8156_CHIP_ADR_BASE, 0x14,0xBF);
    WriteReg(ES8156_CHIP_ADR_BASE, 0x01,0xA1);
    WriteReg(ES8156_CHIP_ADR_BASE, 0x09,0x02);
    WriteReg(ES8156_CHIP_ADR_BASE, 0x02,0x84);
    WriteReg(ES8156_CHIP_ADR_BASE, 0x0D,0x14);
    WriteReg(ES8156_CHIP_ADR_BASE, 0x08,0x3F);
    WriteReg(ES8156_CHIP_ADR_BASE, 0x00,0x02);
    WriteReg(ES8156_CHIP_ADR_BASE, 0x00,0x03);
    WriteReg(ES8156_CHIP_ADR_BASE, 0x25,0x20);

#if 0
    ReadReg(ES8156_CHIP_ADR_BASE, 0x18,NULL);
    ReadReg(ES8156_CHIP_ADR_BASE, 0x20,NULL);
    ReadReg(ES8156_CHIP_ADR_BASE, 0x21,NULL);
    ReadReg(ES8156_CHIP_ADR_BASE, 0x22,NULL);
    ReadReg(ES8156_CHIP_ADR_BASE, 0x23,NULL);
    ReadReg(ES8156_CHIP_ADR_BASE, 0x0A,NULL);
    ReadReg(ES8156_CHIP_ADR_BASE, 0x0B,NULL);
    ReadReg(ES8156_CHIP_ADR_BASE, 0x14,NULL);
    ReadReg(ES8156_CHIP_ADR_BASE, 0x01,NULL);
    ReadReg(ES8156_CHIP_ADR_BASE, 0x09,NULL);
    ReadReg(ES8156_CHIP_ADR_BASE, 0x02,NULL);
    ReadReg(ES8156_CHIP_ADR_BASE, 0x0D,NULL);
    ReadReg(ES8156_CHIP_ADR_BASE, 0x08,NULL);
    ReadReg(ES8156_CHIP_ADR_BASE, 0x00,NULL);
    ReadReg(ES8156_CHIP_ADR_BASE, 0x00,NULL);
    ReadReg(ES8156_CHIP_ADR_BASE, 0x25,NULL);
#endif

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

    // Init Uart0 for serial protocol interaction
    UartInit(UART_PORT0, 1000000);

//    es8156_Initialize();
    es7243e_init();
}

void BoardDone(void)
{

}
//-------------------------------------------------------------------------------------------------
void BoardSuspend(void)
{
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
