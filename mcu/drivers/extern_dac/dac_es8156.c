#include <autoconf.h>
#include <common.h>
#include <driver/i2c.h>


#define ES8156_CHIP_ADR_BASE 0x08    //ES8156 I2C ADDRESS 8λ��ַ��0x20

static unsigned int _i2c_bus = 1;

static int WriteReg(unsigned int chip_address, unsigned int reg_address, unsigned char tx_data)
{
    int ret = 0;
    ret = gx_i2c_tx(_i2c_bus, chip_address, reg_address, &tx_data, 1);
//    printf ("0x%x,tx %x -- ret: %d\n", reg_address, tx_data, ret);
    return ret;
}

// static int ReadReg(unsigned int chip_address, unsigned int reg_address, unsigned char *rx_data)
// {
//     unsigned char rx;
//     if (rx_data == NULL)
//         rx_data = &rx;

//     int ret = 0;
//     ret = gx_i2c_rx(_i2c_bus, chip_address, reg_address, rx_data, 1);
//     printf("0x%x,rx %x -- ret: %d\n", reg_address, *rx_data, ret);
//     return ret;

// }

int es8156_init(unsigned int i2c_bus)
{
    int ret = 0;
    _i2c_bus = i2c_bus;

    ret |= WriteReg(ES8156_CHIP_ADR_BASE, 0x18,0x00);
    ret |= WriteReg(ES8156_CHIP_ADR_BASE, 0x20,0x2A);
    ret |= WriteReg(ES8156_CHIP_ADR_BASE, 0x21,0x16);
    ret |= WriteReg(ES8156_CHIP_ADR_BASE, 0x22,0x08);
    ret |= WriteReg(ES8156_CHIP_ADR_BASE, 0x23,0x8A);
    ret |= WriteReg(ES8156_CHIP_ADR_BASE, 0x0A,0x01);
    ret |= WriteReg(ES8156_CHIP_ADR_BASE, 0x0B,0x01);
    ret |= WriteReg(ES8156_CHIP_ADR_BASE, 0x14,0xBF); // DAC VOLUME DB
    ret |= WriteReg(ES8156_CHIP_ADR_BASE, 0x01,0xA1);
    ret |= WriteReg(ES8156_CHIP_ADR_BASE, 0x09,0x02);
    ret |= WriteReg(ES8156_CHIP_ADR_BASE, 0x02,0x84);
    ret |= WriteReg(ES8156_CHIP_ADR_BASE, 0x0D,0x14);
    ret |= WriteReg(ES8156_CHIP_ADR_BASE, 0x08,0x3F);
    ret |= WriteReg(ES8156_CHIP_ADR_BASE, 0x00,0x02);
    ret |= WriteReg(ES8156_CHIP_ADR_BASE, 0x00,0x03);
    ret |= WriteReg(ES8156_CHIP_ADR_BASE, 0x25,0x20);
    return ret;
}