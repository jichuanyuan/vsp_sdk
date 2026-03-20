#ifndef __RINGBUF_H__
#define __RINGBUF_H__


#ifdef __cplusplus
    extern "C" {
#endif
#include <stdint.h>

#define UINT32_T uint32_t
#define OPERATE_RET int32_t
#define VOID_T void
#define CONST const
#define UINT8_T uint8_t
#define STATIC static

#define OPRT_OK 0
#define OPRT_NOT_SUPPORTED -1
#define OPRT_INVALID_PARM -2
#define OPRT_MALLOC_FAILED -3
#define OPRT_COM_ERROR -4
#define OPRT_TIME_OUT -5


typedef void* RINGBUFF_T;


typedef enum {
    OVERFLOW_STOP_TYPE = 0, ///< unread buff area will not be overwritten when writing overflow
    OVERFLOW_COVERAGE_TYPE, ///< unread buff area will be overwritten when writing overflow
}RINGBUFF_TYPE_E;

/**
 * @brief Calculate the required buffer size for ringbuffer
 *
 * @param[in]   data_len: desired data buffer length
 * @return  total buffer size needed (including header)
 *
 * Usage example:
 *   #define MY_RINGBUF_DATA_SIZE 1024
 *   static uint8_t my_ringbuf_mem[RING_BUFF_CALC_SIZE(MY_RINGBUF_DATA_SIZE)];
 *   RINGBUFF_T my_ringbuf;
 *   ring_buff_create(my_ringbuf_mem, MY_RINGBUF_DATA_SIZE, OVERFLOW_STOP_TYPE, &my_ringbuf);
 */
#define RING_BUFF_CALC_SIZE(data_len)  (sizeof(RINGBUFF_TYPE_E) + sizeof(UINT32_T) * 4 + (data_len) + 32)

/**
 * @brief ringbuff create with static memory
 *
 * @param[in]   buffer:   static memory buffer (must be at least sizeof(__RINGBUFF_T) + len bytes)
 * @param[in]   len:      ringbuff length (data buffer size)
 * @param[in]   type:     ringbuff type
 * @param[out]  ringbuff: ringbuff handle
 * @return  OPRT_OK on success, error code otherwise
 */
OPERATE_RET ring_buff_create(VOID_T *buffer, UINT32_T len, RINGBUFF_TYPE_E type, RINGBUFF_T *ringbuff);

/**
 * @brief ringbuff free (cleanup, but does not free memory)
 * Note: This function only resets the ringbuff handle.
 *       The memory buffer is managed by the caller.
 *
 * @param[in]   ringbuff: ringbuff handle
 * @return  OPRT_OK on success, error code otherwise
 */
OPERATE_RET ring_buff_free(RINGBUFF_T ringbuff);

/**
 * @brief ringbuff reset
 * this API not free buff
 *
 * @param[in]   ringbuff: ringbuff handle
 * @return  none
 */
OPERATE_RET ring_buff_reset(RINGBUFF_T ringbuff);

/**
 * @brief ringbuff free size get
 *
 * @param[in]   ringbuff: ringbuff handle
 * @return  size of ringbuff not used
 */
UINT32_T ring_buff_free_size_get(RINGBUFF_T ringbuff);

/**
 * @brief ringbuff used size get
 *
 * @param[in]   ringbuff: ringbuff handle
 * @return  size of ringbuff used
 */
UINT32_T ring_buff_used_size_get(RINGBUFF_T ringbuff);

/**
 * @brief ringbuff data read
 *
 * @param[in]   ringbuff: ringbuff handle
 * @param[in]   data:     point to the data read cache
 * @param[in]   len:      read len
 * @return  length of the data read
 */
UINT32_T ring_buff_read(RINGBUFF_T ringbuff, VOID_T *data, UINT32_T len);

/**
 * @brief ringbuff data peek
 * this API read data but not output position
 *
 * @param[in]   ringbuff: ringbuff handle
 * @param[in]   data:     point to the data read cache
 * @param[in]   len:      read len
 * @return  length of the data read
 */
UINT32_T ring_buff_peek(RINGBUFF_T ringbuff, VOID_T *data, UINT32_T len);

/**
 * @brief ringbuff data write
 *
 * @param[in]   ringbuff: ringbuff handle
 * @param[in]   data:     point to the data to be write
 * @param[in]   len:      write len
 * @return  length of the data write
 */
UINT32_T ring_buff_write(RINGBUFF_T ringbuff, CONST VOID_T *data, UINT32_T len);

/**
 * @brief ringbuff peek data with read pointer move
 *
 * @param[in]   ringbuff: ringbuff handle
 * @param[out]  frame_addr: point to the data in ringbuff, this API will move read pointer
 * @param[in]   len:      peek len
 * @return  length of the data peeked
 */
UINT32_T ring_buff_peek_rp(RINGBUFF_T ringbuff, UINT8_T **frame_addr, UINT32_T len);

/**
 * @brief get ringbuff data start address
 *
 * @param[in]   ringbuff: ringbuff handle
 * @return  data start address of the ringbuff
 */
UINT8_T *ring_buff_get_start_addr(RINGBUFF_T ringbuff);

#ifdef __cplusplus
}
#endif

#endif

