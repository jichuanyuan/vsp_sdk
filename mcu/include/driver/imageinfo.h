/* Voice Signal Preprocess
 * Copyright (C) 2001-2019 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * imageinfo.h: MCU IMAGEINFO driver
 *
 */

#ifndef __IMAGEINFO_H__
#define __IMAGEINFO_H__

#include <common.h>

#define IMAGEINFO_SIZE (64 * 1024)

int ImageInfoGetSoftwareVersion(unsigned int *image_version);
int ImageInfoGetSoftwareCRC32(unsigned int *crc32);
int ImageInfoInit(unsigned int offset);
void ImageInfoDone(void);

#endif /* __IMAGEINFO_H__ */

