/* Voice Signal Preprocess
 * Copyright (C) 2001-2019 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_attr.h: Provide attribute define
 *
 */

#ifndef __VSP_ATTR_H__
#define __VSP_ATTR_H__

#include <stdint.h>
#define ALIGNED(addr, align)   (void *)(((uintptr_t) (addr) + ((uintptr_t) align - 1)) & ~((uintptr_t) align - 1))

#define ALIGNED_ATTR(x)    __attribute__((aligned(x)))

#define IRAM0_TEXT_ATTR    __attribute__((section(".iram0.text")))
#define DRAM0_BSS_ATTR     __attribute__((section(".dram0.bss")))
#define DRAM0_DATA_ATTR    __attribute__((section(".dram0.data")))
#define DRAM0_RODATA_ATTR  __attribute__((section(".dram0.rodata")))

#define SRAM_TEXT_ATTR     __attribute__((section(".sram.text")))
#define SRAM_BSS_ATTR      __attribute__((section(".sram.bss")))
#define SRAM_DATA_ATTR     __attribute__((section(".sram.data")))
#define SRAM_RODATA_ATTR   __attribute__((section(".sram.rodata")))

#ifdef CONFIG_DSP_ENABLE_XIP
#define XIP_TEXT_ATTR      __attribute__((section(".xip.text")))
#define XIP_RODATA_ATTR    __attribute__((section(".xip.rodata")))
#else
#define XIP_TEXT_ATTR
#define XIP_RODATA_ATTR
#endif

#define DDR_TEXT_ATTR      __attribute__((section(".ddr.text")))
#define DDR_BSS_ATTR       __attribute__((section(".ddr.bss")))
#define DDR_DATA_ATTR      __attribute__((section(".ddr.data")))
#define DDR_RODATA_ATTR    __attribute__((section(".ddr.rodata")))

# ifdef CONFIG_DSP_ENABLE_DDR
#  undef XIP_RODATA_ATTR
#  define XIP_RODATA_ATTR DDR_RODATA_ATTR
#  undef XIP_TEXT_ATTR
#  define XIP_TEXT_ATTR DDR_TEXT_ATTR
# endif

#endif  /* __VSP_ATTR_H__ */
