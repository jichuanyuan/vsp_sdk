/* Voice Signal Preprocess
 * Copyright (C) 2001-2019 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_main_mini.c: MCU main routine for 8008/8008b
 *
 */

#include <autoconf.h>

#include <stdio.h>
#include <string.h>

#include <base_addr.h>

#include <driver/console.h>
#include <driver/irq.h>
#include <driver/delay.h>
#include <driver/timer.h>
#include <driver/dsp.h>
#include <driver/misc.h>
#include <driver/pmu.h>
#include <driver/clock.h>
#include <driver/rtc.h>
#include <driver/otp.h>
#include <driver/usb_gadget.h>
#include <driver/udc.h>
#include <driver/dma_axi.h>
#include <driver/imageinfo.h>
#include <vsp_message.h>

#include <board_config.h>

#include "vsp_mode.h"
#include "vsp_buffer.h"
#include "vsp_upgrade.h"

#include "common/vsp_uart_proxy.h"
#include "common/uart_message_v2.h"

#define LOG_TAG "[MAIN]"

#ifdef CONFIG_MCU_ENABLE_EASY_LOGGER
#include "common/vsp_easylog.h"
#endif

//=================================================================================================
static void _SystemInit(void)
{
    CacheInit();
    gx_irq_init();
    BoardInit();
    ConsoleInit();

    DelayInit();

    GsOpen();

#ifdef CONFIG_MCU_ENABLE_EASY_LOGGER
    easylog_init();
#endif

    // Print out system information
    printf("Voice Signal Preprocess\n");
    printf("Copyright (C) 2001-2019 NationalChip Co., Ltd\n");
    printf("ALL RIGHTS RESERVED!\n");
    printf("Hello MCU!\n");
    printf("MCU <-> DSP Message Version: [%0X]\n", VSP_MESSAGE_VERSION_BTW_MCU_DSP);
    printf("Board Model:[%s]\n", CONFIG_BOARD_MODEL);
    printf("MCU Version:[%s]\n", MCU_VERSION);
    printf("Build Date: [%s]\n", BUILD_TIME);

    // Print out chip information
    OtpInit(OTP_MODE_READONLY);
    char chip_name[OTP_CHIP_NAME_LENGTH + 1] = {0};
    OtpGetChipName(chip_name, OTP_CHIP_NAME_LENGTH);
    printf("CHIP NAME:  [%s]\n", chip_name);

    unsigned long long public_id = 0;
    OtpGetPublicID(&public_id);
    printf("PUBLIC ID:  [%016llx]\n", public_id);
    OtpDone();

#if ((defined _XTAL_FREQ_) && (defined _PLL_FREQ_) && (defined _MCU_FREQ_) && (defined _DSP_FREQ_) && (defined _SRAM_FREQ_) && (defined _FLASH_FREQ_))
    printf("====================================================\n");
    printf("XTAL  Freq: %dHz\n", _XTAL_FREQ_);
    printf("PLL   Freq: %dHz\n", _PLL_FREQ_);
    printf("MCU   Freq: %dHz\n", _MCU_FREQ_);
    printf("DSP   Freq: %dHz\n", _DSP_FREQ_);
    printf("SRAM  Freq: %dHz\n", _SRAM_FREQ_);
    printf("FLASH Freq: %dHz\n", _FLASH_FREQ_);
    printf("====================================================\n");
#endif
    // ImageInfoInit(IMAGE_INFO_OFFSET); //这个基本没有用过，在这里有1s的耗时，对启动时间有影响

#ifdef CONFIG_GX8008B
    dw_dmac_init();
#endif
    TimerInit(100);

#ifndef CONFIG_MCU_UDC_ENABLED
    UdcDisable();
#endif

#ifdef CONFIG_VSP_UART_PROXY_ENABLE
    VspUartProxy();
#endif

}

//-------------------------------------------------------------------------------------------------

static void _SystemDone(void)
{
    DspDone();
    GsClose();
    CacheDone();
    TimerDone();
    BoardDone();
    gx_disable_all_interrupt();
#ifdef CONFIG_MCU_ENABLE_EASY_LOGGER
    easylog_deinit();
#endif
}

//=================================================================================================
#ifdef CONFIG_MCU_ENABLE_STACK_MONITORING
int VspStackSecurityMonitoring(void)
{
    extern int _start_stack_section_;
    unsigned int *start_stack = (unsigned int*)&_start_stack_section_;
    for (int i = 0; i < 50; i++) {
        if (start_stack[i] != 0) {
            printf (LOG_TAG"Error, The Stack May Used Up, Top[%#x],[Addr:%#x, Value:%#x]\n", &_start_stack_section_, &start_stack[i], start_stack[i]);
            while(1);
        }
    }

    return 0;
}

int VspStackInit(void)
{
    extern int _start_stack_section_ , _end_stack_section_;
    memset(&_start_stack_section_, 0, (unsigned int)&_end_stack_section_ - (unsigned int)&_start_stack_section_);

    return 0;
}
#endif

int main(int argc, char **argv)
{
    /* clear BSS section */
    extern int _start_bss_ , _end_bss_;
    memset(&_start_bss_, 0, (uint32_t)&_end_bss_ - (uint32_t)&_start_bss_);

#ifdef CONFIG_MCU_ENABLE_STACK_MONITORING
    VspStackInit();
#endif
    // In cold boot
    ClockInit();
    _SystemInit();

#if defined(CONFIG_VSP_INIT_WORKMODE_BOOT)
    VspInitMode(VSP_MODE_BOOT);
#elif defined(CONFIG_VSP_INIT_WORKMODE_UAC)
    VspInitMode(VSP_MODE_UAC);
#elif defined(CONFIG_VSP_INIT_WORKMODE_CODEC)
    VspInitMode(VSP_MODE_CODEC);
#elif defined(CONFIG_VSP_INIT_WORKMODE_PLC)
    VspInitMode(VSP_MODE_PLC);
#elif defined(CONFIG_VSP_INIT_WORKMODE_FACTORY)
    VspInitMode(VSP_MODE_FACTORY);
#elif defined(CONFIG_VSP_INIT_WORKMODE_OTP)
    VspInitMode(VSP_MODE_OTP);
#else
    VspInitMode(VSP_MODE_IDLE);
#endif


    while(VspModeTick()) {
#ifdef CONFIG_VSP_UART_PROXY_ENABLE
        UartMessageAsyncTick();
#endif
#ifdef CONFIG_MCU_ENABLE_STACK_MONITORING
        VspStackSecurityMonitoring();
#endif

    }
    _SystemDone();

#ifdef CONFIG_VSP_HAS_UPGRADE_MODE
    if (VspGetExitReason() == VSP_EXIT_TO_ENTER_UPGRADE)
        VspUpgrade();
#endif

    return 0;
}
