/* Voice Signal Preprocess
 * Copyright (C) 1991-2017 Nationalchip Co., Ltd
 *
 * base_addr.h: Base address table
 *
 */

#ifndef __BASE_ADDR_H__
#define __BASE_ADDR_H__

//=================================================================================================

#define CPU_BUS_BASE_APB0           0x02200000
#define     CPU_REG_BASE_I2C3           0x02202000
#define     CPU_REG_BASE_I2C4           0x02203000
#define     CPU_REG_BASE_IRR            0x02204000
#define     CPU_REG_BASE_SCI            0x02207000
#define     CPU_REG_BASE_RTC            0x02209000
#define     CPU_REG_BASE_COUNTER        0x0220a000
#define     CPU_REG_BASE_WDT            0x0220b000

#define CPU_BUS_BASE_APB1           0x02300000
#define     CPU_REG_BASE_DW_SPI2        0x02302000
#define     CPU_REG_BASE_DW_SPI3        0x02303000
#define     CPU_REG_BASE_DW_UART3       0x02308000
#define     CPU_REG_BASE_DW_UART4       0x02309000
#define     CPU_REG_BASE_CONFIG         0x0230a000

#define CPU_REG_BASE_INTC           0x02500000
#define CPU_REG_BASE_ETH_MAC        0x02700000
#define CPU_REG_BASE_DW_DMA         0x02800000
#define CPU_REG_BASE_USB_EHCI       0x02900000
#define CPU_REG_BASE_USB1_OHCI      0x02a00000
#define CPU_REG_BASE_USB2_OHCI      0x02b00000
#define CPU_REG_BASE_DENALI_DDR     0x02c00000
#define CPU_REG_BASE_SDIO           0x02d00000
#define CPU_REG_BASE_SDCARD         0x02e00000

#define CPU_BUS_BASE_APB3           0x04000000
#define     CPU_REG_BASE_NPU            0x04000000
#define     CPU_REG_BASE_USB_PHY        0x04300000
#define     CPU_REG_BASE_JPEG_DECODER   0x04400000
#define     CPU_REG_BASE_GA             0x04500000
#define     CPU_REG_BASE_SVPU           0x04900000
#define     CPU_REG_BASE_BT1120_IN      0x04d00000
#define     CPU_REG_BASE_HDMI           0x04f00000

#define CPU_MEM_BASE_SDRAM          0x10000000

//=================================================================================================

#define CPU_IRQ_IRR                 0
#define CPU_IRQ_DW_I2C1             1
#define CPU_IRQ_DW_I2C2             2
#define CPU_IRQ_SMART_CARD          3
#define CPU_IRQ_RTC                 4
#define CPU_IRQ_COUNTER1            5
#define CPU_IRQ_COUNTER2            6
#define CPU_IRQ_COUNTER3            7
#define CPU_IRQ_COUNTER4            8
#define CPU_IRQ_WDT                 9
#define CPU_IRQ_DMA                 10
#define CPU_IRQ_DW_SPI1             11
#define CPU_IRQ_DW_SPI2             12
#define CPU_IRQ_EPORT1              13
#define CPU_IRQ_DW_UART1            14
#define CPU_IRQ_DW_UART2            15

#define CPU_IRQ_DENALI              32
#define CPU_IRQ_NPU                 33
#define CPU_IRQ_CK_TO_A7            34

#define CPU_IRQ_JPEG_DECODER        36
#define CPU_IRQ_AUDIO_OR            37

#define CPU_IRQ_MMC0                43
#define CPU_IRQ_MMC1                44

#define CPU_IRQ_MMC2                47

#define CPU_IRQ_A7_NORM             53
#define CPU_IRQ_A7_FAST             54
#define CPU_IRQ_ETH_PMT             55
#define CPU_IRQ_ETH_WORK            56

#define CPU_IRQ_OHCI1               57
#define CPU_IRQ_OHCI0               58
#define CPU_IRQ_EHCI                59
#define CPU_IRQ_OCHI2               60

#define CPU_IRQ_GA                  62


#endif /* __BASE_ADDR_H__*/
