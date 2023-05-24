/* Voice Signal Preprocess
 * Copyright (C) 1991-2017 Nationalchip Co., Ltd
 *
 * dsp_mcu.c: communication between MCU and DSP
 *
 */

#include <xtensa/xtruntime.h>
#include <xtensa/config/core.h>
#include <xtensa/tie/xt_ioports.h>
#include <xtensa/tie/xt_interrupt.h>

#include <base/base_reg.h>
#include <base/base_mcu.h>
#include <vsp/vsp_attr.h>

#include <base_addr.h>
#include <mcu_regs.h>
#include <autoconf.h>

static const unsigned int s_try_times = 40000; // 0.04Mcycles == 100 us

IRAM0_TEXT_ATTR void McuSetVspCallback(MCU_VSP_CALLBACK callback)
{
    _xtos_set_interrupt_handler(VSP_FLAG_IRQ_NUM, callback);
}

IRAM0_TEXT_ATTR void McuEnableVspCallback(int enable)
{
#if defined CONFIG_GXHifi4_170719A_G1708 
    if (enable) {
        // Register the task message interrupt handler and enable the interrupt
        _xtos_ints_on (1 << VSP_FLAG_IRQ_NUM);
    } else {
        _xtos_ints_off(1 << VSP_FLAG_IRQ_NUM);
    }
#elif defined CONFIG_GXHifi4_220409A_RI2108_XC
    if (enable) {
        // Register the task message interrupt handler and enable the interrupt
        xtos_interrupt_enable (VSP_FLAG_IRQ_NUM);
    } else {
        xtos_interrupt_disable(VSP_FLAG_IRQ_NUM);
    }
#endif
}

IRAM0_TEXT_ATTR int McuPostVspMessage(const unsigned *buffer, const unsigned int size)
{
    McuWaitMessageDone(s_try_times);

    // Copy data into register
    for (int i = 0; i < size; i++)
        DspWriteReg(REG_DSP_REG0 + i * 4, buffer[i]);

    // urgly design
    DSP_MCU_INT dsp_mcu_enable;
    dsp_mcu_enable.value = DspReadReg(REG_DSP_MCU_ENABLE);
    dsp_mcu_enable.vsp_flag = 1;
    DspWriteReg(REG_DSP_MCU_ENABLE, dsp_mcu_enable.value);

    // Invoke the interrupt to MCU
    DSP_MCU_INT dsp_mcu_reason;
    dsp_mcu_reason.value = DspReadReg(REG_DSP_MCU_REASON);
    dsp_mcu_reason.vsp_flag = 1;
    DspWriteReg(REG_DSP_MCU_REASON, dsp_mcu_reason.value);

    return 0;
}

IRAM0_TEXT_ATTR int McuWaitMessageDone(unsigned int try_times)
{
    // Check last interrupt is clear
    unsigned int begin = xthal_get_ccount();
    unsigned int interval = 0;
    DSP_MCU_INT dsp_mcu_reason;
    while (interval < try_times) {
        unsigned int current = xthal_get_ccount();
        interval = current > begin ? (current - begin) : (~0 - begin + current);
        dsp_mcu_reason.value = DspReadReg(REG_DSP_MCU_REASON);
        if (!dsp_mcu_reason.vsp_flag)
            break;
    }
    return interval;
}

