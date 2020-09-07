/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_process.h: Process a context
 *
 */

#ifndef __VSP_PROCESS_H__
#define __VSP_PROCESS_H__

#include <vsp_message.h>
#include <vsp_context.h>

// Algorithm Library should implement these functions
int VspInitialize(VSP_CONTEXT_HEADER *context_header);
int VspCleanUp(void);
int VspHandleException(int execption);

int VspSetParam(void *param_addr, unsigned int param_size);

int VspProcessStandby(VSP_CONTEXT *contex);
int VspProcessActive(VSP_CONTEXT *context);
int VspProcessModem(VSP_CONTEXT *context);
int VspProcessTalking(VSP_CONTEXT *context);
int VspProcessTest(VSP_CONTEXT *context);

int VspSnpuCallback(unsigned int module_id, unsigned int state, void *private_data);

void VspFreeModemResources(void);

#endif  /* __VSP_PROCESS_H__ */
