/* Voice Signal Preprocess
 * Copyright (C) 2001-2019 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * uart_message_v2.c: MCU uart communication protocol
 *
 */

#include <string.h>
#include <common.h>
#include <errno.h>
#include <misc_regs.h>

#include <driver/uart.h>
#include <driver/delay.h>
#include "uart_message_v2.h"
#include "vsp_queue.h"

#define LOG_TAG "[MSG2.0]"

#define BSWAP_32(x) \
    (uint32_t)((((uint32_t)(x) & 0xff000000) >> 24) | \
              (((uint32_t)(x) & 0x00ff0000) >> 8) | \
              (((uint32_t)(x) & 0x0000ff00) << 8) | \
              (((uint32_t)(x) & 0x000000ff) << 24) \
             )

#define BSWAP_16(x) \
    ((short)( \
        (((short)(x) & (short)0x00ffU) << 8 ) | \
        (((short)(x) & (short)0xff00U) >> 8 ) ))

#define UART_RECV_QUENE_LEN 8
#define UART_SEND_QUENE_LEN 8

//=================================================================================================
static int _UartMessageAsyncFindMagicCallback(int port, void* priv);
static int _UartMessageAsyncRecvHeadDoneCallback(int port, void* priv);
static int _UartMessageAsyncSendDoneCallback(int port, void *priv);

static unsigned int s_magic = MSG_HOST_MAGIC;
static unsigned int s_baudrate;
static unsigned char s_send_sequence;
static unsigned char s_recv_sequence;
static unsigned int s_port;
static unsigned int s_send_ing;
static int s_init_flag = 0;

static unsigned char s_uart_recv_pack_queue_buffer[UART_RECV_QUENE_LEN * sizeof(MSG_PACK)] = {0};
VSP_QUEUE s_uart_recv_pack_queue;

static MSG_PACK s_cur_recv_pack;

static UART_MSG_REGIST s_uart_msg_regist_array[32];

static int _CheckCrc(unsigned char *data, int len, unsigned int crc_stand)
{
    return crc_stand == crc32(0, data, len);
}

int UartMessageAsyncRegist(UART_MSG_REGIST *uart_msg_regist)
{
    if (uart_msg_regist->msg_buffer == NULL) return -2;

    for (int i = 0; i < sizeof(s_uart_msg_regist_array) / sizeof(UART_MSG_REGIST); i++) {
        if (uart_msg_regist->msg_id == s_uart_msg_regist_array[i].msg_id) {
            s_uart_msg_regist_array[i].msg_id = 0;
            s_uart_msg_regist_array[i].msg_buffer = NULL;
            s_uart_msg_regist_array[i].msg_buffer_length = 0;
            s_uart_msg_regist_array[i].msg_buffer_offset = 0;
            s_uart_msg_regist_array[i].priv = NULL;
            s_uart_msg_regist_array[i].msg_pack_callback = NULL;
        }
    }

    for (int i = 0; i < sizeof(s_uart_msg_regist_array) / sizeof(UART_MSG_REGIST); i++) {
        if (s_uart_msg_regist_array[i].msg_id == 0) {
            s_uart_msg_regist_array[i].msg_id = uart_msg_regist->msg_id;
            s_uart_msg_regist_array[i].msg_buffer           = uart_msg_regist->msg_buffer;
            s_uart_msg_regist_array[i].msg_buffer_length    = uart_msg_regist->msg_buffer_length;
            s_uart_msg_regist_array[i].msg_buffer_offset    = uart_msg_regist->msg_buffer_offset;
            s_uart_msg_regist_array[i].priv                 = uart_msg_regist->priv;
            s_uart_msg_regist_array[i].msg_pack_callback   = uart_msg_regist->msg_pack_callback;
            return 0;
        }
    }
    return -1;
}

int UartMessageAsyncLogout(UART_MSG_REGIST *uart_msg_regist)
{
    for (int i = 0; i < sizeof(s_uart_msg_regist_array) / sizeof(UART_MSG_REGIST); i++) {
        if (uart_msg_regist->msg_id == s_uart_msg_regist_array[i].msg_id) {
            uart_msg_regist->msg_buffer         = s_uart_msg_regist_array[i].msg_buffer;
            uart_msg_regist->msg_buffer_length  = s_uart_msg_regist_array[i].msg_buffer_length;
            uart_msg_regist->msg_buffer_offset  = s_uart_msg_regist_array[i].msg_buffer_offset;
            uart_msg_regist->priv               = s_uart_msg_regist_array[i].priv;
            uart_msg_regist->msg_pack_callback = s_uart_msg_regist_array[i].msg_pack_callback;

            s_uart_msg_regist_array[i].msg_id = 0;
            s_uart_msg_regist_array[i].msg_buffer = NULL;
            s_uart_msg_regist_array[i].msg_buffer_length = 0;
            s_uart_msg_regist_array[i].msg_buffer_offset = 0;
            s_uart_msg_regist_array[i].priv = NULL;
            s_uart_msg_regist_array[i].msg_pack_callback = NULL;
            return 0;
        }
    }

    return -1;
}

int UartMessageAsyncTick(void)
{
    MSG_PACK uart_pack;
    if (VspQueueGet(&s_uart_recv_pack_queue, (unsigned char *)&uart_pack) == 0) return -1; //没有待处理的pack

    for (int i = 0; i < sizeof(s_uart_msg_regist_array) / sizeof(UART_MSG_REGIST); i++) {
        if (s_uart_msg_regist_array[i].msg_id == uart_pack.msg_header.cmd) {
            return s_uart_msg_regist_array[i].msg_pack_callback(&uart_pack, s_uart_msg_regist_array[i].priv);
        }
    }

    return -2; //没有注册回调
}

static unsigned char s_uart_common_recv_buff[256];
static unsigned int s_uart_common_recv_buff_offset = 0;
static unsigned int s_uart_common_recv_buff_length = sizeof(s_uart_common_recv_buff);

static int _UartMessagePrepareRecv(MSG_PACK* pack)
{
    if (pack->msg_header.length == 0) return -1;

    for (int i = 0; i < sizeof(s_uart_msg_regist_array) / sizeof(UART_MSG_REGIST); i++) {
        if (s_uart_msg_regist_array[i].msg_id == pack->msg_header.cmd) {
            if (pack->msg_header.length > s_uart_msg_regist_array[i].msg_buffer_length) break;

            if (s_uart_msg_regist_array[i].msg_buffer_offset + pack->msg_header.length > s_uart_msg_regist_array[i].msg_buffer_length) {
                s_uart_msg_regist_array[i].msg_buffer_offset = 0;
            }

            if (s_uart_msg_regist_array[i].msg_buffer == NULL) break;
            pack->body_addr = s_uart_msg_regist_array[i].msg_buffer + s_uart_msg_regist_array[i].msg_buffer_offset;
            s_uart_msg_regist_array[i].msg_buffer_offset += pack->msg_header.length;
            pack->len = pack->msg_header.length;
            return 0;
        }
    }

    if (pack->msg_header.length > s_uart_common_recv_buff_length) {
        pack->body_addr = NULL;
        pack->len = 0;
//        printf(LOG_TAG"recv length err!\n");
        return -2;
    }

    if (s_uart_common_recv_buff_offset + pack->msg_header.length > s_uart_common_recv_buff_length) {
        s_uart_common_recv_buff_offset = 0;
    }
    pack->body_addr = s_uart_common_recv_buff + s_uart_common_recv_buff_offset;
    s_uart_common_recv_buff_offset += pack->msg_header.length - 1;
    pack->len = pack->msg_header.length;

    return 0;
}

static int _UartMessageAsyncFindMagicCallback(int port, void* priv)
{
    if (s_init_flag == 0) return -1;

    static unsigned int magic = 0;
    memset(((unsigned char *)&s_cur_recv_pack) + 4, 0, sizeof(s_cur_recv_pack) - 4);

    unsigned int tmp = *(unsigned char *)&(s_cur_recv_pack.msg_header.magic);
    magic = (magic >> 8) | (tmp << 24);
    if (magic == s_magic) {
        s_cur_recv_pack.msg_header.magic = magic;
        UartAsyncRecvBuffer(s_port, ((unsigned char*)(&(s_cur_recv_pack.msg_header))) + 4, sizeof(MESSAGE_HEADER) - 4,
                            (UART_RECV_DONE_CALLBACK)_UartMessageAsyncRecvHeadDoneCallback, priv);
    } else {
        s_cur_recv_pack.msg_header.magic = BSWAP_32(magic);
        UartAsyncRecvBuffer(s_port, (unsigned char *)&(s_cur_recv_pack.msg_header.magic), 1,
                            (UART_RECV_DONE_CALLBACK)_UartMessageAsyncFindMagicCallback, priv);
    }

    return 0;
}

static int _UartMessageAsyncRecvDoneCallback(int port, void* priv)
{
    if ((s_cur_recv_pack.msg_header.flags == 0) || \
        _CheckCrc(s_cur_recv_pack.body_addr, s_cur_recv_pack.len - 4, \
                  *(unsigned char *)(s_cur_recv_pack.body_addr + s_cur_recv_pack.len - 4))) {
        VspQueuePut(&s_uart_recv_pack_queue, (unsigned char *)&s_cur_recv_pack);
    } else {;
//        printf(LOG_TAG"!!!recv body_crc32 err.");
    }
    memset(&s_cur_recv_pack, 0, sizeof(s_cur_recv_pack));

    UartAsyncRecvBuffer(s_port, (unsigned char *)&(s_cur_recv_pack.msg_header.magic),
                        1, (UART_RECV_DONE_CALLBACK)_UartMessageAsyncFindMagicCallback, priv);
    return 0;
}

static int _UartMessageAsyncRecvHeadDoneCallback(int port, void* priv)
{
    if ((!((s_cur_recv_pack.msg_header.cmd & 0xff00) == 0x200)) && (s_cur_recv_pack.msg_header.seq != ((s_recv_sequence + 1) % 256))) {
//        printf(LOG_TAG"!!! seq distance: %d\n", s_cur_recv_pack.msg_header.seq - s_recv_sequence);
    }
    s_recv_sequence = s_cur_recv_pack.msg_header.seq;

    if (_CheckCrc((unsigned char *)&(s_cur_recv_pack.msg_header), 10, s_cur_recv_pack.msg_header.crc32) \
        && s_cur_recv_pack.msg_header.length > 0 && _UartMessagePrepareRecv(&s_cur_recv_pack) == 0) {
        UartAsyncRecvBuffer(s_port, s_cur_recv_pack.body_addr, s_cur_recv_pack.len,
                            (UART_RECV_DONE_CALLBACK)_UartMessageAsyncRecvDoneCallback, priv);
    } else {
        VspQueuePut(&s_uart_recv_pack_queue, (unsigned char *)&s_cur_recv_pack);
        memset(&s_cur_recv_pack, 0, sizeof(s_cur_recv_pack));
        UartAsyncRecvBuffer(s_port, (unsigned char *)&(s_cur_recv_pack.msg_header.magic),
                        1, (UART_RECV_DONE_CALLBACK)_UartMessageAsyncFindMagicCallback, priv);
    }
    return 0;
}


static unsigned char s_uart_send_pack_queue_buffer[UART_SEND_QUENE_LEN * sizeof(MSG_PACK)] = {0};
VSP_QUEUE s_uart_send_pack_queue;

static MSG_PACK s_cur_send_pack;

static unsigned char s_uart_common_send_buff[256];
static unsigned int s_uart_common_send_buff_offset = 0;
static unsigned int s_uart_common_send_buff_length = sizeof(s_uart_common_send_buff);
static unsigned int s_uart_common_send_buff_hold[2] = {sizeof(s_uart_common_send_buff), sizeof(s_uart_common_send_buff)};

static int _UartMessageAsyncSendCheck(void)
{
    if (VspQueueIsEmpty(&s_uart_send_pack_queue)) {
        s_send_ing = 0;
        return -1;
    }
    s_send_ing = 1;

    VspQueueGet(&s_uart_send_pack_queue, (unsigned char *)&s_cur_send_pack);

    // 发送头
    UartAsyncSendBuffer(s_port, (unsigned char *)&s_cur_send_pack.msg_header, sizeof(MESSAGE_HEADER),
                        (UART_SEND_DONE_CALLBACK) _UartMessageAsyncSendDoneCallback,
                        &s_cur_send_pack);

    return 0;
}

static int  _UartMessageAsyncSendDoneCallback(int port, void *priv)
{
    static unsigned int send_body_len = 0;

    if (s_cur_send_pack.len) { // 如果有body,发送body
        send_body_len = s_cur_send_pack.len;

        UartAsyncSendBuffer(s_port, s_cur_send_pack.body_addr, s_cur_send_pack.len,
                            (UART_SEND_DONE_CALLBACK) _UartMessageAsyncSendDoneCallback,
                            &s_cur_send_pack);
        s_cur_send_pack.len = 0;
        return 0;
    } else if ((s_cur_send_pack.body_addr >= s_uart_common_send_buff) && (s_cur_send_pack.body_addr < (s_uart_common_send_buff + s_uart_common_send_buff_length))) {
        s_uart_common_send_buff_hold[0] += send_body_len; //如果发送的body是存在内部buff中的，清除占用
        send_body_len = 0;
    }

    _UartMessageAsyncSendCheck();
    return 0;
}

int UartMessageAsyncSend(MSG_PACK *pack)
{
    if (s_init_flag == 0) return -1;

    if (pack->len && pack->body_addr == NULL) return -2;

    if (VspQueueIsFull(&s_uart_send_pack_queue)) return -3;

    // 小数据
    if ((pack->len != 0) && (pack->len <= 32) \
        && (((((s_uart_common_send_buff_offset + pack->len) > s_uart_common_send_buff_length) ? \
            pack->len : (s_uart_common_send_buff_offset + pack->len)) - 1 \
            ) < (s_uart_common_send_buff_hold[0] % s_uart_common_send_buff_length) \
           )) { //common buffer未占用的空间足够

        if ((s_uart_common_send_buff_offset + pack->len) > s_uart_common_send_buff_length)
            s_uart_common_send_buff_offset = 0;

        for (int i = 0; i < pack->len; i++)
            s_uart_common_send_buff[s_uart_common_send_buff_offset + i] = pack->body_addr[i];

        pack->body_addr = s_uart_common_send_buff + s_uart_common_send_buff_offset;
        s_uart_common_send_buff_offset += pack->len;
        s_uart_common_send_buff_hold[1] = s_uart_common_send_buff_offset;
    } // 将body中的小数据暂存到内部buff

    pack->msg_header.length = pack->len;

    if (pack->msg_header.magic == 0) pack->msg_header.magic = s_magic;

    if (!((pack->msg_header.cmd & 0xff00) == 0x200)) pack->msg_header.seq = s_send_sequence++ % 256;

    pack->msg_header.crc32 = crc32(0, (unsigned char *)(&(pack->msg_header)), 10);

    VspQueuePut(&s_uart_send_pack_queue, (unsigned char *)pack);
    if (!s_send_ing) _UartMessageAsyncSendCheck();

    return 0;
}

int UartMessageAsyncInit(UART_MSG_INIT_CONFIG *config)
{
    if (config == NULL) return -1;

    if (s_init_flag && (config->reinit_flag == 0)) return -2; // 重新初始化需要特殊标注

    s_magic = config->magic;
    s_port = config->port;
    s_baudrate = config->baudrate;

    if (UartInit(s_port, s_baudrate)) return -2;

    VspQueueInit(&s_uart_recv_pack_queue, s_uart_recv_pack_queue_buffer, UART_RECV_QUENE_LEN * sizeof(MSG_PACK), sizeof(MSG_PACK));
    UartAsyncRecvBuffer(s_port, (unsigned char *)&(s_cur_recv_pack.msg_header.magic),
                        1, (UART_RECV_DONE_CALLBACK)_UartMessageAsyncFindMagicCallback, NULL);

    VspQueueInit(&s_uart_send_pack_queue, s_uart_send_pack_queue_buffer, UART_RECV_QUENE_LEN * sizeof(MSG_PACK), sizeof(MSG_PACK));

    s_init_flag = 1;

    return 0;
}

int UartMessageAsyncDone(void)
{
    s_init_flag = 0;

    memset(&s_uart_msg_regist_array, 0, sizeof(s_uart_msg_regist_array));
    memset(&s_uart_recv_pack_queue, 0, sizeof(s_uart_recv_pack_queue));
    memset(&s_uart_send_pack_queue, 0, sizeof(s_uart_send_pack_queue));
    return 0;
}


