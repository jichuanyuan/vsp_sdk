/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * clock.h: MCU's Clock management API
 *
 */

#ifndef __CLOCK_H__
#define __CLOCK_H__

#define APB2_0_CLK_EN           (0x1 << 1)
#define APB2_UART_CLK_EN        (0x1 << 2)
#define SNPU_CLK_EN             (0x1 << 3)
#define DSP_CLK_EN              (0x1 << 4)
#define SECURE_CLK_EN           (0x1 << 5)
#define AUDIO_PLAY_CLK_EN       (0x1 << 6)
#define LODAC_CLK_EN            (0x1 << 7)
/* 8 bit reserve */
#define SRL_AUDIO_PLAY_CLK_EN   (0x1 << 9)
#define CONTROLLER_SRAM_CLK_EN  (0x1 << 10)
#define MCU_SRAM_CLK_EN         (0x1 << 11)
#define AUDIO_PLAY_SRAM_CLK_EN  (0x1 << 12)
#define SNPU_SRAM_CLK_EN        (0x1 << 13)
#define DSP_SRAM_CLK_EN         (0x1 << 14)
#define AUDIO_IN_SRAM_CLK_EN    (0x1 << 15)
#define USB_SRAM_CLK_EN         (0x1 << 16)
#define USB_PHY_CLK_EN          (0x1 << 17)
/* 18 bit reserve */
#define AHB_USB_CLK_EN          (0x1 << 19)
#define AUDIO_IN_CLK_EN         (0x3f << 20)
/* 31 - 30 bit reserve */

typedef enum {
    CLOCK_AUDIO_PLAY        =   (SRL_AUDIO_PLAY_CLK_EN | AUDIO_PLAY_SRAM_CLK_EN),
    CLOCK_AUDIO_DAC         =   (LODAC_CLK_EN),
    CLOCK_AUDIO_IN          =   (AUDIO_IN_CLK_EN | AUDIO_IN_SRAM_CLK_EN),
    CLOCK_SECURE            =   (SECURE_CLK_EN),
    CLOCK_DSP               =   (DSP_CLK_EN | DSP_SRAM_CLK_EN),
    CLOCK_UDC               =   (USB_SRAM_CLK_EN | USB_PHY_CLK_EN),
    CLOCK_SNPU              =   (SNPU_CLK_EN | SNPU_SRAM_CLK_EN),
    CLOCK_MODULES           =   (CLOCK_AUDIO_PLAY | CLOCK_AUDIO_DAC | CLOCK_AUDIO_IN \
                                 | CLOCK_SECURE | CLOCK_DSP | CLOCK_UDC | CLOCK_SNPU)
} CLOCK_TYPE;

void ClockEnable(CLOCK_TYPE clock_type);
void ClockDisable(CLOCK_TYPE clock_type);

void ClockInit(void);

// Wakeup Source
typedef enum {
    WAKEUP_SOURCE_AVAD  = 0x01,
    WAKEUP_SOURCE_RTC   = 0x02,
    WAKEUP_SOURCE_GPIO  = 0x04,
} WAKEUP_SOURCE;

// return the wakeup source which wakeup mcu
WAKEUP_SOURCE ClockSleep(WAKEUP_SOURCE wakeup_source);

#endif
