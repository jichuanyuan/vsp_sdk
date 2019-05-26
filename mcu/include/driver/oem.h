/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * oem.h: MCU OEM driver
 *
 */

#ifndef __OEM_H__
#define __OEM_H__

#include <common.h>

int OEMGetHardwareVersion(unsigned int *hard_version);
int OEMGetSoftwareVersion(unsigned int *soft_version);
int OEMGetSoftwareCRC32(unsigned int *crc32);
int OEMGetVenderId(unsigned short *vender_id);
int OEMGetProductId(unsigned short *product_id);
int OEMGetSN(unsigned char *sn);
int OEMInit(unsigned int offset);
void OEMDone(void);

#endif /* __OEM_H__ */

