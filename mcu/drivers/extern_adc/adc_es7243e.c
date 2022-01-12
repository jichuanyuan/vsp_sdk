#include <autoconf.h>
#include <common.h>
#include <driver/i2c.h>

#define ES7243E_CHIP_ADDR_BASE 0x14 // 0010 AD2 AD1 AD0

static unsigned int _i2c_bus = 1;

//=================================================================================================
static int _WriteReg(unsigned int reg_address, unsigned char tx_data)
{
    int ret = 0;
    ret = gx_i2c_tx(_i2c_bus, ES7243E_CHIP_ADDR_BASE, reg_address, &tx_data, 1);
    printf("send 0x%x -- ret: %d\n", reg_address, ret);
    return ret;
}

void es7243e_init(unsigned int i2c_bus)
{
    _i2c_bus = i2c_bus;

    // set i2c bus speed to 20 kb/s
    if (gx_i2c_set_speed(_i2c_bus, 20) != 0)
    {
        printf("set i2c bus speed error!");
        return;
    }

    _WriteReg(0x02, 0x00);
    _WriteReg(0x03, 0x20);
    _WriteReg(0x0D, 0x00);
    _WriteReg(0x04, 0x01); // MCLK/LRCLK=256
    _WriteReg(0x05, 0x00);
    _WriteReg(0x07, 0x00);
    // _WriteReg(0x08, 0x00);
    _WriteReg(0x09, 0xe0);
    _WriteReg(0x0a, 0xa0);
    _WriteReg(0x0b, 0x0C); // 0x0c:i2s-16bit   0x0f:dsp for tdm mode, DSP-A, 16BIT, bclk normal
    _WriteReg(0x0c, 0x00); // 0x08:NFS mode
    _WriteReg(0x0e, 0xbf);
    _WriteReg(0x0f, 0x80);
    _WriteReg(0x14, 0x0c);
    _WriteReg(0x15, 0x0c);
    _WriteReg(0x18, 0x06);
    _WriteReg(0x19, 0x77);
    _WriteReg(0x1a, 0xf4);
    _WriteReg(0x1b, 0x66);
    _WriteReg(0x1c, 0x44);
    _WriteReg(0x1e, 0x00);
    _WriteReg(0x1f, 0x0c);
    _WriteReg(0x20, 0x1e);
    _WriteReg(0x21, 0x1e);
    _WriteReg(0x00, 0xc0);
    _WriteReg(0x01, 0x3a);
    _WriteReg(0x16, 0x3f);
    _WriteReg(0x16, 0x00);
}