/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * base_reg.c: Support read and write register
 *
 */

#include <xtensa/xtruntime.h>
#include <xtensa/config/core.h>
#include <xtensa/tie/xt_ioports.h>

#include <base/base_mcu.h>
#include <vsp/vsp_attr.h>

IRAM0_TEXT_ATTR void DspWriteReg(unsigned int addr, unsigned int data)
{
    McuEnableVspCallback(0);
    WUR_EXPSTATE(addr);
    //while (CHECK_OPQ() != 0);
    WRITE_OPQ(data);
    McuEnableVspCallback(1);
}

IRAM0_TEXT_ATTR unsigned int DspReadReg(unsigned int addr)
{
    unsigned int result;
    McuEnableVspCallback(0);
    WUR_EXPSTATE(addr);
    while (CHECK_IPQ() != 1);
    result = READ_IPQ();
    McuEnableVspCallback(1);
    return result;
}
