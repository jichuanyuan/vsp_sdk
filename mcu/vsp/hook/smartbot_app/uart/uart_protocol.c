#include <stdio.h>
#include <string.h>
#include <driver/uart.h>

#include "../../common/vsp_queue.h"
#include "smartbot_uart.h"
#include "uart_protocol.h"

#define LOG_TAG "[SmartBot]"

#define DEBUG 0
#if DEBUG
    #define debug_uart_print(fmt, args...) printf(fmt, ## args)
#else
    #define debug_uart_print(fmt, args...)
#endif

typedef enum {
    RX_RECV_IDLE,
    RX_FIND_FIRST_HEAD,
    RX_FIND_SECOND_HEAD,
    RX_RECV_HEAD,
    RX_RECV_DATA,
    RX_RECV_CHECKSUM,
} UART_RX_STATUS;

typedef enum {
    TX_SEND_IDIE,
    TX_SEND_PROTOCOL_HEAD,
    TX_SEND_DATA,
    TX_SEND_CHECKSUM,
} UART_TX_STATUS;

// 循环缓冲区结构体
typedef struct {
    uint8_t *buffer;                        // 缓冲区数据
    int32_t  size;                          // 缓冲区总大小
    int32_t  head;                          // 读指针
    int32_t  tail;                          // 写指针
    int32_t  count;                         // 当前存储的数据量
} CIRCULAR_BUF;

typedef struct {
    uint8_t         update_flag;            // rx dma buf 更新标志位
    uint8_t         port;                   // 使用的串口，同时仅支持一个串口
    uint32_t        baudrate;               // 串口的波特率
    int8_t          rx_flag;                // 控制上次的接收不会被打断
    int8_t          tx_flag;                // 控制上次的发送不会被打断
    SMARTBOT_FRAME  cur_rx_fame;            // 当前接收帧
    SMARTBOT_FRAME  cur_tx_fame;            // 当前发送帧
    UART_RX_STATUS  rx_status;              // 记录当前接收状态
    UART_TX_STATUS  tx_status;              // 记录当前发送状态
    CIRCULAR_BUF    uart_rx_process_buf;    // 存储接收处理缓存buf
    VSP_QUEUE       uart_rx_queue;          // 存储接收帧的队列
    // uint8_t        *uart_rx_queue_buf;      // 存储接收帧的队列的buf
    VSP_QUEUE       uart_tx_queue;          // 存储发送帧的队列
    uint8_t        *uart_tx_queue_buf;      // 存储发送帧的队列的buf
} SMARTBOT_UART_HANDLE;

static SMARTBOT_UART_HANDLE g_smartbot_uart_hande = {0};

static unsigned char g_uart_rx_process_buf[PCM_UART_RX_PROCESS_BUF_SIZE] = {0};
static unsigned char g_uart_tx_queue_buf[UART_TX_QUEUE_NUM * sizeof(SMARTBOT_FRAME)] = {0};

static volatile int32_t g_w_uart_rx_process_buf_offset = 0;
static volatile int32_t g_r_uart_rx_process_buf_offset = 0;
//=============================================================================

static uint8_t _get_send_checksum(SMARTBOT_FRAME *smartbot_frame)
{
    uint8_t check_sum = 0;
    uint8_t *frame_data = (uint8_t *)smartbot_frame;

    for (int32_t i = 0; i < PROTOCOL_HEAD_LEN; i++) {
        check_sum += frame_data[i];
    }

    uint16_t data_len = (((smartbot_frame->data_len >> 8) & 0xFF) | ((smartbot_frame->data_len & 0xFF) << 8));

    for (int32_t i = 0; i < data_len; i++) {
        check_sum += smartbot_frame->data[i];
    }

    return check_sum % 256;
}

static uint8_t _get_recv_checksum(uint8_t *head, uint16_t head_len, uint8_t *data, uint16_t len)
{
    uint8_t sum = 0;
    for (uint16_t i = 0; i < head_len; i++) {
        sum += head[i];
    }
    for (uint16_t i = 0; i < len; i++) {
        sum += data[i];
    }
    return sum % 256;
}

static uint8_t p_send[256] __attribute__((aligned(32))) = {0};
int uart_send_done_callback(int port, void *priv)
{
    g_smartbot_uart_hande.tx_flag = 0;
    // printf("sdone\n");
    return 0;
}

int32_t uart_protocol_send_check(void)
{
    VSP_QUEUE *tx_queue = &g_smartbot_uart_hande.uart_tx_queue;

    if (VspQueueIsEmpty(tx_queue) == 1 || g_smartbot_uart_hande.tx_flag == 1) {
        return -1;
    }

    VspQueueGet(tx_queue, (unsigned char *)&g_smartbot_uart_hande.cur_tx_fame);
    g_smartbot_uart_hande.tx_flag   = 1;
    g_smartbot_uart_hande.tx_status = TX_SEND_PROTOCOL_HEAD;

    uint16_t data_len = (((g_smartbot_uart_hande.cur_tx_fame.data_len >> 8) & 0xFF) | ((g_smartbot_uart_hande.cur_tx_fame.data_len & 0xFF) << 8));
    memcpy(p_send, &g_smartbot_uart_hande.cur_tx_fame.head[0], PROTOCOL_HEAD_LEN);
    memcpy(p_send + PROTOCOL_HEAD_LEN, g_smartbot_uart_hande.cur_tx_fame.data, data_len);
    // printf("%x %x %x %x %x %x\n", p_send[PROTOCOL_HEAD_LEN+0], p_send[PROTOCOL_HEAD_LEN+1], p_send[PROTOCOL_HEAD_LEN+2], p_send[PROTOCOL_HEAD_LEN+3], p_send[PROTOCOL_HEAD_LEN+4], p_send[PROTOCOL_HEAD_LEN+5]);
    memcpy(p_send + PROTOCOL_HEAD_LEN + data_len, &g_smartbot_uart_hande.cur_tx_fame.checksum, 1);
    int ret = UartAsyncSendBuffer(g_smartbot_uart_hande.port, p_send, data_len + PROTOCOL_HEAD_LEN + 1, uart_send_done_callback, NULL);
    if (ret != 0) {
        printf("send err\n");
    }
    return 0;
}

int32_t print_uart_rx_process_buf_info(void)
{
    printf("r_offset:%d, w_offset:%d\n", g_r_uart_rx_process_buf_offset, g_w_uart_rx_process_buf_offset);
    return 0;
}

int32_t print_uart_rx_process_buf_max_value(void)
{
    static int32_t max_value = 0;
    int32_t used_size = g_w_uart_rx_process_buf_offset - g_r_uart_rx_process_buf_offset;
    if (used_size > max_value) {
        max_value = used_size;
        printf("# MAX RX:%d\n", max_value);
    }
    return max_value;
}

void uart_protocol_recv_reset(void)
{
    g_w_uart_rx_process_buf_offset  = UartAsyncRecvBufferUnlimitedGetLen(g_smartbot_uart_hande.port);
    g_r_uart_rx_process_buf_offset  = g_w_uart_rx_process_buf_offset;
    g_smartbot_uart_hande.rx_status = RX_RECV_IDLE;
}

int32_t check_uart_rx_process_buf_is_full(FORMAT_TYPE format_type)
{
    int32_t used_buf_size = g_w_uart_rx_process_buf_offset - g_r_uart_rx_process_buf_offset;

    switch (format_type) {
        case FORMAT_OPUS: {
            return used_buf_size > 2 * OPUS_MAX_FRAME_LENGTH;
        }
        case FORMAT_PCM: {
            return used_buf_size > ((PCM_UART_RX_QUEUE_NUM - 2) * PCM_MAX_FRAME_LENGTH);
        }
        case FORMAT_MP3: {
            return used_buf_size > 4 * MP3_MAX_FRAME_LENGTH;
        }
        default:
            printf("error, check uart rx buf full\n");
            return -1;
    }
    return -1;
}

int32_t check_uart_rx_process_buf_is_empty(FORMAT_TYPE format_type)
{
    int32_t used_buf_size = g_w_uart_rx_process_buf_offset - g_r_uart_rx_process_buf_offset;

    switch (format_type) {
        case FORMAT_OPUS: {
            return used_buf_size <= 1 * OPUS_MAX_FRAME_LENGTH;
        }
        case FORMAT_PCM: {
            return used_buf_size <= 1 * PCM_MAX_FRAME_LENGTH;
        }
        case FORMAT_MP3: {
            return used_buf_size <= 1 * MP3_MAX_FRAME_LENGTH;
        }
        default:
            printf("error, check uart rx buf empty\n");
            return -1;
    }
    return -1;
}

static int uart_recv_unlimited_cbk(int port, void *priv, void *buffer, int len)
{
    return 0;
}

int32_t dma_ring_buff_read(CIRCULAR_BUF *circular_buf, int32_t r_offset, uint8_t *data, int32_t data_len)
{
    if (r_offset + data_len <= circular_buf->size) {
        memcpy(data, circular_buf->buffer + r_offset, data_len);
    } else {
        int32_t first_part = circular_buf->size - r_offset;
        memcpy(data, circular_buf->buffer + r_offset, first_part);
        memcpy(data + first_part, circular_buf->buffer, data_len - first_part);
    }

    return 0;
}

//=============================================================================
int32_t uart_protocol_update_recv_buf_offset(void)
{
    if (g_smartbot_uart_hande.update_flag == 0) return 0;
    uint32_t cur_write_index = UartAsyncRecvBufferUnlimitedGetLen(g_smartbot_uart_hande.port);
    uint32_t buf_size        = g_smartbot_uart_hande.uart_rx_process_buf.size;
    uint32_t recv_len        = 0;
    uint32_t gap             = ((cur_write_index + buf_size) - g_w_uart_rx_process_buf_offset%buf_size)%buf_size;

    g_w_uart_rx_process_buf_offset += gap;
    recv_len = g_w_uart_rx_process_buf_offset - g_r_uart_rx_process_buf_offset;
    if (recv_len > g_smartbot_uart_hande.uart_rx_process_buf.size) {
        printf("error, dma buf overwritten. w:%d, r:%d\n", g_w_uart_rx_process_buf_offset, g_r_uart_rx_process_buf_offset);
    } else if (recv_len < 0) {
        printf("error, dma buf read data is too long. w:%d, r:%d\n", g_w_uart_rx_process_buf_offset, g_r_uart_rx_process_buf_offset);
    }

    return 0;
}

static uint8_t head_buf[PROTOCOL_HEAD_LEN] __attribute__((aligned(32))) = {0};
int32_t uart_protocol_recv(SMARTBOT_FRAME **smartbot_frame, uint8_t *recv_buf, int32_t recv_buf_len)
{
    // uint8_t *process_buf        = g_smartbot_uart_hande.uart_rx_process_buf.buffer;
    uint32_t buf_size           = g_smartbot_uart_hande.uart_rx_process_buf.size;
    uint32_t recv_len           = g_w_uart_rx_process_buf_offset - g_r_uart_rx_process_buf_offset;
    uint32_t r_offset           = 0;
    uint16_t offset             = 0; // 解析偏移量

    if (recv_len == 0) return -1;

    if (g_smartbot_uart_hande.rx_status == RX_RECV_IDLE) {
        // 未接收到帧头
        while (recv_len - offset > 0) {
            r_offset = g_r_uart_rx_process_buf_offset%buf_size;
            dma_ring_buff_read(&g_smartbot_uart_hande.uart_rx_process_buf, r_offset, &head_buf[HEAD_FIRST_OFFSET], 1);
            g_r_uart_rx_process_buf_offset += 1;
            if (head_buf[HEAD_FIRST_OFFSET] == FRAME_FIRST) {
                g_smartbot_uart_hande.rx_status = RX_FIND_FIRST_HEAD;
                break;
            } else {
                offset+=1;
            }
        }
        if (recv_len - offset <= 0) return -1;
    }

    recv_len = g_w_uart_rx_process_buf_offset - g_r_uart_rx_process_buf_offset;
    if (g_smartbot_uart_hande.rx_status == RX_FIND_FIRST_HEAD) {
        // 查找第二个帧头
        while (recv_len - offset > 0) {
            r_offset = g_r_uart_rx_process_buf_offset%buf_size;
            dma_ring_buff_read(&g_smartbot_uart_hande.uart_rx_process_buf, r_offset, &head_buf[HEAD_SECOND_OFFSET], 1);
            g_r_uart_rx_process_buf_offset += 1;
            if (head_buf[HEAD_SECOND_OFFSET] == FRAME_SECOND) {
                g_smartbot_uart_hande.rx_status = RX_FIND_SECOND_HEAD;
                break;
            } else {
                offset+=1;
                g_smartbot_uart_hande.rx_status = RX_RECV_IDLE;
                // g_r_uart_rx_process_buf_offset -= 1; // 恢复读指针偏移
                // g_r_uart_rx_process_buf_offset += 1; // 偏移一字节，寻找下一个帧头
                return -1;
            }
        }
        if (recv_len - offset <= 0) return -1;
    }

    recv_len = g_w_uart_rx_process_buf_offset - g_r_uart_rx_process_buf_offset;
    if (g_smartbot_uart_hande.rx_status == RX_FIND_SECOND_HEAD) {
        // 接收帧头
        while ((recv_len - offset) >= (PROTOCOL_HEAD_LEN - PROTOCOL_VERSION_OFFSET)) {
            r_offset = g_r_uart_rx_process_buf_offset%buf_size;
            dma_ring_buff_read(&g_smartbot_uart_hande.uart_rx_process_buf, r_offset, &head_buf[PROTOCOL_VERSION_OFFSET], PROTOCOL_HEAD_LEN - PROTOCOL_VERSION_OFFSET);
            g_r_uart_rx_process_buf_offset += PROTOCOL_HEAD_LEN - PROTOCOL_VERSION_OFFSET;
            g_smartbot_uart_hande.rx_status = RX_RECV_HEAD;
            memcpy(g_smartbot_uart_hande.cur_rx_fame.head, head_buf, PROTOCOL_HEAD_LEN);
            uint16_t data_len = (((g_smartbot_uart_hande.cur_rx_fame.data_len >> 8) & 0xFF) | ((g_smartbot_uart_hande.cur_rx_fame.data_len & 0xFF) << 8));
            if (data_len > g_smartbot_uart_hande.uart_rx_process_buf.size || data_len > recv_buf_len) {
                offset += 1;
                g_smartbot_uart_hande.rx_status = RX_RECV_IDLE;
                g_r_uart_rx_process_buf_offset -= PROTOCOL_HEAD_LEN - PROTOCOL_VERSION_OFFSET; // 恢复读指针偏移
                g_r_uart_rx_process_buf_offset += 1; // 偏移一字节，寻找下一个帧头
                printf("error recv len [%d, %d]\n", recv_buf_len, data_len);
                return -1;
            } else {
                break;
            }
        }
        if (recv_len - offset <= 0) return -1;
    }

    recv_len = g_w_uart_rx_process_buf_offset - g_r_uart_rx_process_buf_offset;
    if (g_smartbot_uart_hande.rx_status == RX_RECV_HEAD) {
        // 接收数据
        uint16_t data_len = (((g_smartbot_uart_hande.cur_rx_fame.data_len >> 8) & 0xFF) | ((g_smartbot_uart_hande.cur_rx_fame.data_len & 0xFF) << 8));
        // if (recv_buf_len < data_len) {
        //     g_smartbot_uart_hande.rx_status = RX_RECV_IDLE;
        //     printf("error recv len [%d, %d]\n", recv_buf_len, data_len);
        //     return -1;
        // }
        while (recv_len - offset >= data_len + 1) {
            r_offset = g_r_uart_rx_process_buf_offset%buf_size;
            dma_ring_buff_read(&g_smartbot_uart_hande.uart_rx_process_buf, r_offset, recv_buf, data_len);
            g_r_uart_rx_process_buf_offset += data_len;

            uint8_t checksum = 0;
            r_offset = g_r_uart_rx_process_buf_offset%buf_size;
            dma_ring_buff_read(&g_smartbot_uart_hande.uart_rx_process_buf, r_offset, &checksum, 1);
            g_r_uart_rx_process_buf_offset += 1;

            g_smartbot_uart_hande.cur_rx_fame.checksum = _get_recv_checksum(g_smartbot_uart_hande.cur_rx_fame.head, PROTOCOL_HEAD_LEN, recv_buf, data_len);
            if (checksum == g_smartbot_uart_hande.cur_rx_fame.checksum) {
                g_smartbot_uart_hande.rx_status = RX_RECV_IDLE;
                g_smartbot_uart_hande.cur_rx_fame.data = recv_buf;
                g_smartbot_uart_hande.cur_rx_fame.data_len = data_len;
                *smartbot_frame = &g_smartbot_uart_hande.cur_rx_fame;
                return 0;
            } else {
                g_smartbot_uart_hande.rx_status = RX_RECV_IDLE;
                g_r_uart_rx_process_buf_offset -= (data_len + 1); // 校验出错，恢复读指针偏移
                g_r_uart_rx_process_buf_offset += 1; // 偏移一字节，寻找下一个帧头
                printf("error checksum %#x %#x\n", checksum, g_smartbot_uart_hande.cur_rx_fame.checksum);
                return -1;
            }
            break;
        }
    }

    return -1;
}

int32_t uart_protocol_get_tx_queue_num(void)
{
    return VspQueueGetDataNum(&g_smartbot_uart_hande.uart_tx_queue);
}

// 发送帧
int32_t uart_protocol_send(uint8_t cmd_word, uint16_t data_len, uint8_t* data)
{
    VSP_QUEUE *tx_queue = &g_smartbot_uart_hande.uart_tx_queue;

    if (1 == VspQueueIsFull(tx_queue)) {
        printf("tx queue is full\n");
        return -1;
    }

    if (data_len < 0 || (data_len != 0 && data == NULL)) {
        printf("data set error\n");
        return -1;
    }

    SMARTBOT_FRAME smartbot_frame;
    smartbot_frame.head[0]          = FRAME_FIRST;
    smartbot_frame.head[1]          = FRAME_SECOND;                                                 // 填充头部
    smartbot_frame.protocol_version = MCU_TX_VER;                                                   // 填充协议版本
    smartbot_frame.cmd              = cmd_word;                                                     // 填充命令字
    smartbot_frame.data_len         = ((data_len >> 8) & 0xFF) | ((data_len & 0xFF) << 8);          // 填充数据长度（大端序）
    smartbot_frame.data             = data;                                                         // 填充数据地址
    smartbot_frame.checksum         = _get_send_checksum(&smartbot_frame);                          // 计算校验和

    if (VspQueuePut(tx_queue, (unsigned char *)&smartbot_frame) != 1) {
        printf("failed to push frame to tx queue\n");
        return -1;
    }

    uart_protocol_send_check();

    return 0;
}

int32_t uart_protocol_get_recv_buf_size(void)
{
    return g_smartbot_uart_hande.uart_rx_process_buf.size;
}

int32_t uart_protocol_done(void)
{
    g_smartbot_uart_hande.update_flag = 0;

    while (VspQueueGetDataNum(&g_smartbot_uart_hande.uart_tx_queue) > 0) {
        uart_protocol_send_check();
    }

    if (g_w_uart_rx_process_buf_offset > g_r_uart_rx_process_buf_offset) {
        printf("Warning recv unprocessed data\n");
    }

    g_w_uart_rx_process_buf_offset = 0;
    g_r_uart_rx_process_buf_offset = 0;

    UartDone(g_smartbot_uart_hande.port);

    memset(&g_smartbot_uart_hande.uart_rx_process_buf, 0, sizeof(g_smartbot_uart_hande.uart_rx_process_buf));
    memset(&g_smartbot_uart_hande, 0, sizeof(g_smartbot_uart_hande));

    return 0;
}

int32_t uart_protocol_init(uint8_t port, uint32_t baudrate)
{
    g_smartbot_uart_hande.port                          = port;
    g_smartbot_uart_hande.baudrate                      = baudrate;
    g_smartbot_uart_hande.uart_rx_process_buf.count     = 0;
    g_smartbot_uart_hande.uart_rx_process_buf.size      = PCM_UART_RX_PROCESS_BUF_SIZE;
    g_smartbot_uart_hande.uart_rx_process_buf.buffer    = g_uart_rx_process_buf;
    g_smartbot_uart_hande.uart_tx_queue_buf             = g_uart_tx_queue_buf;

    if (g_smartbot_uart_hande.uart_rx_process_buf.buffer == NULL ||
        g_smartbot_uart_hande.uart_tx_queue_buf == NULL) {
        printf("error, uart malloc fail\n");
        return -1;
    }

    VspQueueInit(&g_smartbot_uart_hande.uart_tx_queue,
                    g_smartbot_uart_hande.uart_tx_queue_buf,
                    sizeof(SMARTBOT_FRAME) * UART_TX_QUEUE_NUM,
                    sizeof(SMARTBOT_FRAME));

    g_smartbot_uart_hande.rx_status = RX_RECV_IDLE;
    g_smartbot_uart_hande.tx_status = TX_SEND_IDIE;

    g_w_uart_rx_process_buf_offset = 0;
    g_r_uart_rx_process_buf_offset = 0;
    UartInit(g_smartbot_uart_hande.port, g_smartbot_uart_hande.baudrate);
    UartAsyncRecvBufferUnlimited(g_smartbot_uart_hande.port,
                                 g_smartbot_uart_hande.uart_rx_process_buf.buffer,
                                 g_smartbot_uart_hande.uart_rx_process_buf.size,
                                 uart_recv_unlimited_cbk, NULL);
    g_smartbot_uart_hande.update_flag = 1;

    return 0;
}

void uart_protocol_frame_printf(SMARTBOT_FRAME *smartbot_frame)
{
    printf("%-12s: %#04x, %#04x\n", "head", smartbot_frame->head[0], smartbot_frame->head[1]);
    printf("%-12s: %#04x\n", "version", smartbot_frame->protocol_version);
    printf("%-12s: %#04x\n", "cmd", smartbot_frame->cmd);
    printf("%-12s: %#04x, %d\n", "data_len", smartbot_frame->data_len, smartbot_frame->data_len);
    // for (int32_t i = 0; i < smartbot_frame->data_len; i++) {
    //     printf("[%d], %c, %#04x\n", i, smartbot_frame->data[i], smartbot_frame->data[i]);
    // }
    // printf("\n");
    printf("%-12s: %#04x\n", "sub_cmd", smartbot_frame->data[0]);
    printf("%-12s: %#04x\n", "check_sum", smartbot_frame->checksum);
}
