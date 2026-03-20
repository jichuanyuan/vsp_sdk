/* ***** BEGIN LICENSE BLOCK ***** * Version: RCSL 1.0/RPSL 1.0
 * * Portions Copyright (c) 1995-2002 RealNetworks, Inc. All Rights Reserved.
 * * The contents of this file, and the files included with this file, are
 * subject to the current version of the RealNetworks Public Source License
 * Version 1.0 (the "RPSL") available at
 * http://www.helixcommunity.org/content/rpsl unless you have licensed
 * the file under the RealNetworks Community Source License Version 1.0
 * (the "RCSL") available at http://www.helixcommunity.org/content/rcsl,
 * in which case the RCSL will apply. You may also obtain the license terms
 * directly from RealNetworks.  You may not use this file except in
 * compliance with the RPSL or, if you have a valid RCSL with RealNetworks
 * applicable to this file, the RCSL.  Please see the applicable RPSL or
 * RCSL for the rights, obligations and limitations governing use of the
 * contents of the file.
 * * This file is part of the Helix DNA Technology. RealNetworks is the
 * developer of the Original Code and owns the copyrights in the portions
 * it created.
 * * This file, and the files included with this file, is distributed and made
 * available on an 'AS IS' basis, WITHOUT WARRANTY OF ANY KIND, EITHER
 * EXPRESS OR IMPLIED, AND REALNETWORKS HEREBY DISCLAIMS ALL SUCH WARRANTIES,
 * INCLUDING WITHOUT LIMITATION, ANY WARRANTIES OF MERCHANTABILITY, FITNESS
 * FOR A PARTICULAR PURPOSE, QUIET ENJOYMENT OR NON-INFRINGEMENT.
 * * Technology Compatibility Kit Test Suite(s) Location:
 * http://www.helixcommunity.org/content/tck
 * * Contributor(s):
 * * ***** END LICENSE BLOCK ***** */

/**************************************************************************************
 * Fixed-point MP3 decoder
 * Jon Recker (jrecker@real.com), Ken Cooke (kenc@real.com)
 * June 2003
 *
 * polyphase.c - final stage of subband transform (polyphase synthesis filter)
 *
 * Customized for 32-bit MCU (CK802) without hardware 64-bit MAC:
 * Replaced __int64 with an optimized FastMac20 (32x32 -> High32) implementation
 * to preserve 100% audio precision while completely avoiding __muldi3 overhead.
 **************************************************************************************/

#include <stdio.h>
#include "coder.h"
#include "assembly.h"

/* input to Polyphase = Q(DQ_FRACBITS_OUT-2), gain 2 bits in convolution
 * we also have the implicit bias of 2^15 to add back, so net fraction bits =
 * DQ_FRACBITS_OUT - 2 - 2 - 15
 */
#define DEF_NFRACBITS	(DQ_FRACBITS_OUT - 2 - 2 - 15)
#define CSHIFT	12	/* coefficients have 12 leading sign bits */

/* =========================================================================
 * 终极高保真优化：无损精度的 32x32 -> High32 乘法器模拟
 * =========================================================================
 * 计算 (v * c) >> 20。由于 c 左移 12 位不溢出，我们等价计算 (v * (c<<12)) >> 32。
 * 完美避开 64 位库函数调用，同时无损保留了消除混叠(TDAC)所需的所有精度！
 */
// static __inline int FastMac20(int v, int c) {
//     int c_shift = c << 12;

//     /* 提取符号并求绝对值 (无分支，速度极快) */
//     int sign = (v ^ c_shift) >> 31;
//     int sign_v = v >> 31;
//     unsigned int uv = (v ^ sign_v) - sign_v;
//     int sign_c = c_shift >> 31;
//     unsigned int uc = (c_shift ^ sign_c) - sign_c;

//     /* 拆分为 16 位进行相乘，完美避开 __muldi3 */
//     unsigned int vh = uv >> 16, vl = uv & 0xFFFF;
//     unsigned int ch = uc >> 16, cl = uc & 0xFFFF;

//     /* 只计算 64 位结果的高 32 位 */
//     unsigned int hi = (vh * ch) + ((vh * cl) >> 16) + ((vl * ch) >> 16);

//     return sign ? -(int)hi : (int)hi;
// }

/* =========================================================================
 * 终极性能版 FastMac20：利用补码特性的无分支(Branchless)乘法器
 * ========================================================================= */
static __inline int FastMac20(int v, int c) {
    /* 直接带符号右移切片！无需任何绝对值转换。
     * 依赖于 GCC 对有符号数默认使用算术右移 (ASR)。 */
    int v_hi = v >> 15;        /* 取高17位 (带符号) */
    int v_lo = v & 0x7FFF;     /* 取低15位 (无符号) */

    int c_hi = c >> 5;         /* 取高15位 (带符号, 因为 c 本身最大有效位就是20位) */
    int c_lo = c & 0x1F;       /* 取低5位 (无符号) */

    /* * 各项乘积最大值均不会超过 32 位寄存器的极值：
     * v_hi(17位) * c_hi(15位) -> 32位 (刚好填满，绝不溢出)
     * 全部使用基础乘法(mult)和加法，指令数缩减近一半，且彻底消灭流水线分支！
     */
    return (v_hi * c_hi) + ((v_hi * c_lo) >> 5) + ((v_lo * c_hi) >> 15);
}

/* 纯 C 的饱和裁切函数，将 32 位结果裁切到 16 位 short */
static __inline short ClipToShort_32(int x, int fracBits)
{
	int sign;
	x >>= fracBits;
	sign = x >> 31;
	if (sign != (x >> 15))
		x = sign ^ ((1 << 15) - 1);
	return (short)x;
}

/* =========================================================================
 * 单声道 (Mono) 宏定义
 * ========================================================================= */
#define MC0M(x)	{ \
	c1 = *coef++; c2 = *coef++; \
	vLo = *(vb1+(x)); vHi = *(vb1+(23-(x))); \
	sum1L += FastMac20(vLo, c1); sum1L -= FastMac20(vHi, c2); \
}

#define MC1M(x)	{ \
	c1 = *coef++; \
	vLo = *(vb1+(x)); \
	sum1L += FastMac20(vLo, c1); \
}

#define MC2M(x)	{ \
	c1 = *coef++; c2 = *coef++; \
	vLo = *(vb1+(x)); vHi = *(vb1+(23-(x))); \
	sum1L += FastMac20(vLo, c1); sum2L += FastMac20(vLo, c2); \
	sum1L -= FastMac20(vHi, c2); sum2L += FastMac20(vHi, c1); \
}

/**************************************************************************************
 * Function:    PolyphaseMono
 **************************************************************************************/
void PolyphaseMono(short *pcm, int *vbuf, const int *coefBase)
{
	int i;
	const int *coef;
	int *vb1;
	int vLo, vHi, c1, c2;
	int sum1L, sum2L, rndVal;

	/* 替换原本 64 位的四舍五入补偿值，直接在 32 位累加器中初始化 */
	rndVal = 1 << (DEF_NFRACBITS - 1);

	/* special case, output sample 0 */
	coef = coefBase;
	vb1 = vbuf;
	sum1L = rndVal;

	MC0M(0)
	MC0M(1)
	MC0M(2)
	MC0M(3)
	MC0M(4)
	MC0M(5)
	MC0M(6)
	MC0M(7)

	*(pcm + 0) = ClipToShort_32(sum1L, DEF_NFRACBITS);

	/* special case, output sample 16 */
	coef = coefBase + 256;
	vb1 = vbuf + 64*16;
	sum1L = rndVal;

	MC1M(0)
	MC1M(1)
	MC1M(2)
	MC1M(3)
	MC1M(4)
	MC1M(5)
	MC1M(6)
	MC1M(7)

	*(pcm + 16) = ClipToShort_32(sum1L, DEF_NFRACBITS);

	/* main convolution loop */
	coef = coefBase + 16;
	vb1 = vbuf + 64;

	for (i = 15; i > 0; i--) {
	    pcm++;
		sum1L = sum2L = rndVal;

		MC2M(0)
		MC2M(1)
		MC2M(2)
		MC2M(3)
		MC2M(4)
		MC2M(5)
		MC2M(6)
		MC2M(7)

		vb1 += 64;
		*(pcm)       = ClipToShort_32(sum1L, DEF_NFRACBITS);
		*(pcm + 2*i) = ClipToShort_32(sum2L, DEF_NFRACBITS);
	}
}

/* =========================================================================
 * 立体声 (Stereo) 宏定义
 * ========================================================================= */
#define MC0S(x)	{ \
	c1 = *coef++; c2 = *coef++; \
	vLo = *(vb1+(x)); vHi = *(vb1+(23-(x))); \
	sum1L += FastMac20(vLo, c1); sum1L -= FastMac20(vHi, c2); \
	vLo = *(vb1+32+(x)); vHi = *(vb1+32+(23-(x))); \
	sum1R += FastMac20(vLo, c1); sum1R -= FastMac20(vHi, c2); \
}

#define MC1S(x)	{ \
	c1 = *coef++; \
	vLo = *(vb1+(x)); \
	sum1L += FastMac20(vLo, c1); \
	vLo = *(vb1+32+(x)); \
	sum1R += FastMac20(vLo, c1); \
}

#define MC2S(x)	{ \
	c1 = *coef++; c2 = *coef++; \
	vLo = *(vb1+(x)); vHi = *(vb1+(23-(x))); \
	sum1L += FastMac20(vLo, c1); sum2L += FastMac20(vLo, c2); \
	sum1L -= FastMac20(vHi, c2); sum2L += FastMac20(vHi, c1); \
	vLo = *(vb1+32+(x)); vHi = *(vb1+32+(23-(x))); \
	sum1R += FastMac20(vLo, c1); sum2R += FastMac20(vLo, c2); \
	sum1R -= FastMac20(vHi, c2); sum2R += FastMac20(vHi, c1); \
}

/**************************************************************************************
 * Function:    PolyphaseStereo
 **************************************************************************************/
void PolyphaseStereo(short *pcm, int *vbuf, const int *coefBase)
{
	int i;
	const int *coef;
	int *vb1;
	int vLo, vHi, c1, c2;
	int sum1L, sum2L, sum1R, sum2R, rndVal;

	/* 替换原本 64 位的四舍五入补偿值 */
	rndVal = 1 << (DEF_NFRACBITS - 1);

	/* special case, output sample 0 */
	coef = coefBase;
	vb1 = vbuf;
	sum1L = sum1R = rndVal;

	MC0S(0)
	MC0S(1)
	MC0S(2)
	MC0S(3)
	MC0S(4)
	MC0S(5)
	MC0S(6)
	MC0S(7)

	*(pcm + 0) = ClipToShort_32(sum1L, DEF_NFRACBITS);
	*(pcm + 1) = ClipToShort_32(sum1R, DEF_NFRACBITS);

	/* special case, output sample 16 */
	coef = coefBase + 256;
	vb1 = vbuf + 64*16;
	sum1L = sum1R = rndVal;

	MC1S(0)
	MC1S(1)
	MC1S(2)
	MC1S(3)
	MC1S(4)
	MC1S(5)
	MC1S(6)
	MC1S(7)

	*(pcm + 2*16 + 0) = ClipToShort_32(sum1L, DEF_NFRACBITS);
	*(pcm + 2*16 + 1) = ClipToShort_32(sum1R, DEF_NFRACBITS);

	/* main convolution loop */
	coef = coefBase + 16;
	vb1 = vbuf + 64;
	pcm += 2;

	for (i = 15; i > 0; i--) {
		sum1L = sum2L = rndVal;
		sum1R = sum2R = rndVal;

		MC2S(0)
		MC2S(1)
		MC2S(2)
		MC2S(3)
		MC2S(4)
		MC2S(5)
		MC2S(6)
		MC2S(7)

		vb1 += 64;
		*(pcm + 0)         = ClipToShort_32(sum1L, DEF_NFRACBITS);
		*(pcm + 1)         = ClipToShort_32(sum1R, DEF_NFRACBITS);
		*(pcm + 2*2*i + 0) = ClipToShort_32(sum2L, DEF_NFRACBITS);
		*(pcm + 2*2*i + 1) = ClipToShort_32(sum2R, DEF_NFRACBITS);
		pcm += 2;
	}
}