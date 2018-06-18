/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED
 *
 * boot.h: Definition of boot function
 *
 */

#ifndef __BOOT_H__
#define __BOOT_H__

#define LOG_TAG "<BOOT>"

/* Boot board init */
void BootBoardInit(void);
int BootBoardGetImageInfo(unsigned int *image_addr, unsigned int *image_size);

/* Boot Uart */
void BootUartInit(void);
void BootUartPut(int ch);
void BootUartPutString(const char *string);

/* Load Images */
int BootLoadUartImage(void);
int BootLoadRamImage(void);
int BootLoadSpiNorImage(void);
int BootLoadSpiNandImage(void);

#endif  /* __BOOT_H__ */
