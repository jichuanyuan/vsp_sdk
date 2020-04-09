/* Voice Signal Preprocess
 * Copyright (C) 1991-2020 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_core.h: VSP Core
 *
 */

#ifndef __VSP_CORE_H__
#define __VSP_CORE_H__

#include <vsp_ioctl.h>
#include <vsp_context.h>
#include <vsp_message.h>
#include <vsp_led.h>

struct VspCore;
typedef struct VspCore VSP_CORE;

//=================================================================================================

int VspCoreInit(struct platform_device *pdev);
int VspCoreDone(void);

int VspCoreSuspend(void);
int VspCoreResume(void);
int VspCoreShutdown(void);

typedef void (*VSP_CORE_CALLBACK)(void *private_data);
int VspCoreRegisterCallback(VSP_CORE_CALLBACK callback, void *private_data);
int VspCoreUnregisterCallback(VSP_CORE_CALLBACK callback);

//=================================================================================================

struct VspHandle;
typedef struct VspHandle VSP_HANDLE;

VSP_HANDLE *VspCoreOpenHandle(void);
int VspCoreCloseHandle(VSP_HANDLE *handle);

// For CDEV IOC Commands
int VspCoreGetContext(VSP_HANDLE *handle, unsigned long ctx_arg);
int VspCorePutContext(VSP_HANDLE *handle, unsigned long ctx_arg);

int VspCoreLoadMcu(VSP_HANDLE *handle, unsigned long firmware_arg);
int VspCoreLoadDsp(VSP_HANDLE *handle, unsigned long firmware_arg);

int VspCoreSwitchMode(VSP_HANDLE *handle, VSP_IOC_MODE_TYPE type);
int VspCoreGetInfo(VSP_HANDLE *handle, unsigned long info_arg);
int VspCorePutLedFrame(VSP_HANDLE *handle, unsigned long info_arg);
int VspCoreFlushLedQueue(VSP_HANDLE *handle);
int VspCoreGetWakeupReason(VSP_HANDLE *handle, unsigned long info_arg);
int VspCoreGetBatteryVoltage(VSP_HANDLE *handle, unsigned long info_arg);
int VspCoreGetMcuCommand(VSP_HANDLE *handle, unsigned long info_arg);
int VspCoreSetParam(VSP_HANDLE *handle, unsigned long info_arg);
int VspCoreEnterUpgrade(VSP_HANDLE *handle, unsigned long info_arg);
int VspCoreReadTmpBuffer(VSP_HANDLE *handle, unsigned long arg);

// For ALSA Commands
int VspCoreGetRawContext(VSP_HANDLE *handle, VSP_CONTEXT *context);
short *VspCoreGetMicBuffer(VSP_CONTEXT *context, int channel_index);
short *VspCoreGetOutBuffer(VSP_CONTEXT *context);
unsigned long VspCoreGetCurrentPosition(VSP_HANDLE *handle);
int VspCoreGetRawInfo(VSP_HANDLE *handle, VMB_MC_MCU_INFO *info);

#endif /* __VSP_CORE_H__ */
