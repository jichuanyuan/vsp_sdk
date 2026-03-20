/* Voice Signal Preprocess
 * Copyright (C) 2001-2019 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * boot_board.c: Boot Board Configurations for BOARD_GX8008_WUKONG_1V board
 *
 */

#include <autoconf.h>
#include <boot/boot_padmux.h>
#include <boot/boot_gpio.h>
#include "include/board_config.h"

//#define ARM_CONFIG_BY_CK
//#define MCU_OVER_CLOCK

#define   CONFIG_BASE             0xa030a000
#define   CONFIG_DTO_BASE         0x28
#define   CONFIG_SOURCE_SEL       0x170
#define   PLL_AUDIO_CONFIG_BASE   0xc0
#define   PLL_DTO_CONFIG_BASE     0xc8
#define   PLL_ARM_CONFIG_BASE     0xcc
#define   CONFIG_CLOCK_DIV_CONFIG 0x24
#define   ROM_GETCH_VARIABLE_ADDR 0xa0103adc
#define   USB_CONFIG4             0x110

//void mulpin_init(void);
//void serial_init(void);
//void serial_put(int ch);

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
    { 432000000, 0, 2, 0, 71 }, // 432MHz   DDR
    { 600000000, 0, 1, 0, 49 }, // 600MHz   ARM
    { 516000000, 0, 1, 0, 42 }, // 516MHz   AUDIO
    {1200000000, 0, 0, 0, 49 }, // 1.2GHz   DTO
};

// fvco = freq_xtal * clkm / clkn,其中freq_xtal是晶振频率12000000
// fclkout = fvco / (2 ^ clkod)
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
        PLL_Config(CONFIG_BASE + PLL_AUDIO_CONFIG_BASE, 516000000); // AUDIO:   516M
        // PLL_Config(CONFIG_BASE + PLL_AUDIO_CONFIG_BASE, 761856000); // AUDIO:   761.856M
}

static struct pll_dto {
    unsigned int dto;
    unsigned int div;
    unsigned int value;
} dto_table[] = {
    {1  , _GET_DTO(_MCU_FREQ_)                  , 1      } ,  // SCPU 150MHz
    {3  , _GET_DTO(CONFIG_DW_UART0_CLK)         , 1 <<  2} ,  // APB2_UART     192MHz
    {4  , _GET_DTO(160000000)                   , 1 <<  3},   // SNPU          160 MHz
    {5  , _GET_DTO(_DSP_FREQ_)                  , 1 << 16} ,  // DSP           390MHz
    {6  , _GET_DTO(150000000)                   , 1 <<  5} ,  // Secure        150MHz
#ifdef CONFIG_BOARD_HAS_I2S_OUT_16K
    {7  , _GET_DTO(4096000)                    , 1 <<  9} ,  // Audio play    4.096MHz
#else
	{7  , _GET_DTO(12288000)                    , 1 <<  9} ,  // Audio play    12.288MHz
#endif
#if (_PLL_FREQ_ < 700000000)
    {8  , _GET_DTO(49152000)                    , 1 <<  8} ,  // Audio in      49.152MHz
#else
    {8  , _GET_DTO(24576000)                    , 1 <<  8} ,  // Audio in      24.576MHz
#endif
    {9  , _GET_DTO(_SRAM_FREQ_)                 , 1 << 10} ,  // SRAM          300MHz
};

void gx_setup_pll_full_controller(void)
{
    int i;

    for (i=0; i < sizeof(dto_table) / sizeof(struct pll_dto); i++) {
        DTO_Config(dto_table[i].dto, dto_table[i].div);
        *(volatile unsigned int*)(CONFIG_BASE + CONFIG_SOURCE_SEL) |= dto_table[i].value;
    }

    // 由arm配置pll_arm 和 pll_ddr
    *(volatile unsigned int*)(CONFIG_BASE+CONFIG_SOURCE_SEL) |= (1<<31);

    //clock audio in select MUX
    *(volatile unsigned int*)(CONFIG_BASE+CONFIG_SOURCE_SEL) &= ~(1<<7);  // 选择时钟来自DTO

    //clock audio In DIV
    *(volatile unsigned int*)(CONFIG_BASE+CONFIG_CLOCK_DIV_CONFIG) &= ~(1<<23);
    *(volatile unsigned int*)(CONFIG_BASE+CONFIG_CLOCK_DIV_CONFIG) |=  (1<<23); //rst
    *(volatile unsigned int*)(CONFIG_BASE+CONFIG_CLOCK_DIV_CONFIG) &= ~(0x3f<<16);
    *(volatile unsigned int*)(CONFIG_BASE+CONFIG_CLOCK_DIV_CONFIG) |= (20<<16); //516MHz / 21 分频 = 24.5714MHz
    *(volatile unsigned int*)(CONFIG_BASE+CONFIG_CLOCK_DIV_CONFIG) &= ~(1<<22);
    *(volatile unsigned int*)(CONFIG_BASE+CONFIG_CLOCK_DIV_CONFIG) |= (1<<22); //load end

    //DSP select DIV
    *(volatile unsigned int*)(CONFIG_BASE+CONFIG_SOURCE_SEL) &= ~(1<<13);  // 选择时钟来自DTO


    //USB slave clock select
    *(volatile unsigned int*)(CONFIG_BASE + CONFIG_SOURCE_SEL) |= (1<<11);
    *((volatile unsigned int *)(CONFIG_BASE + USB_CONFIG4)) |= (1 << 6);

    //clock audio clock_audio_lodec
    *(volatile unsigned int*)(CONFIG_BASE+CONFIG_CLOCK_DIV_CONFIG) &= ~(1<<31);
    *(volatile unsigned int*)(CONFIG_BASE+CONFIG_CLOCK_DIV_CONFIG) |= (1<<31); //rst
    *(volatile unsigned int*)(CONFIG_BASE+CONFIG_CLOCK_DIV_CONFIG) &= ~(0x3f<<24);
    *(volatile unsigned int*)(CONFIG_BASE+CONFIG_CLOCK_DIV_CONFIG) |= (23<<24); //div//24分频、、1200/24=50M
    *(volatile unsigned int*)(CONFIG_BASE+CONFIG_CLOCK_DIV_CONFIG) &= ~(1<<30);
    *(volatile unsigned int*)(CONFIG_BASE+CONFIG_CLOCK_DIV_CONFIG) |= (1<<30); //load end
    *(volatile unsigned int*)(CONFIG_BASE+CONFIG_SOURCE_SEL) |= (1<<6);// source div lodec
#ifdef SCPU_OVER_CLOCK
    *(volatile unsigned int*)(CONFIG_BASE+CONFIG_CLOCK_DIV_CONFIG) |= (1<<4); // SCPU 150MHZ
#endif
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
        *image_addr = CONFIG_BOARD_GX8008_UAC_V1_SECOND_IMAGE_ADDR;
        *image_size = CONFIG_BOARD_GX8008_UAC_V1_SECOND_IMAGE_SIZE_KB * 1024;
    }
    return 0;
}
#endif
