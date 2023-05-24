/* Voice Signal Preprocess
 * Copyright (C) 2001-2020 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_mode_plc.c:
 */

#include <autoconf.h>

#include <stdio.h>
#include <string.h>
#include <base_addr.h>

#include <board_config.h>
#include <driver/delay.h>

#include <driver/misc.h>
#include <driver/uart.h>

#include <vsp_param.h>

#include "vsp_mode.h"
#include "vsp_buffer.h"
#include "common/vsp_plc_event.h"
#include "common/otp_uart/porting_uart.h"
#include "common/otp_uart/otp_uart.h"

#define LOG_TAG "[OTP]"

static void OtpTest(void)   //otp test示例
{
    VspGetOtpInfo("all"); //打印所有信息
    int ret = VspGetOtpLockStatus();  // 获取锁定的状态，判断是否锁定
    if(ret == 1){
        printf(LOG_TAG"otp is locked!\n");
    }else if(ret == 0){
        printf(LOG_TAG"otp is unlocked!\n");
    }else{
        printf(LOG_TAG"otp is lock status read error!\n");
    }

    VspwriteOtpAndReadCmp(0, "ffffffff"); // 在起始地址为5写入1100，并读取数据对比是否一致，一致代表烧录成功；
}


static int _OtpModeInit(VSP_MODE_TYPE prev_mode)
{
    printf(LOG_TAG"Init OTP mode\n");

    unsigned int start = get_time_ms();
    VspOtpInit();
    OtpTest();  //otp 示例
    printf(LOG_TAG"Init OTP mode done with %d ms\n", get_time_ms() - start);
    return 0;
}

//-------------------------------------------------------------------------------------------------

static void _OtpModeDone(VSP_MODE_TYPE next_mode)
{
    VspOtpDone();
    printf(LOG_TAG"Exit OTP mode\n");
}

//=================================================================================================

static void _OtpModeTick(void)
{

}



//=================================================================================================

const VSP_MODE_INFO vsp_otp_mode_info = {
    .type = VSP_MODE_OTP,
    .init = _OtpModeInit,
    .done = _OtpModeDone,
    .proc = NULL,
    .tick = _OtpModeTick
};

