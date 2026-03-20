#include <string.h>
#include <autoconf.h>
#include <common.h>
#include "spi_nor_ids.h"

#ifdef CONFIG_GX8008B
SECTION_SRAM_RODATA
#endif
NORFLASH_INFO_T spinor_list[] = {
	/*--- en25qxx spi flash, eon silicon solution ---*/
	/* en25qh16-104HIP 16 MBit devices. */
	{"en25qh16",   0x001c7015,   0x200000,   DUAL_READ },
	/* en25q32b-104HIP 32 MBit devices. */
	{"en25q32",    0x001c3016,   0x400000,   DUAL_READ },
	/* en25qh32b-104HIP 32 MBit devices. */
	{"en25qh32b",  0x001c7016,   0x400000,   DUAL_READ | QUAD_READ },
	/* en25qh64a-104HIP 64 MBit devices. */
	{"en25qh64a",  0x001c7017,   0x800000,   DUAL_READ | QUAD_READ },
	/* en25q64-104HIP 64 MBit devices. */
	{"en25q64",    0x001c3017,   0x800000,  DUAL_READ },
	/* en25qx128a 128 MBit devices. */
	{"en25qx128a", 0x001c7118,   0x1000000,  DUAL_READ | QUAD_READ },

	/*--- gd25xx spi flash, GigaDevice ---*/
	/* gd25q16 16 MBit devices. */
	{"gd25q16",    0x00c84015,   0x200000,   DUAL_READ | QUAD_READ },
	{"gd25ve16c",  0x00c84215,   0x200000,   DUAL_READ | QUAD_READ },
	/* gd25q32 32 MBit devices.*/
	{"gd25q32",    0x00c84016,   0x400000,   DUAL_READ | QUAD_READ },
	{"gd25wq32e",  0x00c86516,   0x400000,   DUAL_READ | QUAD_READ },
	/* gd25q64 64 MBit devices. */
	{"gd25q64/yxw25q64e",    0x00c84017,   0x800000,  DUAL_READ | QUAD_READ },
	/* gd25q128 128 MBit devices.*/
	{"gd25q128",   0x00c84018,   0x1000000,  DUAL_READ | QUAD_READ },

	/*--- m25pxx spi flash, micron(numonyx) ---*/
#ifndef CONFIG_MCU_ENABLE_SPI_NOR_USE_4K_SECTORS
	/* flash m25p16 16MBit devices.*/
	{"m25p016",    0x00202015,   0x200000,   DUAL_READ },
	/* flash m25p128 128MBit devices.*/
	{"m25p128",    0x00202018,   0x1000000,  DUAL_READ },
#endif

	/*--- MXIC ---*/
	/* mx25l3206E 32 MBit devices.*/
	{"mx25l32",    0x00c22016,   0x400000,   DUAL_READ  },
	/* mx25l6433F 64 MBit devices.*/
	{"mx25l64",    0x00c22017,   0x800000,  DUAL_READ | QUAD_READ },
	/* mx25l12845G 128 MBit devices.*/
	{"mx25l128",   0x00c22018,   0x1000000,  DUAL_READ | QUAD_READ},

	/*--- winbond ---*/
	/* w25q16bv /W25Q16 16 MBit devices. */
	{"w25q16",     0x00ef4015,   0x200000,   DUAL_READ | QUAD_READ },
	/* w25q32bv /W25Q32 32 MBit devices. */
	{"w25q32",     0x00ef4016,   0x400000,   DUAL_READ | QUAD_READ },
	{"w25q32j",    0x00ef6016,   0x400000,   DUAL_READ | QUAD_READ },
	/* w25q64bv /W25Q64 64 MBit devices. */
	{"w25q64",     0x00ef4017,   0x800000,  DUAL_READ | QUAD_READ },
	/* w25q128bv /W25Q128 128 MBit devices. */
	{"w25q128",    0x00ef4018,   0x1000000,  DUAL_READ | QUAD_READ },

#ifndef CONFIG_MCU_ENABLE_SPI_NOR_USE_4K_SECTORS
	/*--- spansion ---*/
	/* s25fl032p 32 MBit devices.*/
	{"s25fl032p",   0x00010215,   0x400000,   DUAL_READ },
	/* s25fl064p 64 MBit devices.*/
	{"s25fl064p",   0x00010216,   0x800000,   DUAL_READ },
	/* s25fl128p 128 MBit devices.*/
	{"s25fl128p",   0x00012018,   0x1000000,  DUAL_READ },
	/* s25fl256s 128 MBit devices.*/
	{"s25fl256s",   0x00010219,   0x2000000,  DUAL_READ },
#endif

	/*--- 芯天下 ---*/
	/*xt25f04b  4 MBit devices.*/
	{"xt25f04b",   0x000b4013,   0x80000,   DUAL_READ | QUAD_READ },
	/*xt25f08b  8 MBit devices.*/
	{"xt25f08b",   0x000b4014,   0x100000,   DUAL_READ | QUAD_READ },
	/*xt25f16b  16 MBit devices.*/
	{"xt25f16b",   0x000b4015,   0x200000,   DUAL_READ | QUAD_READ },
	/*xt25f32b  32 MBit devices.*/
	{"xt25f32b",   0x000b4016,   0x400000,   DUAL_READ | QUAD_READ },
	/*xt25f64b  64 MBit devices.*/
	{"xt25f64b",   0x000b4017,   0x800000,   DUAL_READ | QUAD_READ },
	/*xt25f128f-w  128 MBit devices.*/
	{"xt25f128f-w",   0x000b4018,   0x1000000,   DUAL_READ | QUAD_READ },

	/*--- Boya Microelectronics ---*/
	/*by25q16bs 16 Mbit devices.*/
	{"by25q16bs/by25q16es",  0x00684015,   0x200000,   DUAL_READ | QUAD_READ },
	/*by25q32bs 32 Mbit devices.*/
	{"by25q32bs",  0x00684016,   0x400000,   DUAL_READ },
	/*by25q64as 64 Mbit devices.*/
	{"by25q64as",  0x00684017,   0x800000,  DUAL_READ },

	/*--- yichu technology ---*/
	/*YC25Q16W  16 Mbit devices.*/
	{"YC25Q16W",   0x005e4015,   0x200000,   DUAL_READ },

	/*--- Wuhan Xinxin---*/
	/* XM25QH16C 16Mbit devices.*/
	{"xm25qh16c",  0x00204015,   0x200000,   DUAL_READ | QUAD_READ },
	/* XM25QH32B 32Mbit devices.*/
	{"xm25qh32b",  0x00204016,   0x400000,   DUAL_READ | QUAD_READ },

	/*--- Zbit ---*/
	/* ZB25VQ32B 16Mbit devices.*/
	{"zb25vq16a",  0x005e6015,   0x200000,   DUAL_READ | QUAD_READ },
	/* ZB25VQ32B 32Mbit devices.*/
	{"zb25vq32b/d", 0x005e4016,  0x400000,   DUAL_READ | QUAD_READ },
	{"zb25lq32b",  0x005e5016,  0x400000,   DUAL_READ | QUAD_READ },
	/* ZB25VQ64  64Mbit devices.*/
	{"zb25vq64a",  0x005e4017,   0x800000,   DUAL_READ | QUAD_READ },
	/* ZB25VQ128  128Mbit devices.*/
	{"zb25vq128d", 0x005e4018,   0x1000000,  DUAL_READ | QUAD_READ },

	/*--- Zetta ---*/
	{"zd25q16b",   0x00ba6015,   0x200000,   DUAL_READ | QUAD_READ },

	/*--- ucun ---*/
	{"uc25wq80",   0x00b36014,   0x100000,   DUAL_READ | QUAD_READ },
	{"uc25wq16",   0x00b36015,   0x200000,   DUAL_READ | QUAD_READ },
	{"uc25hq32",   0x00b36016,   0x400000,   DUAL_READ | QUAD_READ },

	/*--- P25xx spi flash, puya ---*/
	/* P25Q16SH 16 MBit devices. */
	{"p25q16sh",    0x00856015,   0x200000,  DUAL_READ | QUAD_READ},
	/* P25Q32SH 32 MBit devices. */
	{"p25q32sh/l",  0x00856016,   0x400000,  DUAL_READ | QUAD_READ},
	{"p25q64sh",   0x00856017,   0x800000,   DUAL_READ | QUAD_READ},
	/* PY25Q64HA 64 MBit devices. */
	{"py25q64ha",  0x00852017,   0x800000,   DUAL_READ | QUAD_READ},
	/* PY25Q128HA 128 MBit devices. */
	{"py25q128ha", 0x00852018,   0x1000000,  DUAL_READ | QUAD_READ},

	/*--- fudan ---*/
	{"fm25q64a",   0x00a14017,   0x800000,   DUAL_READ | QUAD_READ },
	{"efm25f128a", 0x0020ba18,   0x1000000,  DUAL_READ | QUAD_READ },

	/* gt */
	{"gt25q80a",   0x00c46014,   0x100000,   DUAL_READ | QUAD_READ },
	{"gt25q32a",   0x00c46016,   0x400000,   DUAL_READ | QUAD_READ },

	/*--- lc ---*/
	{"lc25q4aa",   0x00e53118,   0x1000000,  DUAL_READ | QUAD_READ },

	/*--- xfabsemi ---*/
	{"x25q128es",  0x00684018,   0x1000000,  DUAL_READ | QUAD_READ },

	{NULL,         0x00,         0x00,       0 },            //end
};
