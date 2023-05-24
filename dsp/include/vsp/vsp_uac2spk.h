/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_helper.h: Some helper function for process context
 *
 */

#ifndef __VSP_UAC2SPK__
#define __VSP_UAC2SPK__

#include <vsp_context.h>

int UacDownInit(unsigned char *addr, unsigned int size, unsigned char channel);
int UacDownDataSave(unsigned char *r_addr, unsigned char onoff);
int UacDownDataPut2SPK(VSP_CONTEXT *context);
int UacDownDataDone();

#endif // __VSP_UAC2SPK__
