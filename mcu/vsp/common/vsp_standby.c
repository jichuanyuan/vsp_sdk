/* Voice Signal Preprocess
 * Copyright (C) 2001-2022 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_plc_standby.c:
 */

#include <autoconf.h>

#include <stdio.h>
#include <string.h>

#include <driver/misc.h>
#include <driver/clock.h>

#include "../vsp_buffer.h"
#include "vsp_standby.h"

// Timeout Count
#define AVAD_TIMEOUT_COUNT      (CONFIG_VSP_STANDBY_AVAD_TIMEOUT_COUNT) // The unit is milliseconds
#define DVAD_TIMEOUT_COUNT      (CONFIG_VSP_STANDBY_DVAD_TIMEOUT_COUNT) // The unit is milliseconds
#define KWS_TIMEOUT_COUNT       (CONFIG_VSP_STANDBY_KWS_TIMEOUT_COUNT)  // The unit is milliseconds

#define VSP_CONTEXT_LENGTH      (VSP_FRAME_LENGTH*CONFIG_VSP_FRAME_NUM_PER_CONTEXT)

static struct {
    int                 init;   // 0: uninit   | 1: init
    int                 lock;   // 0: unlocked | 1: locked

    VSP_STANDBY_STATE   state;
    int                 count_down; // Count Down

    int (*WorkSuspend)(void);   // for work mode
    int (*WorkResume)(void);

    int (*HookSuspend)(void);   // for hook
    int (*HookResume)(void);
} s_standby = {0};

//=======================================================================//
int VspStandbyInit(VSP_STANDBY *vs)
{
    s_standby.init = 1;
    s_standby.lock = 0;
    s_standby.WorkSuspend = vs->Suspend;
    s_standby.WorkResume = vs->Resume;
    s_standby.HookSuspend = NULL;
    s_standby.HookResume = NULL;
    VspStandbyStateSet(vs->state);

    return 0;
}

int VspStandbyStateSet(VSP_STANDBY_STATE state)
{
    switch (state)
    {
    case VSP_STANDBY_STATE_WAIT:
        s_standby.state = state;
        s_standby.count_down = 0;
        break;
    case VSP_STANDBY_STATE_AVAD:
        s_standby.state = state;
        s_standby.count_down = AVAD_TIMEOUT_COUNT / VSP_CONTEXT_LENGTH;
        break;
    case VSP_STANDBY_STATE_DVAD:
        s_standby.state = state;
        s_standby.count_down = DVAD_TIMEOUT_COUNT / VSP_CONTEXT_LENGTH;
        break;
    case VSP_STANDBY_STATE_WAKUP:
        s_standby.state = state;
        s_standby.count_down = KWS_TIMEOUT_COUNT / VSP_CONTEXT_LENGTH;
        break;
    default:
        break;
    }

    return 0;
}

VSP_STANDBY_STATE VspStandbyStateGet(void)
{
    return s_standby.state;
}

int VspStandbyStateLoop(VSP_CONTEXT *context)
{
#ifdef CONFIG_VSP_STANDBY_STATE_LOOP_FUNCTION_ENABLE
    if (!s_standby.init || s_standby.lock)
        return 0;

    printf("vad %d\n", context->vad);
    if (s_standby.state == VSP_STANDBY_STATE_AVAD) {
        if (context->vad) { // if VAD, switch to DVAD
            VspStandbyStateSet(VSP_STANDBY_STATE_DVAD);
        }
        else {  // Count down
            s_standby.count_down--;
            if (!s_standby.count_down) {
                VspStandbyStateSet(VSP_STANDBY_STATE_WAIT);
            }
        }
    }
    else if (s_standby.state == VSP_STANDBY_STATE_DVAD) {
        if (context->vad) {
            VspStandbyStateSet(VSP_STANDBY_STATE_DVAD);
            if (context->kws) {
                VspStandbyStateSet(VSP_STANDBY_STATE_WAKUP);
            }
        }
        else {  // Count down
            s_standby.count_down--;
            if (!s_standby.count_down) {
                VspStandbyStateSet(VSP_STANDBY_STATE_AVAD);
            }
        }
    }
    else if (s_standby.state == VSP_STANDBY_STATE_WAKUP) {
        if (context->vad) {
            VspStandbyStateSet(VSP_STANDBY_STATE_WAKUP);
        }
        else {  // Count down
            s_standby.count_down--;
            if (!s_standby.count_down) {
                VspStandbyStateSet(VSP_STANDBY_STATE_AVAD);
            }
        }
    }
#endif
    return 0;
}

int VspStandbyProcess(void)
{
    if (!s_standby.init || s_standby.lock)
        return 0;

    if (s_standby.state == VSP_STANDBY_STATE_WAIT) {
        WAKEUP_SOURCE wakeup_source = 0;

        BoardSuspend();

        if (s_standby.HookSuspend != NULL)
            s_standby.HookSuspend();

        if (s_standby.WorkSuspend != NULL)
            s_standby.WorkSuspend();

#ifdef CONFIG_VSP_STANDBY_WAKEUP_AVAD_FUNCTION_ENABLE
        wakeup_source |= WAKEUP_SOURCE_AVAD;
#endif

#ifdef CONFIG_VSP_STANDBY_WAKEUP_GPIO_FUNCTION_ENABLE
        wakeup_source |= WAKEUP_SOURCE_GPIO;
#endif
        // Sleep MCU Here!
        printf("Sleep...");
        ClockSleep(wakeup_source);

        BoardResume();

        if (s_standby.WorkResume != NULL)
            s_standby.WorkResume();

        if (s_standby.HookResume != NULL)
            s_standby.HookResume();

        printf("Wake!\n");
    }

    return 0;
}

int VspStandbyDone(void)
{
    s_standby.init = 0;
    s_standby.lock = 0;
    s_standby.WorkSuspend = NULL;
    s_standby.WorkResume = NULL;
    s_standby.HookSuspend = NULL;
    s_standby.HookResume = NULL;

    return 0;
}

void VspStandbySetHookSuspend(CALLBACK Suspend)
{
    s_standby.HookSuspend = Suspend;
}

void VspStandbySetHookResume(CALLBACK Resume)
{
    s_standby.HookResume = Resume;
}

void VspStandbyLock(void)
{
    s_standby.lock = 1;
}

void VspStandbyUnlock(void)
{
    s_standby.lock = 0;
}
