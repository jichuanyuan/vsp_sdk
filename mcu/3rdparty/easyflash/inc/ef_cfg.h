/*
 * This file is part of the EasyFlash Library.
 *
 * Copyright (c) 2015-2019, Armink, <armink.ztl@gmail.com>
 *
 * Permission is hereby granted, free of charge, to any person obtaining
 * a copy of this software and associated documentation files (the
 * 'Software'), to deal in the Software without restriction, including
 * without limitation the rights to use, copy, modify, merge, publish,
 * distribute, sublicense, and/or sell copies of the Software, and to
 * permit persons to whom the Software is furnished to do so, subject to
 * the following conditions:
 *
 * The above copyright notice and this permission notice shall be
 * included in all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED 'AS IS', WITHOUT WARRANTY OF ANY KIND,
 * EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
 * MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.
 * IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY
 * CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,
 * TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE
 * SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 *
 * Function: It is the configure head file for this library.
 * Created on: 2015-07-14
 */

#ifndef EF_CFG_H_
#define EF_CFG_H_

#include <autoconf.h>

/* using ENV function, default is NG (Next Generation) mode start from V4.0 */
#ifdef CONFIG_ENABLE_EF_USING_ENV
# define EF_USING_ENV
#endif

#ifdef EF_USING_ENV
/* Auto update ENV to latest default when current ENV version number is changed. */
/* #define EF_ENV_AUTO_UPDATE */
/**
 * ENV version number defined by user.
 * Please change it when your firmware add a new ENV to default_env_set.
 */
#define EF_ENV_VER_NUM                  (233) /* @note you must define it for a value, such as 0 */

/* MCU Endian Configuration, default is Little Endian Order. */
/* #define EF_BIG_ENDIAN  */

#endif /* EF_USING_ENV */

/* using IAP function */
// #define EF_USING_IAP

/* using save log function */
#ifdef CONFIG_ENABLE_EF_USING_LOG
# define EF_USING_LOG
#endif

/* The minimum size of flash erasure. May be a flash sector size. */
#define EF_ERASE_MIN_SIZE               (32768) /* @note you must define it for a value */

/* the flash write granularity, unit: bit
 * only support 1(nor flash)/ 8(stm32f4)/ 32(stm32f1) */
#define EF_WRITE_GRAN                   8   /* @note you must define it for a value */

/* The size of read_env and continue_ff_addr function used*/
#define EF_READ_BUF_SIZE                32  /* @default 32, Larger numbers can improve first-time speed of alloc_env but require more stack space*/
/*
 *
 * This all Backup Area Flash storage index. All used flash area configure is under here.
 * |----------------------------|   Storage Size
 * | Environment variables area |   ENV area size @see ENV_AREA_SIZE
 * |----------------------------|
 * |      Saved log area        |   Log area size @see LOG_AREA_SIZE
 * |----------------------------|
 * |(IAP)Downloaded application |   IAP already downloaded application, unfixed size
 * |----------------------------|
 *
 * @note all area sizes must be aligned with EF_ERASE_MIN_SIZE
 *
 * The EasyFlash add the NG (Next Generation) mode start from V4.0. All old mode before V4.0, called LEGACY mode.
 *
 * - NG (Next Generation) mode is default mode from V4.0. It's easy to settings, only defined the ENV_AREA_SIZE.
 * - The LEGACY mode has been DEPRECATED. It is NOT RECOMMENDED to continue using.
 *   Beacuse it will use ram to buffer the ENV and spend more flash erase times.
 *   If you want use it please using the V3.X version.
 */

/* backup area start address */
#define EF_START_ADDR                   (USER_STORAGE_OFFSET) /* @note you must define it for a value */

/* flash_map.json 文件中定义的 user_storage 大小，有几个 EF_ERASE_MIN_SIZE */
#define MAX_FLASH_SECTOR_NUM            ((PROXY_OFFSET - USER_STORAGE_OFFSET) / EF_ERASE_MIN_SIZE)

/* 确保 flash_map.json 文件中定义的 user_storage 段大小符合程序运行需求 */
/* 确保 配置菜单 中设置的分区数符合程序运行需求 且 不大于  user_storage 段大小 */
#if defined CONFIG_ENABLE_EF_USING_ENV && defined CONFIG_ENABLE_EF_USING_LOG
# if (MAX_FLASH_SECTOR_NUM < 4)
#  error "Increase the size of the "user_storage" field in the "flash_map.json" file."
# endif
# if ((CONFIG_ENV_AREA_SECTOR_NUM + CONFIG_LOG_AREA_SECTOR_NUM) > MAX_FLASH_SECTOR_NUM)
#  error "The length of the set log area exceeds the size of available space."
# endif
#elif defined CONFIG_ENABLE_EF_USING_ENV
# if (MAX_FLASH_SECTOR_NUM < 2)
#  error "Increase the size of the "user_storage" field in the "flash_map.json" file."
# endif
# if (CONFIG_ENV_AREA_SECTOR_NUM > MAX_FLASH_SECTOR_NUM)
#  error "The length of the set log area exceeds the size of available space."
# endif
#elif defined CONFIG_ENABLE_EF_USING_LOG
# if (MAX_FLASH_SECTOR_NUM < 2)
#  error "Increase the size of the "user_storage" field in the "flash_map.json" file."
# endif
# if (CONFIG_LOG_AREA_SECTOR_NUM > MAX_FLASH_SECTOR_NUM)
#  error "The length of the set log area exceeds the size of available space."
# endif
#endif

/* ENV area size. It's at least one empty sector for GC. So it's definition must more then or equal 2 flash sector size. */
#ifdef CONFIG_ENABLE_EF_USING_ENV
# define ENV_AREA_SIZE                   (EF_ERASE_MIN_SIZE * CONFIG_ENV_AREA_SECTOR_NUM)
#else
# define ENV_AREA_SIZE                   (0)
#endif

/* saved log area size */
#ifdef CONFIG_ENABLE_EF_USING_LOG
# define LOG_AREA_SIZE                   (EF_ERASE_MIN_SIZE * CONFIG_LOG_AREA_SECTOR_NUM)
#else
# define LOG_AREA_SIZE                   (0)
#endif

/* print debug information of flash */
// #define PRINT_DEBUG

#endif /* EF_CFG_H_ */
