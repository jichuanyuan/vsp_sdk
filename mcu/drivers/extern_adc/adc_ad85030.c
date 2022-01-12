#include <autoconf.h>
#include <common.h>
#include <driver/i2c.h>
#include <driver/gpio.h>
#include <driver/delay.h>

#define AD85050_CHIP_ADDR_BASE 0x60 >> 1
#define AD85050_DEVICE_ID_REG 0x37
#define AD85050_DEVICE_ID_CODE 0xC0
#define AD85050_REG_COUNT 156

// This structure defines a register access point
struct REG_TAB
{
    unsigned char Address;
    unsigned char Data;
};

static unsigned int _i2c_bus = 1;

//=================================================================================================
static int _WriteReg(unsigned int reg_address, unsigned char tx_data)
{
    int ret = 0;
    ret = gx_i2c_tx(_i2c_bus, AD85050_CHIP_ADDR_BASE, reg_address, &tx_data, 1);
    printf("send 0x%x -- ret: %d\n", reg_address, ret);
    return ret;
}

static int _ReadReg(unsigned int reg_address, unsigned char *rx_data)
{
    int ret = 0;
    ret = gx_i2c_rx(_i2c_bus, AD85050_CHIP_ADDR_BASE, reg_address, rx_data, 1);
    // printf ("read 0x%x -- ret: %d\n", reg_address, ret);
    return ret;
}

/*ad85030 Register_Table {Register Address, Register Data}*/
struct REG_TAB m_reg_tab[] = {
    {0x00, 0x00}, //##State_Control_1
    {0x01, 0x91}, //##State_Control_2
    {0x02, 0x00}, //##State_Control_3
    {0x03, 0x24}, //##Master_volume_control
    {0x04, 0x18}, //##Channel_1_volume_control
    {0x05, 0x18}, //##Channel_2_volume_control
    {0x06, 0x18}, //##Channel_3_volume_control
    {0x07, 0x18}, //##Channel_4_volume_control
    {0x08, 0x18}, //##Channel_5_volume_control
    {0x09, 0x18}, //##Channel_6_volume_control
    {0x0a, 0x10}, //##Bass_Tone_Boost_and_Cut
    {0x0b, 0x10}, //##Treble_Tone_Boost_and_Cut
    {0x0c, 0x90}, //##State_Control_4
    {0x0d, 0x00}, //##Channel_1_configuration_registers
    {0x0e, 0x00}, //##Channel_2_configuration_registers
    {0x0f, 0x00}, //##Channel_3_configuration_registers
    {0x10, 0x00}, //##Channel_4_configuration_registers
    {0x11, 0x00}, //##Channel_5_configuration_registers
    {0x12, 0x00}, //##Channel_6_configuration_registers
    {0x13, 0x00}, //##Channel_7_configuration_registers
    {0x14, 0x00}, //##Channel_8_configuration_registers
    {0x15, 0x6a}, //##DRC1_limiter_attack/release_rate
    {0x16, 0x6a}, //##DRC2_limiter_attack/release_rate
    {0x17, 0x6a}, //##DRC3_limiter_attack/release_rate
    {0x18, 0x6a}, //##DRC4_limiter_attack/release_rate
    {0x19, 0x10}, //##State_Control_6
    {0x1a, 0x70}, //##State_Control_7
    {0x1b, 0x00}, //##State_Control_8
    {0x1c, 0x00}, //##State_Control_9
    {0x1d, 0x00}, //##Coefficient_RAM_Base_Address
    {0x1e, 0x00}, //##Top_8-bits_of_coefficients_A1
    {0x1f, 0x00}, //##Middle_8-bits_of_coefficients_A1
    {0x20, 0x00}, //##Bottom_8-bits_of_coefficients_A1
    {0x21, 0x00}, //##Top_8-bits_of_coefficients_A2
    {0x22, 0x00}, //##Middle_8-bits_of_coefficients_A2
    {0x23, 0x00}, //##Bottom_8-bits_of_coefficients_A2
    {0x24, 0x00}, //##Top_8-bits_of_coefficients_B1
    {0x25, 0x00}, //##Middle_8-bits_of_coefficients_B1
    {0x26, 0x00}, //##Bottom_8-bits_of_coefficients_B1
    {0x27, 0x00}, //##Top_8-bits_of_coefficients_B2
    {0x28, 0x00}, //##Middle_8-bits_of_coefficients_B2
    {0x29, 0x00}, //##Bottom_8-bits_of_coefficients_B2
    {0x2a, 0x40}, //##Top_8-bits_of_coefficients_A0
    {0x2b, 0x00}, //##Middle_8-bits_of_coefficients_A0
    {0x2c, 0x00}, //##Bottom_8-bits_of_coefficients_A0
    {0x2d, 0x00}, //##Coefficient_RAM_R/W_control
    {0x2e, 0x00}, //##Protection_Enable/Disable
    {0x2f, 0x00}, //##Memory_BIST_status
    {0x30, 0x00}, //##Memory_Test_Tor_Sensing_Time
    {0x31, 0x00}, //##Scan_key
    {0x32, 0x00}, //##Test_Mode_Control_Reg
    {0x33, 0x00}, //####Test_Mode_2_Control_Reg
    {0x34, 0x00}, //##Volume_Fine_tune
    {0x35, 0x00}, //##Volume_Fine_tune
    {0x36, 0x40}, //##HP_Control
    {0x37, 0xc8}, //##Device_ID_register
    {0x38, 0x00}, //##RAM1_test_register_address
    {0x39, 0x00}, //##Top_8-bits_of_RAM1_Data
    {0x3a, 0x00}, //##Middle_8-bits_of_RAM1_Data
    {0x3b, 0x00}, //##Bottom_8-bits_of_RAM1_Data
    {0x3c, 0x00}, //##RAM1_test_r/w_control
    {0x3d, 0x00}, //##RAM3_test_register_address
    {0x3e, 0x00}, //##Top_8-bits_of_RAM3_Data
    {0x3f, 0x00}, //##Middle_8-bits_of_RAM3_Data
    {0x40, 0x00}, //##Bottom_8-bits_of_RAM3_Data
    {0x41, 0x00}, //##RAM3_test_r/w_control
    {0x42, 0x00}, //##Level_Meter_Clear
    {0x43, 0x00}, //##Power_Meter_Clear
    {0x44, 0x00}, //##TOP_of_C1_Level_Meter
    {0x45, 0x31}, //##Middle_of_C1_Level_Meter
    {0x46, 0xf6}, //##Bottom_of_C1_Level_Meter
    {0x47, 0x00}, //##TOP_of_C2_Level_Meter
    {0x48, 0x32}, //##Middle_of_C2_Level_Meter
    {0x49, 0x46}, //##Bottom_of_C2_Level_Meter
    {0x4a, 0x00}, //##TOP_of_C3_Level_Meter
    {0x4b, 0x00}, //##Middle_of_C3_Level_Meter
    {0x4c, 0x00}, //##Bottom_of_C3_Level_Meter
    {0x4d, 0x00}, //##TOP_of_C4_Level_Meter
    {0x4e, 0x00}, //##Middle_of_C4_Level_Meter
    {0x4f, 0x00}, //##Bottom_of_C4_Level_Meter
    {0x50, 0x00}, //##TOP_of_C5_Level_Meter
    {0x51, 0x00}, //##Middle_of_C5_Level_Meter
    {0x52, 0x00}, //##Bottom_of_C5_Level_Meter
    {0x53, 0x00}, //##TOP_of_C6_Level_Meter
    {0x54, 0x00}, //##Middle_of_C6_Level_Meter
    {0x55, 0x00}, //##Bottom_of_C6_Level_Meter
    {0x56, 0x00}, //##TOP_of_C7_Level_Meter
    {0x57, 0x00}, //##Middle_of_C7_Level_Meter
    {0x58, 0x00}, //##Bottom_of_C7_Level_Meter
    {0x59, 0x00}, //##TOP_of_C8_Level_Meter
    {0x5a, 0x00}, //##Middle_of_C8_Level_Meter
    {0x5b, 0x00}, //##Bottom_of_C8_Level_Meter
    {0x5c, 0x04}, //##I2S_Data_Output_Selection_Register
    {0x5d, 0x00}, //##Check_Status
    {0x5e, 0x00}, //##Top_8_bits_of_DRC_CHK_set_value
    {0x5f, 0x00}, //##Middle_8_bits_of_DRC_CHK_set_value
    {0x60, 0x00}, //##Bottom_8_bits_of_DRC_CHK_set_value
    {0x61, 0x00}, //##Top_8_bits_of_BEQ_CHK_set_value
    {0x62, 0x00}, //##Middle_8_bits_of_BEQ_CHK_set_value
    {0x63, 0x00}, //##Bottom_8_bits_of_BEQ_CHK_set_value
    {0x64, 0x00}, //##Top_8_bits_of_DRC_CHK_result
    {0x65, 0x00}, //##Middle_8_bits_of_DRC_CHK_result
    {0x66, 0x00}, //##Bottom_8_bits_of_DRC_CHK_result
    {0x67, 0x00}, //##Top_8_bits_of_BEQ_CHK_result
    {0x68, 0x00}, //##Middle_8_bits_of_BEQ_CHK_result
    {0x69, 0x00}, //##Bottom_8_bits_of_BEQ_CHK_result
    {0x6a, 0x00}, //##Reserve
    {0x6b, 0x00}, //##Reserve
    {0x6c, 0x00}, //##Reserve
    {0x6d, 0x00}, //##Reserve
    {0x6e, 0x00}, //##Reserve
    {0x6f, 0x00}, //##Reserve
    {0x70, 0x78}, //##Dither_Signal_Setting
    {0x71, 0x00}, //##Reserve
    {0x72, 0x00}, //##Reserve
    {0x73, 0x00}, //##Reserve
    {0x74, 0x00}, //##Mono_Key_High_Byte
    {0x75, 0x00}, //##Mono_Key_Low_Byte
    {0x76, 0x00}, //##Reserve
    {0x77, 0x07}, //##Hi-res_Item
    {0x78, 0xfc}, //##Test_Mode_register
    {0x79, 0x58}, //##VOS_Control_and_IDAC_VN_LPF_Setting
    {0x7a, 0x00}, //##Reserve
    {0x7b, 0x55}, //##MBIST_User_Program_Top_Byte_Even
    {0x7c, 0x55}, //##MBIST_User_Program_Middle_Byte_Even
    {0x7d, 0x55}, //##MBIST_User_Program_Bottom_Byte_Even
    {0x7e, 0x55}, //##MBIST_User_Program_Top_Byte_Odd
    {0x7f, 0x55}, //##MBIST_User_Program_Middle_Byte_Odd
    {0x80, 0x55}, //##MBIST_User_Program_Bottom_Byte_Odd
    {0x81, 0x15}, //##GPIO0_Control
    {0x82, 0x00}, //##GPIO1_Control
    {0x83, 0x00}, //##GPIO2_Control
    {0x84, 0xc4}, //##ERROR_Register_Read_only
    {0x85, 0xc4}, //##ERROR_Latch_Register_Read_only
    {0x86, 0x00}, //##ERROR_Clear_Register
    {0x87, 0xff}, //##HP_Master_Volume
    {0x88, 0x18}, //##HP_Channel_1_Volume
    {0x89, 0x18}, //##HP_Channel_2_Volume
    {0x8a, 0x18}, //##HP_Channel_3_Volume
    {0x8b, 0x18}, //##HP_Channel_4_Volume
    {0x8c, 0x18}, //##HP_Channel_5_Volume
    {0x8d, 0x18}, //##HP_Channel_6_Volume
    {0x8e, 0x00}, //##HP_Volume_Fine_Tune_1
    {0x8f, 0x00}, //##HP_Volume_Fine_Tune_2
    {0x90, 0x6a}, //##SMB_Left_DRC_A/R_rate
    {0x91, 0x6a}, //##SMB_Right_DRC_A/R_rate
    {0x92, 0x00}, //##RAM2_Test_egister_Address
    {0x93, 0x00}, //##Top_8-bits_of_RAM2_Data
    {0x94, 0x00}, //##Middle_8-bits_of_RAM2_Data
    {0x95, 0x00}, //##Bottom_8-bits_of_RAM2_Data
    {0x96, 0x00}, //##RAM2_test_r/w_control
    {0x97, 0x00}, //##RAM4_Test_egister_Address
    {0x98, 0x00}, //##Top_8-bits_of_RAM4_Data
    {0x99, 0x00}, //##Middle_8-bits_of_RAM4_Data
    {0x9a, 0x00}, //##Bottom_8-bits_of_RAM4_Data
    {0x9b, 0x00}, //##RAM4_test_r/w_control
};

int AD85050_Write_REG(unsigned char data_length, struct REG_TAB *reg_address)
{
    unsigned char i;
    struct REG_TAB *reg_access_ptr = reg_address;

    for (i = 0; i < data_length; i++)
    {
        if (reg_access_ptr->Address == 0x02) // jump unmute register
        {
            reg_access_ptr++;
            continue;
        }

        if (_WriteReg(reg_access_ptr->Address, reg_access_ptr->Data) == -1)
            return -1;
        reg_access_ptr++;
    }
    return 0;
}

void ad85030_init(unsigned int i2c_bus, unsigned int gpio_reset)
{
    _i2c_bus = i2c_bus;

    GpioSetDirection(gpio_reset, GPIO_DIRECTION_OUTPUT);
    GpioSetLevel(gpio_reset, GPIO_LEVEL_HIGH);

    mdelay(30);
    // set i2c bus speed to 20 kb/s
    if (gx_i2c_set_speed(_i2c_bus, 20) != 0)
    {
        printf("set i2c bus speed error!");
        return;
    }

    unsigned char reg_data = 0;
    _ReadReg(AD85050_DEVICE_ID_REG, &reg_data);

    if ((reg_data & 0xF0) != AD85050_DEVICE_ID_CODE)
    {
        printf("\n\r Device ID error, err id = %d, please check... \n\r", (reg_data & 0xF0));
        return;
    }

    _WriteReg(0x1A, 0x50); // software RESET
    mdelay(5);
    _WriteReg(0x1A, 0x70); // Normal operation
    mdelay(20);

    _WriteReg(0x02, 0x7f); // mute
    if (AD85050_Write_REG(AD85050_REG_COUNT, m_reg_tab) == -1)
    {
        printf("\n\r Write REG error, please check... \n\r");
        return;
    }
    _WriteReg(0x02, 0x7f);

    if (_WriteReg(0x02, 0x00) == -1) // unmute
        printf("\n\r Write REG unmute error, please check... \n\r");
    return;
}