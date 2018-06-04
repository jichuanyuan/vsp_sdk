/* Voice Signal Preprocess
 * Copyright (C) 1991-2017 Nationalchip Co., Ltd
 *
 * dsp_base.c: Support read and write register
 *
 */

#include <xtensa/xtruntime.h>
#include <xtensa/config/core.h>
#include <xtensa/tie/xt_ioports.h>

#include <base/dsp_mcu.h>

void DspWriteReg(unsigned int addr, unsigned int data)
{
    McuEnableVspCallback(0);
    WUR_EXPSTATE(addr);
    //while (CHECK_OPQ() != 0);
    WRITE_OPQ(data);
    McuEnableVspCallback(1);
}

unsigned int DspReadReg(unsigned int addr)
{
    unsigned int result;
    McuEnableVspCallback(0);
    WUR_EXPSTATE(addr);
    while (CHECK_IPQ() != 1);
    result = READ_IPQ();
    McuEnableVspCallback(1);
    return result;
}
