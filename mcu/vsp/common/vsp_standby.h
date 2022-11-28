#ifndef __VSP_STANDBY_H__
#define __VSP_STANDBY_H__

#include <vsp_context.h>

typedef enum {
    VSP_STANDBY_STATE_WAIT,         // AudioIn wait for the AVAD signal
    VSP_STANDBY_STATE_AVAD,         // Process Audio for VAD signal
    VSP_STANDBY_STATE_DVAD,         // Process Audio for KWS signal
    VSP_STANDBY_STATE_WAKUP,        // Wait for CPU resume
} VSP_STANDBY_STATE;

typedef int (*CALLBACK)(void);

typedef struct {
    VSP_STANDBY_STATE   state;
    CALLBACK Suspend;
    CALLBACK Resume;
} VSP_STANDBY;      //for work mode;


int VspStandbyInit(VSP_STANDBY *vs);
int VspStandbyStateSet(VSP_STANDBY_STATE state);
VSP_STANDBY_STATE VspStandbyStateGet(void);
int VspStandbyStateLoop(VSP_CONTEXT *context);
int VspStandbyProcess(void);
int VspStandbyDone(void);

// hook
void VspStandbySetHookSuspend(CALLBACK Suspend);
void VspStandbySetHookResume(CALLBACK Resume);

// LOCK
void VspStandbyLock(void);
void VspStandbyUnlock(void);

#endif // __VSP_STANDBY_H__
