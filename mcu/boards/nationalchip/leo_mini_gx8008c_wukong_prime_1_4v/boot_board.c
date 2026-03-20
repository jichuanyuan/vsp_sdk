/* Voice Signal Preprocess
 * Copyright (C) 2001-2020 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * boot_board.c: Boot Board Configurations for for GX8008C_WUKONG_PRIME_V1.0_20190522 board
 *
 */

#include <autoconf.h>
#include <boot/boot_padmux.h>
#include <boot/boot_gpio.h>
#include <board_config.h>

#define   CONFIG_BASE              0xa030a000
#define   CONFIG_DTO_BASE          0x28
#define   CONFIG_SOURCE_SEL        0x170
#define   PLL_AUDIO_CONFIG_BASE    0xc0
#define   PLL_DTO_CONFIG_BASE      0xc8
#define   PLL_ARM_CONFIG_BASE      0xcc
#define   CONFIG_CLOCK_DIV_CONFIG  0x24
#define   CONFIG_CLOCK_DIV_CONFIG2 0x178
#define   ROM_GETCH_VARIABLE_ADDR  0xa0103adc
#define   USB_CONFIG4              0x110

// fo = fi*div/2^30
// div = fo*2^30/fi
// dto select the bus, fi is dto's pll fre, fo is bus fre (output fre), here fi is 1188000000
void DTO_Config(unsigned int dto, unsigned int div)
{
    *(volatile unsigned int *)(CONFIG_BASE + CONFIG_DTO_BASE + 4 * (dto - 1)) = (1 << 31);
    *(volatile unsigned int *)(CONFIG_BASE + CONFIG_DTO_BASE + 4 * (dto - 1)) = 0;
    *(volatile unsigned int *)(CONFIG_BASE + CONFIG_DTO_BASE + 4 * (dto - 1)) = (1 << 31);
    *(volatile unsigned int *)(CONFIG_BASE + CONFIG_DTO_BASE + 4 * (dto - 1)) = (1 << 31) | div;
    *(volatile unsigned int *)(CONFIG_BASE + CONFIG_DTO_BASE + 4 * (dto - 1)) = (1 << 31) | (1 << 30) | div;
    *(volatile unsigned int *)(CONFIG_BASE + CONFIG_DTO_BASE + 4 * (dto - 1)) = (1 << 31) | (1 << 30) | div;
    *(volatile unsigned int *)(CONFIG_BASE + CONFIG_DTO_BASE + 4 * (dto - 1)) = (1 << 31) | div;
}

/* pll.c */
static struct param{
    unsigned int   freq;
    unsigned char  clkbp;
    unsigned char  clkod;
    unsigned char  clkn;
    unsigned char  clkm;
} param_table[] = {

#if _XTAL_FREQ_==6144000
	/****** For 6.144 MHz XTAL*******/
	{1228800000, 0, 0, 0, 99 }, // 1228.8MHz
    { 786432000, 0, 0, 0, 63 }, // 786.432MHz
    { 761856000, 0, 0, 0, 61 }, // 761.856MHz AUDIO PLL (XTAL输入)
    { 602112000, 0, 1, 0, 97 }, // 602.112MHz
    { 405504000, 0, 1, 0, 65 }, // 405.504MHz
    { 301056000, 0, 2, 0, 97 }, // 301.056MHz
    { 202752000, 0, 2, 0, 65 }, // 202.752MHz
    { 102912000, 0, 3, 0, 66 }, // 102.912MHz
    {  90624000, 0, 3, 0, 58 }, //  90.624MHz
#elif _XTAL_FREQ_==12288000
	/****** For 12.288 MHz XTAL*******/
	{1228800000, 0, 0, 0, 49 }, // 1228.8MHz
    { 786432000, 0, 0, 0, 31 }, // 786.432MHz
    { 761856000, 0, 0, 0, 30 }, // 761.856MHz AUDIO PLL (XTAL输入)
    { 602112000, 0, 0, 1, 48 }, // 602.112MHz
    { 405504000, 0, 2, 0, 65 }, // 405.504MHz
    { 301056000, 0, 2, 1, 97 }, // 301.056MHz
    { 202752000, 0, 3, 0, 65 }, // 202.752MHz
    { 102912000, 0, 3, 1, 66 }, // 102.912MHz
    {  90624000, 0, 3, 1, 58 }, //  90.624MHz
#elif _XTAL_FREQ_ ==12000000
	/****** For 12 MHz XTAL*******/
    {1200000000, 0, 0, 0, 49 }, // 1.2GHz
    { 761856000, 0, 1, 0, 30 }, // 761.856MHz AUDIO PLL (DTO输入)
    { 600000000, 0, 1, 0, 49 }, // 600MHz
    { 408000000, 0, 0, 0, 16 }, // 408MHz
    { 300000000, 0, 2, 0, 49 }, // 300MHz
    { 201000000, 0, 3, 0, 66 }, // 201MHz
    { 102000000, 0, 3, 0, 33 }, // 102MHz
    {  90000000, 0, 3, 0, 29 }, //  90MHz
#elif _XTAL_FREQ_==24576000
	{1228800000, 0, 0, 0, 24 }, // 1228.8MHz
    { 786432000, 0, 0, 0, 15 }, // 786.432MHz
    { 761856000, 0, 0, 1, 30 }, // 761.856MHz AUDIO PLL (XTAL输入)
    { 602112000, 0, 1, 3, 97 }, // 602.112MHz
    { 409600000, 0, 2, 2, 99 }, // 409.600MHz
    { 301056000, 0, 2, 3, 97 }, // 301.056MHz
    { 202752000, 0, 3, 2, 98 }, // 202.752MHz
    { 102912000, 0, 3, 3, 66 }, // 102.912MHz
    {  90624000, 0, 3, 3, 58 }, //  90.624MHz

#endif
};

// fvco = freq_xtal * clkm / clkn,其中freq_xtal是晶振频率12000000
// fclkout = fvco / (2 ^ clkod)

// fclkout = freq_xtal * 2 * clkmk / ((clkn + 1) * 2 ^ (clkod - 1))
void PLL_Config(unsigned int pll, unsigned int freq)
{
    int i;
    volatile unsigned int j = 100;
    for (i=0; i < sizeof(param_table) / sizeof(struct param); i++) {
        if (freq == param_table[i].freq) {
            //unsigned int clkbp = param_table[i].clkbp;
            unsigned int clkod = param_table[i].clkod;
            unsigned int clkn = param_table[i].clkn;
            unsigned int clkm = param_table[i].clkm;

            *(volatile unsigned int*)(pll) = (1<<15)|(1<<14)|(clkod<<12)|(clkn<<7)|clkm;
            while(j--);
            *(volatile unsigned int*)(pll) = (0<<15)|(1<<14)|(clkod<<12)|(clkn<<7)|clkm;
            j=100;
            while(j--);
            *(volatile unsigned int*)(pll) = (0<<15)|(0<<14)|(clkod<<12)|(clkn<<7)|clkm;
        }
    }
    j=100;
    while(j--);
}

/* cpu_config.c */
void gx_setup_pll_mini_controller(void)
{
    *(volatile unsigned int*)(CONFIG_BASE + CONFIG_SOURCE_SEL) = 0;
    PLL_Config(CONFIG_BASE + PLL_DTO_CONFIG_BASE,   _PLL_FREQ_);

	if (_PLL_FREQ_ < 700000000 )
		// PLL Audio Disable
		*(volatile unsigned int*)(CONFIG_BASE + PLL_AUDIO_CONFIG_BASE) |= (1<<14);
	else
		// PLL Audio Enable
		PLL_Config(CONFIG_BASE + PLL_AUDIO_CONFIG_BASE, 761856000); // AUDIO:   761.856M
}

static struct pll_dto {
    unsigned int dto;
    unsigned int div;
    unsigned int value;
} dto_table[] = {
	{1  , _GET_DTO(_MCU_FREQ_)                  , 1      }  ,  // SCPU 150MHz
	{3  , _GET_DTO(CONFIG_DW_UART0_CLK)         , 1 <<  2} ,  // APB2_uart     192MHz
	{5  , _GET_DTO(_DSP_FREQ_)                  , 1 << 16} ,  // DSP           390MHz
	{6  , _GET_DTO(150000000)                   , 1 <<  5} ,  // Secure        150MHz
#ifdef CONFIG_BOARD_HAS_I2S_OUT_16K
    {7  , _GET_DTO(4096000)                    , 1 <<  9} ,  // Audio play    4.096MHz
#else
	{7  , _GET_DTO(12288000)                    , 1 <<  9} ,  // Audio play    12.288MHz
#endif
#if (_PLL_FREQ_ < 700000000)                                                      //
	{8  , _GET_DTO(49152000)                    , 1 << 29} ,  // Audio in      24.576MHz
#else                                                          //
	{8  , _GET_DTO(24576000)                    , 1 << 29} ,  // Audio in      24.576MHz
#endif                                                         //
	{9  , _GET_DTO(_SRAM_FREQ_)                 , 1 << 10} ,  // sram          300MHz
	{10 , _GET_DTO(_FLASH_FREQ_)                , 1 << 17} ,  // spi_flash     200MHz
	{11 , _GET_DTO(CONFIG_GENERAL_SPI_CLK_SRC)  , 1 << 18} ,  // spi_master    200MHz
	{12 , _GET_DTO(CONFIG_DW_UART1_CLK)         , 1 << 19} ,  // apb2_uart2    192MHz
	{13 , _GET_DTO(50000000)                    , 1 << 21} ,  // ref_clk_out1  50MHz
	{14 , _GET_DTO(50000000)                    , 1 << 20} ,  // ref_clk_out0  50MHz
	{15 , _GET_DTO(12000000)                    , 1 << 22} ,  // otp_clk       12MHz
};

void gx_setup_pll_full_controller(void)
{

    int i;

    for (i=0; i < sizeof(dto_table) / sizeof(struct pll_dto); i++) {
        DTO_Config(dto_table[i].dto, dto_table[i].div);
        *(volatile unsigned int*)(CONFIG_BASE + CONFIG_SOURCE_SEL) |= dto_table[i].value;
    }

    //clock audio in select MUX
#if _XTAL_FREQ_ ==12000000 // 时钟源来自晶振时，audio pll 的时钟源选DTO，可提高ADC精度
    *(volatile unsigned int*)(CONFIG_BASE+CONFIG_SOURCE_SEL) |=  (1<<31);
#else // 时钟源来自其他模块时，audio pll 选相同时钟源，保持同步
    *(volatile unsigned int*)(CONFIG_BASE+CONFIG_SOURCE_SEL) &=  ~(1<<31);
#endif

	if (((*(volatile unsigned int*)(CONFIG_BASE + PLL_AUDIO_CONFIG_BASE) >> 14) & 0x1) == 0)
		*(volatile unsigned int*)(CONFIG_BASE+CONFIG_SOURCE_SEL) |=  (1<<26);  //选择时钟来自audio PLL
	else
		*(volatile unsigned int*)(CONFIG_BASE+CONFIG_SOURCE_SEL) &=  ~(1<<26);  //选择时钟来自com PLL

    //clock audio In DIV
    *(volatile unsigned int*)(CONFIG_BASE+CONFIG_CLOCK_DIV_CONFIG) &= ~(1<<23);
    *(volatile unsigned int*)(CONFIG_BASE+CONFIG_CLOCK_DIV_CONFIG) |=  (1<<23); //rst
    *(volatile unsigned int*)(CONFIG_BASE+CONFIG_CLOCK_DIV_CONFIG) &= ~(0x3f<<16);

	if (((*(volatile unsigned int*)(CONFIG_BASE + PLL_AUDIO_CONFIG_BASE) >> 14) & 0x1) == 0)
		*(volatile unsigned int*)(CONFIG_BASE+CONFIG_CLOCK_DIV_CONFIG) |= (30<<16); //761.856MHz / 31 分频 = 24.5714MHz
	else
		*(volatile unsigned int*)(CONFIG_BASE+CONFIG_CLOCK_DIV_CONFIG) |= (1<<16); //49.152MHz / 2 分频 = 24.5714MHz
    *(volatile unsigned int*)(CONFIG_BASE+CONFIG_CLOCK_DIV_CONFIG) &= ~(1<<22);
    *(volatile unsigned int*)(CONFIG_BASE+CONFIG_CLOCK_DIV_CONFIG) |= (1<<22); //load end

    //USB slave clock In DIV
    *(volatile unsigned int*)(CONFIG_BASE+CONFIG_CLOCK_DIV_CONFIG2) &= ~(1<<11);
    *(volatile unsigned int*)(CONFIG_BASE+CONFIG_CLOCK_DIV_CONFIG2) |=  (1<<11); //rst
    *(volatile unsigned int*)(CONFIG_BASE+CONFIG_CLOCK_DIV_CONFIG2) &= ~(0xff<<2);
    *(volatile unsigned int*)(CONFIG_BASE+CONFIG_CLOCK_DIV_CONFIG2) |= (99<<2); //1200MHz / 100 分频 = 12MHz
    *(volatile unsigned int*)(CONFIG_BASE+CONFIG_CLOCK_DIV_CONFIG2) &= ~(1<<10);
    *(volatile unsigned int*)(CONFIG_BASE+CONFIG_CLOCK_DIV_CONFIG2) |= (1<<10); //load end

    //USB slave clock select
    *(volatile unsigned int*)(CONFIG_BASE + CONFIG_SOURCE_SEL) |= (1<<11); // select clock from usb phy
    *(volatile unsigned int*)(CONFIG_BASE + CONFIG_SOURCE_SEL) &= ~(1<<12); // usb phy from xtal
    *((volatile unsigned int *)(CONFIG_BASE + USB_CONFIG4)) |= (1 << 6);

    //clock audio clock_audio_lodec
    *(volatile unsigned int*)(CONFIG_BASE+CONFIG_CLOCK_DIV_CONFIG) &= ~(1<<31);
    *(volatile unsigned int*)(CONFIG_BASE+CONFIG_CLOCK_DIV_CONFIG) |= (1<<31); //rst
    *(volatile unsigned int*)(CONFIG_BASE+CONFIG_CLOCK_DIV_CONFIG) &= ~(0x3f<<24);
    *(volatile unsigned int*)(CONFIG_BASE+CONFIG_CLOCK_DIV_CONFIG) |= (23<<24); //div//24分频、、1200/24=50M
    *(volatile unsigned int*)(CONFIG_BASE+CONFIG_CLOCK_DIV_CONFIG) &= ~(1<<30);
    *(volatile unsigned int*)(CONFIG_BASE+CONFIG_CLOCK_DIV_CONFIG) |= (1<<30); //load end
    *(volatile unsigned int*)(CONFIG_BASE+CONFIG_SOURCE_SEL) |= (1<<6);// source div lodec
}

void BootBoardInit(void)
{
    gx_setup_pll_mini_controller();
    gx_setup_pll_full_controller();
}

//=================================================================================================

#ifdef CONFIG_BOARD_SUPPORT_MULTIBOOT
int BootBoardGetImageInfo(unsigned int *image_addr, unsigned int *image_size)
{
    BootPadMuxSetFunction(28, 1);
    BootGpioSetDirection(28, GPIO_DIRECTION_INPUT);
    if (BootGpioGetLevel(28) == GPIO_LEVEL_LOW) {
        *image_addr = CONFIG_BOARD_GX8008B_UAC_V1_SECOND_IMAGE_ADDR;
        *image_size = CONFIG_BOARD_GX8008B_UAC_V1_SECOND_IMAGE_SIZE_KB * 1024;
        return 1;
    }
    return 0;
}
#endif
