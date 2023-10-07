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

# define HID_MAX_PACKET_SIZE 64
# define HID_RECV_REPORT_ID 0xF2
# define HID_SEND_REPORT_ID 0xF1
static int s_hid_handle;
int HookProcessInit(void)
{
    s_hid_handle = HidOpen();
    return 0;
}

int HookEventResponse(PLC_EVENT plc_event) { return 0;}

int HookProcessTick(void)
{
    unsigned char hid_send_buff[HID_MAX_PACKET_SIZE];
    unsigned char hid_recv_buff[HID_MAX_PACKET_SIZE];
    static unsigned int i = 0;
    int ret;

    memset (hid_recv_buff, 0, sizeof(hid_recv_buff));
    memset (hid_send_buff, 0, sizeof(hid_send_buff));

    // 对方可以发送小数据量进行测试
    ret = HidRead(s_hid_handle, hid_recv_buff, sizeof(hid_recv_buff));
    if (ret > 0) {
        // decoder report id
        if (hid_recv_buff[0] == HID_RECV_REPORT_ID) {
            printf ("received: [%s]; index: %d\n", &hid_recv_buff[1], i);
            sprintf (hid_send_buff, "xxxrecved : %s  index:%d", &hid_recv_buff[1], i);
            hid_send_buff[0] = HID_SEND_REPORT_ID;
            ret = HidWrite(s_hid_handle, hid_send_buff, sizeof(hid_send_buff));
            if (ret != sizeof(hid_send_buff)) {
                printf ("hid write ret : %d\n", ret);
            } else {
                printf ("send: [%s]; send repoot ID %d\n", &hid_send_buff[1], hid_send_buff[0]);
            }
        } else {
            printf("Failed! This demo need Report-ID: %d, but now is %d!\n", HID_RECV_REPORT_ID, hid_recv_buff[0]);
        }
        i++;
    }
    mdelay(1000);
    return 0;
}

