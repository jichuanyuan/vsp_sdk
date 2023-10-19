/* Voice Signal Preprocess
 * Copyright (C) 2001-2019 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_hook_null.c
 *
 */

#include "vsp_hook.h"

#define LOG_TAG "[HOOK]"

//=================================================================================================
// Hook Event Process
int HookProcessInit(void) {
    GsWrite("Gs test\n", sizeof("Gs test\n"));
    return 0;
}

int HookEventResponse(PLC_EVENT plc_event) {return 0;}

int HookProcessTick(void) {
    unsigned char buf[16];
    int c = GsRead(buf, sizeof(buf));
    if (c) {
        GsWrite(buf, c);
        printf("GS Recv:");
        for (int i = 0; i < c; i++) {
            printf("0x%x,", buf[i]);
        }
        printf("\n");
    }
    return 0;
}

