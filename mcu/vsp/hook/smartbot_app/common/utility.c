#include "utility.h"

/**
 * @brief 大端转小端
 * @param data 要转换的数据指针
 * @return 转换后的值
 */
uint32_t big_to_little_endian(uint32_t *data)
{
    uint32_t value = *data;
    return ((value & 0xFF000000) >> 24) |
           ((value & 0x00FF0000) >> 8) |
           ((value & 0x0000FF00) << 8) |
           ((value & 0x000000FF) << 24);
}

/**
 * @brief 小端转大端
 * @param data 要转换的数据指针
 * @return 转换后的值
 */
uint32_t little_to_big_endian(uint32_t *data)
{
    uint32_t value = *data;
    return ((value & 0x000000FF) << 24) |
           ((value & 0x0000FF00) << 8)  |
           ((value & 0x00FF0000) >> 8)  |
           ((value & 0xFF000000) >> 24);
}

/**
 * @brief 整数转大端字节数组
 * @param value 要转换的值
 * @param array 输出字节数组
 */
void int_to_big_endian(int32_t value, uint8_t *array)
{
    array[0] = (value >> 24) & 0xFF;
    array[1] = (value >> 16) & 0xFF;
    array[2] = (value >> 8)  & 0xFF;
    array[3] = value         & 0xFF;
}
