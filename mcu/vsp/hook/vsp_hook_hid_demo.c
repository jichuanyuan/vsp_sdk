/* Voice Signal Preprocess
 * Copyright (C) 2001-2019 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_hook_null.c
 *
 */

#include "vsp_hook.h"
#include <driver/usb_gadget.h>
#include <driver/uac2_core.h>
#include <driver/delay.h>

#define LOG_TAG "[HOOK]"

//=================================================================================================
// Hook Event Process
static int s_hid_handle;
int HookProcessInit(void)
{
    s_hid_handle = HidOpen();
    return 0;
}

int HookEventResponse(PLC_EVENT plc_event) { return 0;}

int HookProcessTick(void)
{
    unsigned char hid_send_buff[64];
    unsigned char hid_recv_buff[64];
    static unsigned int i = 0;
    int ret;

    memset (hid_recv_buff, 0, sizeof(hid_recv_buff));
    memset (hid_send_buff, 0, sizeof(hid_send_buff));

    // 对方可以发送小数据量进行测试
    ret = HidRead(s_hid_handle, hid_recv_buff, sizeof(hid_recv_buff));
    if (ret > 0) {
        printf ("received : %s; index: %d\n", hid_recv_buff, i);
        sprintf (hid_send_buff, "xxxrecved : %s  index:%d", hid_recv_buff, i);
        ret = HidWrite(s_hid_handle, hid_send_buff, sizeof(hid_send_buff));
        if (ret != sizeof(hid_send_buff)) {
            printf ("hid write ret : %d\n", ret);
        }
        i++;
    }
    mdelay(1000);
    return 0;
}

