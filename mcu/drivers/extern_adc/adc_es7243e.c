#include <autoconf.h>
#include <common.h>
#include <driver/i2c.h>

#define ES7243E_CHIP_ADDR_BASE0 0x10 // 0010 AD2(0) AD1(0) AD0(0)
// #define ES7243E_CHIP_ADDR_BASE1 0x14 // 0010 AD2(1) AD1(0) AD0(0)

static unsigned int _i2c_bus = 1;
static unsigned int _device_address = 0x10; // 0010 AD2 AD1 AD0

//=================================================================================================
static int _WriteReg(unsigned int reg_address, unsigned char tx_data)
{
    int ret = 0;
    ret = gx_i2c_tx(_i2c_bus, _device_address, reg_address, &tx_data, 1);
    // printf("0x%x -- ret: %d\n", reg_address, ret);
    return ret;
}

int es7243e_init(unsigned int i2c_bus, unsigned int device_address, unsigned int pga_gain)
{
    int ret = 0;
    _i2c_bus = i2c_bus;
    _device_address = device_address;

    // set i2c bus speed to 20 kb/s
    if (gx_i2c_set_speed(_i2c_bus, 20) != 0) {
        printf("set i2c bus speed error!");
        return -1;
    }

    int regVal = 0x1 << 4 | pga_gain;

    ret |= _WriteReg(0x02, 0x00);
    ret |= _WriteReg(0x03, 0x20);
    ret |= _WriteReg(0x0D, 0x00);
    ret |= _WriteReg(0x04, 0x01); // MCLK/LRCLK=256
    ret |= _WriteReg(0x05, 0x00);
    ret |= _WriteReg(0x07, 0x00);
    // ret |= _WriteReg(0x08, 0x00);
    ret |= _WriteReg(0x09, 0xe0);
    ret |= _WriteReg(0x0a, 0xa0);
    ret |= _WriteReg(0x0b, 0x0C); // 0x0c:i2s-16bit   0x0f:dsp for tdm mode, DSP-A, 16BIT, bclk normal
    ret |= _WriteReg(0x0c, 0x00); // 0x08:NFS mode
    ret |= _WriteReg(0x0e, 0xbf); // ADC volume control
    ret |= _WriteReg(0x0f, 0x80);
    ret |= _WriteReg(0x14, 0x0c);
    ret |= _WriteReg(0x15, 0x0c);
    ret |= _WriteReg(0x18, 0x06);
    ret |= _WriteReg(0x19, 0x77);
    ret |= _WriteReg(0x1a, 0xf4);
    ret |= _WriteReg(0x1b, 0x66);
    ret |= _WriteReg(0x1c, 0x44);
    ret |= _WriteReg(0x1e, 0x00);
    ret |= _WriteReg(0x1f, 0x0c);
    ret |= _WriteReg(0x20, regVal); // pga gain
    ret |= _WriteReg(0x21, regVal); // pga gain
    ret |= _WriteReg(0x00, 0xc0);
    ret |= _WriteReg(0x01, 0x3a);
    ret |= _WriteReg(0x16, 0x3f);
    ret |= _WriteReg(0x16, 0x00);

    return ret;
}