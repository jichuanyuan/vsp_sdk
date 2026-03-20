#ifndef __UTILITY_H__
#define __UTILITY_H__

#include <stdint.h>

/**
 * @brief 大端转小端
 * @param data 要转换的数据指针
 * @return 转换后的值
 */
uint32_t big_to_little_endian(uint32_t *data);

/**
 * @brief 小端转大端
 * @param data 要转换的数据指针
 * @return 转换后的值
 */
uint32_t little_to_big_endian(uint32_t *data);

/**
 * @brief 整数转大端字节数组
 * @param value 要转换的值
 * @param array 输出字节数组
 */
void int_to_big_endian(int32_t value, uint8_t *array);


#endif  // __UTILITY_H__