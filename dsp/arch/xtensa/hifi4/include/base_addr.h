/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * base_addr.h: DSP peripheral device address
 *
 */

#ifndef __BASE_H__
#define __BASE_H__

//=================================================================================================
// REG related

#define DSP_REG_BASE             0x00000000

#define REG_MCU_DSP_REASON      (DSP_REG_BASE + 0x00)
#define REG_MCU_DSP_ENABLE      (DSP_REG_BASE + 0x04)
#define REG_MCU_DSP_CLEAR       (DSP_REG_BASE + 0x08)
#define REG_DSP_MCU_REASON      (DSP_REG_BASE + 0x0c)
#define REG_DSP_MCU_ENABLE      (DSP_REG_BASE + 0x10)
#define REG_DSP_MCU_CLEAR       (DSP_REG_BASE + 0x14)
#define REG_DSP_RUNSTALL        (DSP_REG_BASE + 0x18)
#define REG_DSP_GPIO_IN         (DSP_REG_BASE + 0x1c)
#define REG_PWAIT_MODE          (DSP_REG_BASE + 0x20)
#define REG_DSP_REG0            (DSP_REG_BASE + 0x24)
#define REG_DSP_REG1            (DSP_REG_BASE + 0x28)
#define REG_DSP_REG2            (DSP_REG_BASE + 0x2c)
#define REG_DSP_REG3            (DSP_REG_BASE + 0x30)
#define REG_DSP_REG4            (DSP_REG_BASE + 0x34)
#define REG_DSP_REG5            (DSP_REG_BASE + 0x38)
#define REG_DSP_REG6            (DSP_REG_BASE + 0x3c)
#define REG_DSP_REG7            (DSP_REG_BASE + 0x40)
#define REG_DSP_REG8            (DSP_REG_BASE + 0x44)
#define REG_DSP_REG9            (DSP_REG_BASE + 0x48)
#define REG_MCU_REG0            (DSP_REG_BASE + 0x4c)
#define REG_MCU_REG1            (DSP_REG_BASE + 0x50)
#define REG_MCU_REG2            (DSP_REG_BASE + 0x54)
#define REG_MCU_REG3            (DSP_REG_BASE + 0x58)
#define REG_MCU_REG4            (DSP_REG_BASE + 0x5c)
#define REG_MCU_REG5            (DSP_REG_BASE + 0x60)
#define REG_MCU_REG6            (DSP_REG_BASE + 0x64)
#define REG_MCU_REG7            (DSP_REG_BASE + 0x68)
#define REG_MCU_REG8            (DSP_REG_BASE + 0x6c)
#define REG_MCU_REG9            (DSP_REG_BASE + 0x70)
#define REG_DSP_OCDHALT         (DSP_REG_BASE + 0x74)
#define REG_DSP_XOCDMODE        (DSP_REG_BASE + 0x78)
#define REG_DSP_PUBLICID_H      (DSP_REG_BASE + 0x7C)
#define REG_DSP_PUBLICID_L      (DSP_REG_BASE + 0x80)
#define REG_DSP_DSPKEY_H        (DSP_REG_BASE + 0x84)
#define REG_DSP_DSPKEY_L        (DSP_REG_BASE + 0x88)

#define UART_REG_BASE            0x00009000

//=================================================================================================
// Bus related

#define DSP_SRAM_BASE            0x00000000
#define DSP_DDR_BASE             0x10000000

//=================================================================================================
// Interrupt related
// level
#define EXT_INT0_MASK           (1 << XCHAL_EXTINT0_NUM)//8
#define EXT_INT1_MASK           (1 << XCHAL_EXTINT1_NUM)//9
#define EXT_INT2_MASK           (1 << XCHAL_EXTINT2_NUM)//10
#define EXT_INT3_MASK           (1 << XCHAL_EXTINT3_NUM)//11
#define EXT_INT4_MASK           (1 << XCHAL_EXTINT4_NUM)//12
#define EXT_INT5_MASK           (1 << XCHAL_EXTINT5_NUM)//13
#define EXT_INT6_MASK           (1 << XCHAL_EXTINT6_NUM)//14
#define EXT_INT7_MASK           (1 << XCHAL_EXTINT7_NUM)//15
#define EXT_INT8_MASK           (1 << XCHAL_EXTINT8_NUM)//16

//edge
#define EXT_INT9_MASK           (1 << XCHAL_EXTINT9_NUM)//17
#define EXT_INT10_MASK          (1 << XCHAL_EXTINT10_NUM)//18
#define EXT_INT11_MASK          (1 << XCHAL_EXTINT11_NUM)//19
#define EXT_INT12_MASK          (1 << XCHAL_EXTINT12_NUM)//20
#define EXT_INT13_MASK          (1 << XCHAL_EXTINT13_NUM)//21
#define EXT_INT14_MASK          (1 << XCHAL_EXTINT14_NUM)//22
#define EXT_INT15_MASK          (1 << XCHAL_EXTINT15_NUM)//23
#define EXT_INT16_MASK          (1 << XCHAL_EXTINT16_NUM)//24

#define VSP_FLAG_IRQ_NUM         XCHAL_EXTINT4_NUM

#endif
