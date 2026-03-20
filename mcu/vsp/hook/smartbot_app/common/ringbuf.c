#include "ringbuf.h"
#include <string.h>

#define GET_MIN(x, y)   ((x) < (y) ? (x) : (y))
#define GET_MAX(x, y)   ((x) > (y) ? (x) : (y))


/*
 * ringbuff structure
*/
typedef struct {
    RINGBUFF_TYPE_E type;   ///< ringbuff type
    UINT32_T in;            ///< position of input
    UINT32_T out;           ///< position of output
    UINT32_T len;           ///< length of buff data
    UINT32_T size;          ///< current used size (用于区分满/空状态，不需要保留字节)
    UINT8_T buff[] __attribute__((aligned(32)));         ///< ring buff
} __RINGBUFF_T;

#define RINGBUFF_SIZE   sizeof(__RINGBUFF_T)


STATIC VOID_T __ringbuff_init(__RINGBUFF_T *ringbuff, UINT32_T len)
{
    ringbuff->in = 0;
    ringbuff->out = 0;
    ringbuff->len = len;
    ringbuff->size = 0;  // 初始化已用大小为 0
}


OPERATE_RET ring_buff_create(VOID_T *buffer, UINT32_T len, RINGBUFF_TYPE_E type, RINGBUFF_T *ringbuff)
{
    __RINGBUFF_T *rbuff = NULL;
    __RINGBUFF_T **out_ring_buff = (__RINGBUFF_T **)ringbuff;

    if(buffer == NULL || len == 0) {
        return OPRT_INVALID_PARM;
    }

    // 检查类型是否有效
    if(type != OVERFLOW_STOP_TYPE && type != OVERFLOW_COVERAGE_TYPE) {
        return OPRT_INVALID_PARM;
    }

    // 使用传入的静态内存缓冲区
    rbuff = (__RINGBUFF_T *)buffer;

    // 清零内存
    memset(rbuff, 0, RINGBUFF_SIZE + len);

    rbuff->type = type;
    __ringbuff_init(rbuff, len);
    *out_ring_buff = rbuff;
    // printf("ring buffer created, addr:%p, len:%d, type:%d\n", rbuff, len, type);
    return OPRT_OK;
}


OPERATE_RET ring_buff_free(RINGBUFF_T ringbuff)
{
    __RINGBUFF_T *rbuff = (__RINGBUFF_T *)ringbuff;

    if (rbuff == NULL) {
        return OPRT_INVALID_PARM;
    }

    return OPRT_OK;
}

OPERATE_RET ring_buff_reset(RINGBUFF_T ringbuff)
{
    __RINGBUFF_T *rbuff = (__RINGBUFF_T *)ringbuff;

    if (rbuff == NULL) {
        return OPRT_INVALID_PARM;
    }
    __ringbuff_init(rbuff, rbuff->len);

    return OPRT_OK;
}

UINT32_T ring_buff_free_size_get(RINGBUFF_T ringbuff)
{
    __RINGBUFF_T *rbuff = (__RINGBUFF_T *)ringbuff;

    if(rbuff == NULL) {
        return 0;
    }

    // 使用 size 字段直接计算空闲空间，不需要保留字节
    return rbuff->len - rbuff->size;
}

UINT32_T ring_buff_used_size_get(RINGBUFF_T ringbuff)
{
    __RINGBUFF_T *rbuff = (__RINGBUFF_T *)ringbuff;

    if(rbuff == NULL) {
        return 0;
    }

    // 直接返回 size 字段
    return rbuff->size;
}

UINT32_T ring_buff_write(RINGBUFF_T ringbuff, const VOID_T *data, UINT32_T len)
{
    UINT32_T tmp_len;
    UINT32_T free_len;
    UINT32_T write_len;
    UINT32_T remain_len;
    CONST UINT8_T* pdata = data;
    __RINGBUFF_T *rbuff = (__RINGBUFF_T *)ringbuff;

    if(rbuff == NULL || data == NULL || len == 0) {
        return 0;
    }

    // 检查写入长度是否超过缓冲区总大小
    // 使用 size 字段后，可以使用全部缓冲区空间，不需要保留字节
    if(len > rbuff->len) {
        // 如果写入数据大于缓冲区，只保留最后 len 字节的数据
        pdata += (len - rbuff->len);
        len = rbuff->len;
    }

    free_len = ring_buff_free_size_get(rbuff);
    write_len = len;

    // 根据缓冲区类型处理溢出情况
    if(rbuff->type == OVERFLOW_STOP_TYPE) {
        // 停止模式：只写入空闲空间允许的数据量
        write_len = GET_MIN(free_len, len);
        if(write_len == 0) {
            return 0;
        }
    } else if(rbuff->type == OVERFLOW_COVERAGE_TYPE) {
        // 覆盖模式：如果空间不足，需要移动读指针
        if(len > free_len) {
            // 计算需要覆盖的数据量
            UINT32_T overflow_len = len - free_len;
            // 移动读指针，跳过被覆盖的数据
            rbuff->out = (rbuff->out + overflow_len) % rbuff->len;
            // 更新 size：减去被覆盖的数据量
            rbuff->size -= overflow_len;
        }
        // 覆盖模式下，总是写入全部数据
        write_len = len;
    }

    // 写入数据到缓冲区
    // 第一部分：从 in 位置到缓冲区末尾（或到需要环绕的位置）
    tmp_len = GET_MIN(rbuff->len - rbuff->in, write_len);
    memcpy(&rbuff->buff[rbuff->in], pdata, tmp_len);
    rbuff->in = (rbuff->in + tmp_len) % rbuff->len;
    remain_len = write_len - tmp_len;

    // 第二部分：写入剩余数据到缓冲区开头（环绕）
    if (remain_len > 0) {
        memcpy(rbuff->buff, &pdata[tmp_len], remain_len);
        rbuff->in = remain_len;
    }

    // 更新已用大小
    rbuff->size += write_len;

    return write_len;
}

UINT32_T ring_buff_read(RINGBUFF_T ringbuff, VOID_T *data, UINT32_T len)
{
    UINT32_T tmp_len;
    UINT32_T used_len;
    UINT32_T read_len;
    UINT8_T *pdata = data;
    __RINGBUFF_T *rbuff = (__RINGBUFF_T *)ringbuff;

    if(rbuff == NULL || data == NULL || len == 0) {
        return 0;
    }

    used_len = ring_buff_used_size_get(rbuff);
    read_len = GET_MIN(used_len, len);
    if (read_len == 0) {
        return 0;
    }

    // read data from linear part of buffer
    tmp_len = GET_MIN(rbuff->len - rbuff->out, read_len);
    memcpy(pdata, &rbuff->buff[rbuff->out], tmp_len);
    rbuff->out = (rbuff->out + tmp_len) % rbuff->len;

    // read data from beginning of buffer (overflow part)
    if (read_len > tmp_len) {
        UINT32_T remain_len = read_len - tmp_len;
        memcpy(&pdata[tmp_len], rbuff->buff, remain_len);
        rbuff->out = remain_len;
    }

    // 更新已用大小
    rbuff->size -= read_len;

    return read_len;
}

UINT32_T ring_buff_peek(RINGBUFF_T ringbuff, VOID_T *data, UINT32_T len)
{
    UINT32_T out;
    UINT32_T tmp_len;
    UINT32_T used_len;
    UINT8_T *pdata = data;
    __RINGBUFF_T *rbuff = (__RINGBUFF_T *)ringbuff;

    if(rbuff == NULL || data == NULL || len == 0) {
        return 0;
    }

    out = rbuff->out;
    used_len = ring_buff_used_size_get(rbuff);

    len = GET_MIN(len, used_len);
    if (len == 0) {
        return 0;
    }

    tmp_len = GET_MIN(rbuff->len - out, len);
    memcpy(pdata, &rbuff->buff[out], tmp_len);
    len -= tmp_len;

    if (len > 0) {
        memcpy(&pdata[tmp_len], rbuff->buff, len);
    }

    return tmp_len + len;
}

UINT8_T *ring_buff_get_start_addr(RINGBUFF_T ringbuff)
{
    __RINGBUFF_T *rbuff = (__RINGBUFF_T *)ringbuff;
    return &rbuff->buff[0];
}

UINT32_T ring_buff_peek_rp(RINGBUFF_T ringbuff, UINT8_T **frame_addr, UINT32_T len)
{
    UINT32_T tmp_len;
    UINT32_T used_len;
    UINT32_T read_len;
    __RINGBUFF_T *rbuff = (__RINGBUFF_T *)ringbuff;

    // NOTE: This API returns only the first contiguous segment.
    // If the requested range wraps, caller must handle the wrap separately.
    // 使用时候保证请求的 len 不会跨越环形缓冲区的边界，否则需要调用两次来处理环绕的情况。
    if(rbuff == NULL || len == 0) {
        return 0;
    }

    used_len = ring_buff_used_size_get(rbuff);
    read_len = GET_MIN(used_len, len);
    if (read_len == 0) {
        return 0;
    }

    // read data from linear part of buffer
    tmp_len = GET_MIN(rbuff->len - rbuff->out, read_len);
    *frame_addr = &rbuff->buff[rbuff->out];
    rbuff->out = (rbuff->out + tmp_len) % rbuff->len;

    // read data from beginning of buffer (overflow part)
    if (read_len > tmp_len) {
        UINT32_T remain_len = read_len - tmp_len;
        rbuff->out = remain_len;
    }

    // 更新已用大小
    rbuff->size -= read_len;

    return read_len;
}
