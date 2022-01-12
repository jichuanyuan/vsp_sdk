#include <autoconf.h>
#include <common.h>
#include <driver/i2c.h>

#define BUS_ID 1
#define ES7243_CHIP_ADDR_BASE 0x13
static unsigned int _i2c_bus = 1;

static int _WriteReg(unsigned int reg_address, unsigned char tx_data)
{
    int ret = 0;
    ret = gx_i2c_tx(BUS_ID, ES7243_CHIP_ADDR_BASE, reg_address, &tx_data, 1);
    printf("send 0x%x -- ret: %d\n", reg_address, ret);
    return ret;
}

void es7243_init(unsigned int i2c_bus)
{
    _i2c_bus = i2c_bus;

    // set i2c bus speed to 20 kb/s
    if (gx_i2c_set_speed(BUS_ID, 20) != 0)
    {
        printf("set i2c bus speed error!");
        return;
    }

    // _WriteReg(0x00, 0x01); //slave mode, softare mode
    // _WriteReg(0x06, 0x00);
    // _WriteReg(0x05, 0x1B); //Mute ADC
    // _WriteReg(0x01, 0x0C); //i2s -16bit
    // _WriteReg(0x08, 0x43); //enable AIN, PGA GAIN = 27DB
    // _WriteReg(0x05, 0x13); //un Mute ADC

    _WriteReg(0x00, 0x03); // master mode, softare mode, single speed mode, mclk div = 1
    // _WriteReg(0x05, 0x1B); //Mute ADC
    // _WriteReg(0x06, 0x10); //RESET ADC
    _WriteReg(0x01, 0x0C); // i2s -16bit
    // _WriteReg(0x02, 0x10); //MCLK / LRCK = 256
    // _WriteReg(0x03, 0x04); //MCLK / BCLK = 4
    // _WriteReg(0x04, 0x02); //CLK_ADC_DIV=2
    // _WriteReg(0x0D, 0Xa0); //CSM in normal mode, OSR = 32
    _WriteReg(0x08, 0x21); // enable AIN, PGA GAIN = 27DB
    // _WriteReg(0x06, 0x00); //UN RESET ADC
    // _WriteReg(0x05, 0x13); //un Mute ADC
}
