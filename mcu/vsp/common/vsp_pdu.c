/* Voice Signal Preprocess
 * Copyright (C) 2001-2022 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_pdu.c: MCU uart ldsp communication protocol driver
 *
 */

#include <string.h>
#include <common.h>
#include <errno.h>
#include <driver/uart.h>
#include <driver/delay.h>

#include "vsp_pdu.h"
#include "vsp_queue.h"

#define LOG_TAG "[LDSP]"
#define UART_RECV_QUENE_LEN     10
#define UART_SEND_QUENE_LEN     10
#define UART_MSG_REGIST_MAXNUM  32

//=================================================================================================

static int _UartLdspAsyncRecvHeaderCallback(int port, void* priv);
static int _UartLdspAsyncSendCheck(uint8_t port);

typedef struct {
    int         init_flag;
    uint32_t    port;
    uint32_t    baudrate;
    uint32_t    send_ing;
    uint8_t     recv_sequence;
    uint8_t     send_sequence;
    LDSP_PACKET cur_recv_packet;
    LDSP_PACKET cur_send_packet;
    uint8_t     uart_send_pack_queue_buffer[UART_SEND_QUENE_LEN * sizeof(LDSP_PACKET)];
    VSP_QUEUE   uart_send_pack_queue;
} LDSP_ASYNC_HANDLE;

typedef struct {
    int         init_flag;
    uint32_t    port;
    uint32_t    baudrate;
    uint8_t     recv_sequence;
    uint8_t     send_sequence;
    LDSP_PACKET cur_send_packet;
    uint8_t     uart_recv_pack_buffer[255];
} LDSP_SYNC_HANDLE;

static LDSP_ASYNC_HANDLE s_ldsp_async_handle[2];
static LDSP_SYNC_HANDLE  s_ldsp_sync_handle[2];
static UART_LDSP_REGIST  s_uart_ldsp_regist_array[UART_MSG_REGIST_MAXNUM];

static VSP_QUEUE s_uart_recv_pack_queue;
static uint8_t   s_uart_recv_pack_queue_buffer[UART_RECV_QUENE_LEN * sizeof(LDSP_PACKET)] = {0};

#ifdef CONFIG_VSP_PDU_RECV_USE_QUEUE_ENABLE
static VSP_QUEUE s_uart_recv_pdu_queue;
static uint8_t   s_uart_recv_pdu_queue_buffer[UART_RECV_QUENE_LEN * 255 * sizeof(uint8_t)] = {0};
static uint8_t temp_buffer[255] = {0};
#endif

//=================================================================================================

static LDSP_ASYNC_HANDLE *_GetLdspAsyncHandle(uint8_t port)
{
    if (port == UART_PORT0)
        return (LDSP_ASYNC_HANDLE *)&s_ldsp_async_handle[0];
    else if (port == UART_PORT1)
        return (LDSP_ASYNC_HANDLE *)&s_ldsp_async_handle[1];
    else
        return NULL;
}

static LDSP_SYNC_HANDLE *_GetLdspSyncHandle(uint8_t port)
{
    if (port == UART_PORT0)
        return (LDSP_SYNC_HANDLE *)&s_ldsp_sync_handle[0];
    else if (port == UART_PORT1)
        return (LDSP_SYNC_HANDLE *)&s_ldsp_sync_handle[1];
    else
        return NULL;
}

int UartLdspAsyncRegist(UART_LDSP_REGIST *uart_ldsp_regist)
{
    if (uart_ldsp_regist->ldsp_recv_done_callback == NULL || uart_ldsp_regist->main_command == 0)
        return -1;

    for (int i = 0; i < sizeof(s_uart_ldsp_regist_array) / sizeof(UART_LDSP_REGIST); i++) {
        if (s_uart_ldsp_regist_array[i].port         == uart_ldsp_regist->port &&
            s_uart_ldsp_regist_array[i].main_command == uart_ldsp_regist->main_command &&
            s_uart_ldsp_regist_array[i].sub_command  == uart_ldsp_regist->sub_command &&
            s_uart_ldsp_regist_array[i].operation    == uart_ldsp_regist->operation) {
            s_uart_ldsp_regist_array[i].port                    = -1;
            s_uart_ldsp_regist_array[i].main_command            = -1;
            s_uart_ldsp_regist_array[i].operation               = -1;
            s_uart_ldsp_regist_array[i].pdu_buffer              = NULL;
            s_uart_ldsp_regist_array[i].pdu_buffer_length       = 0;
            s_uart_ldsp_regist_array[i].priv                    = NULL;
            s_uart_ldsp_regist_array[i].ldsp_recv_done_callback = NULL;
        }
    }

    for (int i = 0; i < sizeof(s_uart_ldsp_regist_array) / sizeof(UART_LDSP_REGIST); i++) {
        if (s_uart_ldsp_regist_array[i].ldsp_recv_done_callback == NULL) {
            s_uart_ldsp_regist_array[i].port                    = uart_ldsp_regist->port;
            s_uart_ldsp_regist_array[i].main_command            = uart_ldsp_regist->main_command;
            s_uart_ldsp_regist_array[i].sub_command             = uart_ldsp_regist->sub_command;
            s_uart_ldsp_regist_array[i].operation               = uart_ldsp_regist->operation;
            s_uart_ldsp_regist_array[i].pdu_buffer              = uart_ldsp_regist->pdu_buffer;
            s_uart_ldsp_regist_array[i].pdu_buffer_length       = uart_ldsp_regist->pdu_buffer_length;
            s_uart_ldsp_regist_array[i].priv                    = uart_ldsp_regist->priv;
            s_uart_ldsp_regist_array[i].ldsp_recv_done_callback = uart_ldsp_regist->ldsp_recv_done_callback;
            return 0;
        }
    }

    return -1;
}

int UartLdspAsyncLogout(UART_LDSP_REGIST *uart_ldsp_regist)
{
    for (int i = 0; i < sizeof(s_uart_ldsp_regist_array) / sizeof(UART_LDSP_REGIST); i++) {
        if (s_uart_ldsp_regist_array[i].port         == uart_ldsp_regist->port &&
            s_uart_ldsp_regist_array[i].main_command == uart_ldsp_regist->main_command &&
            s_uart_ldsp_regist_array[i].sub_command  == uart_ldsp_regist->sub_command &&
            s_uart_ldsp_regist_array[i].operation    == uart_ldsp_regist->operation) {
            s_uart_ldsp_regist_array[i].port                    = -1;
            s_uart_ldsp_regist_array[i].main_command            = -1;
            s_uart_ldsp_regist_array[i].operation               = -1;
            s_uart_ldsp_regist_array[i].pdu_buffer              = NULL;
            s_uart_ldsp_regist_array[i].pdu_buffer_length       = 0;
            s_uart_ldsp_regist_array[i].priv                    = NULL;
            s_uart_ldsp_regist_array[i].ldsp_recv_done_callback = NULL;
            return 0;
        }
    }

    return -1;
}

static int _UartLdspAsyncRecvDoneCallback(int port, void* priv)
{
    LDSP_ASYNC_HANDLE *ldsp_handle = _GetLdspAsyncHandle(port);

    if (ldsp_handle == NULL) return -1;
    if ((ldsp_handle->cur_recv_packet.Check_Sum != ldsp_handle->cur_recv_packet.Length) ||
        (ldsp_handle->cur_recv_packet.Tail      != LDSP_TAIL)) {
        // printf(LOG_TAG "error tail\n");
        UartAsyncRecvBuffer(ldsp_handle->port, (uint8_t *)(&ldsp_handle->cur_recv_packet.Header),
                            1, (UART_RECV_DONE_CALLBACK)_UartLdspAsyncRecvHeaderCallback, priv);
        return -1;
    }

    ldsp_handle->cur_recv_packet.Port = ldsp_handle->port;

    if (VspQueuePut(&s_uart_recv_pack_queue, (uint8_t *)&ldsp_handle->cur_recv_packet) == 0) {
        ;// printf(LOG_TAG "recv queue full\n");
    }

    // LdspDumpPacket(ldsp_handle->cur_recv_packet); // 打印测试
    UartAsyncRecvBuffer(ldsp_handle->port, (uint8_t *)(&ldsp_handle->cur_recv_packet.Header),
                        1, (UART_RECV_DONE_CALLBACK)_UartLdspAsyncRecvHeaderCallback, priv);
    return 0;
}

static int _UartLdspAsyncRecvTailCallback(int port, void *priv)
{
    LDSP_ASYNC_HANDLE *ldsp_handle = _GetLdspAsyncHandle(port);

    if (ldsp_handle == NULL) return -1;

    if (VspQueueIsFull(&s_uart_recv_pack_queue) != 0) {
        UartAsyncRecvBuffer(ldsp_handle->port, (uint8_t *)(&ldsp_handle->cur_recv_packet.Header),
                    1, (UART_RECV_DONE_CALLBACK)_UartLdspAsyncRecvHeaderCallback, priv);
    }
#ifdef CONFIG_VSP_PDU_RECV_USE_QUEUE_ENABLE
    VspQueuePutBuffer(&s_uart_recv_pdu_queue, temp_buffer,
                       ldsp_handle->cur_recv_packet.Length - NON_DATA_PART_LENGTH);
#endif

    UartAsyncRecvBuffer(ldsp_handle->port, (uint8_t *)(&ldsp_handle->cur_recv_packet.Check_Sum),
                        PDU_AFTER_LENGTH, (UART_RECV_DONE_CALLBACK)_UartLdspAsyncRecvDoneCallback, priv);

    return 0;
}

static int _UartLdspPrepareRecvPdu(LDSP_PACKET* pack, uint32_t port)
{
    for (int i = 0; i < sizeof(s_uart_ldsp_regist_array) / sizeof(UART_LDSP_REGIST); i++) {
        if (s_uart_ldsp_regist_array[i].port         == port &&
            s_uart_ldsp_regist_array[i].main_command == pack->Pdu_Packet.Main_Command &&
            s_uart_ldsp_regist_array[i].sub_command  == pack->Pdu_Packet.Sub_Command &&
            s_uart_ldsp_regist_array[i].operation    == pack->Pdu_Packet.Control_Domain.bits.Operation) {
            if ((pack->Length - (LENGTH_TO_PDU_LENGTH + PDU_INFO_LENGTH + PDU_AFTER_LENGTH)) >
                s_uart_ldsp_regist_array[i].pdu_buffer_length)
                break;
            if (s_uart_ldsp_regist_array[i].pdu_buffer == NULL)
                break;
#ifndef CONFIG_VSP_PDU_RECV_USE_QUEUE_ENABLE
            pack->Pdu_Packet.Data_Payload = s_uart_ldsp_regist_array[i].pdu_buffer;
#endif
            return 0;
        }
    }

    return -1;
}

static int _UartLdspAsyncRecvPduDataCallback(int port, void* priv)
{
    LDSP_ASYNC_HANDLE *ldsp_handle = _GetLdspAsyncHandle(port);

    if (ldsp_handle == NULL) return -1;
    if (_UartLdspPrepareRecvPdu(&ldsp_handle->cur_recv_packet, port) != 0) {
        // printf(LOG_TAG "no regist or info error\n");
        UartAsyncRecvBuffer(ldsp_handle->port, (uint8_t *)(&ldsp_handle->cur_recv_packet.Header),
                            1, (UART_RECV_DONE_CALLBACK)_UartLdspAsyncRecvHeaderCallback, priv);
        return -1;
    }

    if (ldsp_handle->cur_recv_packet.Length == (LENGTH_TO_PDU_LENGTH + PDU_INFO_LENGTH + PDU_AFTER_LENGTH)) {
        UartAsyncRecvBuffer(ldsp_handle->port, (uint8_t *)(&ldsp_handle->cur_recv_packet.Check_Sum),
                            PDU_AFTER_LENGTH, (UART_RECV_DONE_CALLBACK)_UartLdspAsyncRecvDoneCallback, priv);
    } else {
#ifdef CONFIG_VSP_PDU_RECV_USE_QUEUE_ENABLE
        UartAsyncRecvBuffer(ldsp_handle->port, temp_buffer,
                            ldsp_handle->cur_recv_packet.Length - NON_DATA_PART_LENGTH,
                            (UART_RECV_DONE_CALLBACK)_UartLdspAsyncRecvTailCallback, priv);
#else
        UartAsyncRecvBuffer(ldsp_handle->port, ldsp_handle->cur_recv_packet.Pdu_Packet.Data_Payload,
                            ldsp_handle->cur_recv_packet.Length - NON_DATA_PART_LENGTH,
                            (UART_RECV_DONE_CALLBACK)_UartLdspAsyncRecvTailCallback, priv);
#endif
    }


    return 0;
}

static int _UartLdspAsyncRecvCheckPduCallback(int port, void* priv)
{
    LDSP_ASYNC_HANDLE *ldsp_handle = _GetLdspAsyncHandle(port);

    if (ldsp_handle == NULL) return -1;
    if ((ldsp_handle->cur_recv_packet.Control_Domain.bits.Version  != LDSP_20200721_VERSION) ||
        (ldsp_handle->cur_recv_packet.Control_Domain.bits.TypeFlag != LDSP_GX_TYPEFLAG) ||
        (ldsp_handle->cur_recv_packet.Control_Domain.bits.Sequence != ldsp_handle->recv_sequence) ||
        ((ldsp_handle->cur_recv_packet.Length < (LENGTH_TO_PDU_LENGTH + PDU_INFO_LENGTH + PDU_AFTER_LENGTH)) &&
         ldsp_handle->cur_recv_packet.Length != (LENGTH_TO_PDU_LENGTH + PDU_AFTER_LENGTH))) {
        // printf(LOG_TAG "error info\n");
        UartAsyncRecvBuffer(ldsp_handle->port, (uint8_t *)(&ldsp_handle->cur_recv_packet.Header),
                            1, (UART_RECV_DONE_CALLBACK)_UartLdspAsyncRecvHeaderCallback, priv);
        return -1;
    }

    ldsp_handle->recv_sequence = (ldsp_handle->cur_recv_packet.Control_Domain.bits.Sequence + 1) % 64;

    /* 有无负载数据(PDU) */
    if (ldsp_handle->cur_recv_packet.Length >= (LENGTH_TO_PDU_LENGTH + PDU_INFO_LENGTH + PDU_AFTER_LENGTH)) {
        UartAsyncRecvBuffer(ldsp_handle->port, (uint8_t*)(&ldsp_handle->cur_recv_packet.Pdu_Packet.Control_Domain.value),
                            PDU_INFO_LENGTH, (UART_RECV_DONE_CALLBACK)_UartLdspAsyncRecvPduDataCallback, priv);
    } else if (ldsp_handle->cur_recv_packet.Length == (LENGTH_TO_PDU_LENGTH + PDU_AFTER_LENGTH)) {
        memset((uint8_t*)(&ldsp_handle->cur_recv_packet.Pdu_Packet.Control_Domain.value), 0, sizeof(PDU_PACKET));
        UartAsyncRecvBuffer(ldsp_handle->port, (uint8_t *)(&ldsp_handle->cur_recv_packet.Check_Sum),
                            PDU_AFTER_LENGTH, (UART_RECV_DONE_CALLBACK)_UartLdspAsyncRecvDoneCallback, priv);
    }

    return 0;
}

static int _UartLdspAsyncRecvHeaderCallback(int port, void* priv)
{
    LDSP_ASYNC_HANDLE *ldsp_handle = _GetLdspAsyncHandle(port);

    if (ldsp_handle == NULL) return -1;
    if (ldsp_handle->init_flag == 0) return -1;

     /* Length之后 到 负载数据之前的数据 */
    if (ldsp_handle->cur_recv_packet.Header == LDSP_HEADER) {
        UartAsyncRecvBuffer(ldsp_handle->port, (uint8_t *)(&ldsp_handle->cur_recv_packet.Length),
                            PDU_BEFORE_LENGTH - HEADER_LENGTH,
                            (UART_RECV_DONE_CALLBACK)_UartLdspAsyncRecvCheckPduCallback, priv);
    } else {
        UartAsyncRecvBuffer(ldsp_handle->port, (uint8_t *)(&ldsp_handle->cur_recv_packet.Header),
                            1, (UART_RECV_DONE_CALLBACK)_UartLdspAsyncRecvHeaderCallback, priv);
    }

    return 0;
}

static uint8_t send_data_flag[2] = {0};
static uint8_t send_tail_flag[2] = {0};
static int _UartLdspAsyncSendDoneCallback(int port, void *priv)
{
    LDSP_ASYNC_HANDLE *ldsp_handle = _GetLdspAsyncHandle(port);
    if (ldsp_handle == NULL) return -1;

    // 如果有负载数据,发送它
    if ((send_data_flag[port] == 0) &&
        (ldsp_handle->cur_send_packet.Length > (LENGTH_TO_PDU_LENGTH + PDU_INFO_LENGTH + PDU_AFTER_LENGTH))) {
        send_data_flag[port] = 1;
        UartAsyncSendBuffer(ldsp_handle->port, ldsp_handle->cur_send_packet.Pdu_Packet.Data_Payload,
                            ldsp_handle->cur_send_packet.Length - (LENGTH_TO_PDU_LENGTH + PDU_INFO_LENGTH + PDU_AFTER_LENGTH),
                            (UART_SEND_DONE_CALLBACK) _UartLdspAsyncSendDoneCallback, priv);
    } else if ((send_tail_flag[port] == 0)) {
        send_tail_flag[port] = 1;
        UartAsyncSendBuffer(ldsp_handle->port, (uint8_t *)&ldsp_handle->cur_send_packet.Check_Sum,
                            PDU_AFTER_LENGTH, (UART_SEND_DONE_CALLBACK) _UartLdspAsyncSendDoneCallback, priv);
    } else if (send_tail_flag[port] == 1) {
        send_data_flag[port] = 0;
        send_tail_flag[port] = 0;
        _UartLdspAsyncSendCheck(port);
    }

    return 0;
}

static int _UartLdspAsyncSendCheckPduCallback(int port, void *priv)
{
    LDSP_ASYNC_HANDLE *ldsp_handle = _GetLdspAsyncHandle(port);

    if (ldsp_handle == NULL) return -1;

    if (ldsp_handle->cur_send_packet.Length == LENGTH_TO_PDU_LENGTH + PDU_AFTER_LENGTH) {
        send_tail_flag[port] = 1;
        UartAsyncSendBuffer(ldsp_handle->port, (uint8_t *)&ldsp_handle->cur_send_packet.Check_Sum, PDU_AFTER_LENGTH,
                            (UART_SEND_DONE_CALLBACK) _UartLdspAsyncSendDoneCallback, priv);
    } else if (ldsp_handle->cur_send_packet.Length >= LENGTH_TO_PDU_LENGTH + PDU_INFO_LENGTH + PDU_AFTER_LENGTH) {
        UartAsyncSendBuffer(ldsp_handle->port, (uint8_t *)&ldsp_handle->cur_send_packet.Pdu_Packet.Control_Domain.value,
                            PDU_INFO_LENGTH, (UART_SEND_DONE_CALLBACK) _UartLdspAsyncSendDoneCallback, priv);
    }

    return 0;
}

static int _UartLdspAsyncSendCheck(uint8_t port)
{
    LDSP_ASYNC_HANDLE *ldsp_handle = _GetLdspAsyncHandle(port);

    if (ldsp_handle == NULL) return -1;
    if (VspQueueIsEmpty(&ldsp_handle->uart_send_pack_queue)) {
        ldsp_handle->send_ing = 0;
        return -1;
    }

    ldsp_handle->send_ing = 1;
    VspQueueGet(&ldsp_handle->uart_send_pack_queue, (uint8_t *)&ldsp_handle->cur_send_packet);

    /* 发送负载数据之前的内容 (Header 到 负载数据之前) */
    UartAsyncSendBuffer(ldsp_handle->port, (uint8_t *)&ldsp_handle->cur_send_packet.Header, PDU_BEFORE_LENGTH,
                        (UART_SEND_DONE_CALLBACK) _UartLdspAsyncSendCheckPduCallback, NULL);
    return 0;
}

int UartLdspAsyncSend(SEND_LDSP_PACKET *pack)
{
    LDSP_ASYNC_HANDLE *ldsp_handle = _GetLdspAsyncHandle(pack->port);

    if (ldsp_handle == NULL) return -1;
    if (ldsp_handle->init_flag == 0) return -1;
    if ((pack->data_length != 0 && pack->data_length <= 247) && (pack->data_payload == NULL)) return -1;
    if (VspQueueIsFull(&ldsp_handle->uart_send_pack_queue)) {
        // printf(LOG_TAG "send queue full\n");
        return -1;
    }
    if (pack->destaddr > 15) return -1;

    LDSP_PACKET ldsp_pack;
    ldsp_pack.Header = LDSP_HEADER;
    ldsp_pack.Tail = LDSP_TAIL;
    ldsp_pack.Control_Domain.bits.Version = LDSP_20200721_VERSION;
    ldsp_pack.Control_Domain.bits.TypeFlag = LDSP_GX_TYPEFLAG;
    ldsp_pack.Addr.bits.SrcAddr = DEVICE_SELF_ADDR;

    ldsp_pack.Control_Domain.bits.Priority = pack->priority;
    ldsp_pack.Addr.bits.DestAddr = pack->destaddr;

    if (pack->pdu_flag != 0) {
        ldsp_pack.Length = LENGTH_TO_PDU_LENGTH + PDU_INFO_LENGTH + pack->data_length + PDU_AFTER_LENGTH;
        ldsp_pack.Pdu_Packet.Control_Domain.bits.Operation = pack->operation;
        ldsp_pack.Pdu_Packet.Main_Command = pack->main_command;
        if (pack->sub_command != 0)
            ldsp_pack.Pdu_Packet.Control_Domain.bits.Subflag = 1;
        else
            ldsp_pack.Pdu_Packet.Control_Domain.bits.Subflag = 0;
        ldsp_pack.Pdu_Packet.Sub_Command = pack->sub_command;
        ldsp_pack.Pdu_Packet.Data_Payload = pack->data_payload;
        ldsp_pack.Check_Sum = PDU_BEFORE_LENGTH + PDU_INFO_LENGTH + pack->data_length;
    } else {
        memset(&ldsp_pack.Pdu_Packet, 0, sizeof(PDU_PACKET));
        ldsp_pack.Length = LENGTH_TO_PDU_LENGTH + PDU_AFTER_LENGTH;
        ldsp_pack.Check_Sum = PDU_BEFORE_LENGTH;
    }

    ldsp_pack.Control_Domain.bits.Sequence = (ldsp_handle->send_sequence++) % 64;
    // LdspDumpPacket(ldsp_pack); // 打印测试

    VspQueuePut(&ldsp_handle->uart_send_pack_queue, (uint8_t *)&ldsp_pack);

    if (!ldsp_handle->send_ing)
        _UartLdspAsyncSendCheck(ldsp_handle->port);

    return 0;
}

int UartLdspAsyncInit(UART_LDSP_INIT_CONFIG *config)
{
    if (config == NULL) return -1;

    LDSP_ASYNC_HANDLE *ldsp_handle = _GetLdspAsyncHandle(config->port);
    if (ldsp_handle == NULL) return -1;
    if (ldsp_handle->init_flag && (config->reinit_flag == 0)) return -1; // 重新初始化需要特殊标注

    ldsp_handle->port = config->port;
    ldsp_handle->baudrate = config->baudrate;
    if (UartInit(ldsp_handle->port, ldsp_handle->baudrate)) return -1;

    if (s_ldsp_async_handle[0].init_flag == 0 && s_ldsp_async_handle[1].init_flag == 0) {
        VspQueueInit(&s_uart_recv_pack_queue, s_uart_recv_pack_queue_buffer,
                     UART_RECV_QUENE_LEN * sizeof(LDSP_PACKET), sizeof(LDSP_PACKET));
    }

#ifdef CONFIG_VSP_PDU_RECV_USE_QUEUE_ENABLE
    if (s_ldsp_async_handle[0].init_flag == 0 && s_ldsp_async_handle[1].init_flag == 0) {
        VspQueueInit(&s_uart_recv_pdu_queue, s_uart_recv_pdu_queue_buffer,
                     UART_RECV_QUENE_LEN * sizeof(LDSP_PACKET), sizeof(uint8_t));
    }
#endif

    if (ldsp_handle->init_flag == 0) {
        VspQueueInit(&ldsp_handle->uart_send_pack_queue, ldsp_handle->uart_send_pack_queue_buffer,
                     UART_SEND_QUENE_LEN * sizeof(LDSP_PACKET), sizeof(LDSP_PACKET));
    }

    // 8008 的 UartAsyncRecvBuffer 需要在重复初始化时再次调用，而 8008c 不需要也不能再次调用。
#ifdef CONFIG_GX8008B
    if (ldsp_handle->init_flag == 1) return 0;
#endif
    UartAsyncRecvBuffer(ldsp_handle->port, (uint8_t *)&(ldsp_handle->cur_recv_packet.Header),
                        1, (UART_RECV_DONE_CALLBACK)_UartLdspAsyncRecvHeaderCallback, NULL);

    ldsp_handle->init_flag = 1;

    return 0;
}

int UartLdspAsyncRecvTick(void)
{
    LDSP_PACKET uart_pack;
    if (VspQueueGet(&s_uart_recv_pack_queue, (uint8_t *)&uart_pack) == 0)
        return -1; // 没有待处理的pack

    for (int i = 0; i < sizeof(s_uart_ldsp_regist_array) / sizeof(UART_LDSP_REGIST); i++) {
        if (s_uart_ldsp_regist_array[i].ldsp_recv_done_callback != NULL &&
            s_uart_ldsp_regist_array[i].port         == uart_pack.Port &&
            s_uart_ldsp_regist_array[i].main_command == uart_pack.Pdu_Packet.Main_Command &&
            s_uart_ldsp_regist_array[i].sub_command  == uart_pack.Pdu_Packet.Sub_Command &&
            s_uart_ldsp_regist_array[i].operation    == uart_pack.Pdu_Packet.Control_Domain.bits.Operation) {
#ifdef CONFIG_VSP_PDU_RECV_USE_QUEUE_ENABLE
            uart_pack.Pdu_Packet.Data_Payload = s_uart_ldsp_regist_array[i].pdu_buffer;
            if (VspQueueGetBuffer(&s_uart_recv_pdu_queue, uart_pack.Pdu_Packet.Data_Payload,
                                    uart_pack.Length - NON_DATA_PART_LENGTH) == 0)
                return -1;
#endif
            return s_uart_ldsp_regist_array[i].ldsp_recv_done_callback(&uart_pack, s_uart_ldsp_regist_array[i].priv);
        }
    }

    return -1; //没有注册回调
}

int UartLdspAsyncDone(void)
{
    s_ldsp_async_handle[0].init_flag = 0;
    s_ldsp_async_handle[1].init_flag = 0;

    memset(&s_uart_ldsp_regist_array, 0, sizeof(s_uart_ldsp_regist_array));
    memset(&s_uart_recv_pack_queue, 0, sizeof(s_uart_recv_pack_queue));
    memset(&s_ldsp_async_handle, 0, sizeof(s_ldsp_async_handle));

    return 0;
}

static void _UartLdspSyncInitSendPack(uint32_t port)
{
    LDSP_SYNC_HANDLE *ldsp_handle = _GetLdspSyncHandle(port);
    if (ldsp_handle == NULL) return;

    ldsp_handle->cur_send_packet.Header = LDSP_HEADER;
    ldsp_handle->cur_send_packet.Control_Domain.bits.TypeFlag = LDSP_GX_TYPEFLAG;
    ldsp_handle->cur_send_packet.Control_Domain.bits.Version = LDSP_20200721_VERSION;
    ldsp_handle->cur_send_packet.Addr.bits.SrcAddr = DEVICE_SELF_ADDR;
    ldsp_handle->cur_send_packet.Tail = LDSP_TAIL;
}

int UartLdspSyncInit(UART_LDSP_INIT_CONFIG *config)
{
    if (config == NULL) return -1;

    LDSP_SYNC_HANDLE *ldsp_handle = _GetLdspSyncHandle(config->port);
    if (ldsp_handle == NULL) return -1;
    if (ldsp_handle->init_flag != 0) return -1;

    ldsp_handle->port = config->port;
    ldsp_handle->baudrate = config->baudrate;

    if (UartInit(ldsp_handle->port, ldsp_handle->baudrate))
        return -1;

    _UartLdspSyncInitSendPack(config->port);
    ldsp_handle->init_flag = 1;

    return 0;
}

int UartLdspSyncSend(SEND_LDSP_PACKET *pack)
{
    LDSP_SYNC_HANDLE *ldsp_handle = _GetLdspSyncHandle(pack->port);

    if (ldsp_handle == NULL) return -1;
    if (ldsp_handle->init_flag == 0) return -1;
    if ((pack->data_length != 0) && (pack->data_payload == NULL)) return -1;

    if (pack->destaddr > 15)
        return -1;

    ldsp_handle->cur_send_packet.Control_Domain.bits.Priority = pack->priority;
    ldsp_handle->cur_send_packet.Addr.bits.DestAddr = pack->destaddr;

    if (pack->pdu_flag != 0) {
        ldsp_handle->cur_send_packet.Length = LENGTH_TO_PDU_LENGTH + PDU_INFO_LENGTH + pack->data_length + PDU_AFTER_LENGTH;
        ldsp_handle->cur_send_packet.Pdu_Packet.Control_Domain.bits.Operation = pack->operation;
        ldsp_handle->cur_send_packet.Pdu_Packet.Main_Command = pack->main_command;
        if (pack->sub_command != 0)
            ldsp_handle->cur_send_packet.Pdu_Packet.Control_Domain.bits.Subflag = 1;
        else
            ldsp_handle->cur_send_packet.Pdu_Packet.Control_Domain.bits.Subflag = 0;
        ldsp_handle->cur_send_packet.Pdu_Packet.Sub_Command = pack->sub_command;
        ldsp_handle->cur_send_packet.Pdu_Packet.Data_Payload = pack->data_payload;
        ldsp_handle->cur_send_packet.Check_Sum = PDU_BEFORE_LENGTH + PDU_INFO_LENGTH + pack->data_length;
    } else {
        memset(&ldsp_handle->cur_send_packet.Pdu_Packet, 0, sizeof(PDU_PACKET));
        ldsp_handle->cur_send_packet.Length = LENGTH_TO_PDU_LENGTH + PDU_AFTER_LENGTH;
        ldsp_handle->cur_send_packet.Check_Sum = PDU_BEFORE_LENGTH;
    }
    ldsp_handle->cur_send_packet.Control_Domain.bits.Sequence = (ldsp_handle->send_sequence++) % 64;

    // LdspDumpPacket(ldsp_handle->cur_send_packet);
    UartSyncSendBuffer(ldsp_handle->port, &(ldsp_handle->cur_send_packet.Header), PDU_BEFORE_LENGTH);
    if (pack->pdu_flag != 0) {
        UartSyncSendBuffer(ldsp_handle->port, &(ldsp_handle->cur_send_packet.Pdu_Packet.Control_Domain.value), PDU_INFO_LENGTH);
        if (pack->data_length > 0)
            UartSyncSendBuffer(ldsp_handle->port, ldsp_handle->cur_send_packet.Pdu_Packet.Data_Payload, pack->data_length);
    }
    UartSyncSendBuffer(ldsp_handle->port, &(ldsp_handle->cur_send_packet.Check_Sum), PDU_AFTER_LENGTH);

    return 0;
}

int UartLdspSyncRecv(uint8_t port, LDSP_PACKET *ldsp_pack)
{
    LDSP_SYNC_HANDLE *ldsp_handle = _GetLdspSyncHandle(port);

    if (ldsp_handle == NULL) return -1;
    if (ldsp_handle->init_flag == 0) return -1;

    memset(ldsp_pack, 0, sizeof(LDSP_PACKET));
    UartSyncRecvBuffer(ldsp_handle->port, &(ldsp_pack->Header), 1);
    if (ldsp_pack->Header != LDSP_HEADER)
        return -2;

    UartSyncRecvBuffer(ldsp_handle->port, &(ldsp_pack->Length), LENGTH_TO_PDU_LENGTH + 1);
    if (((ldsp_pack->Length != (LENGTH_TO_PDU_LENGTH + PDU_AFTER_LENGTH)) &&
         (ldsp_pack->Length < (LENGTH_TO_PDU_LENGTH + PDU_INFO_LENGTH + PDU_AFTER_LENGTH))) ||
        (ldsp_pack->Control_Domain.bits.Version != LDSP_20200721_VERSION) ||
        (ldsp_pack->Control_Domain.bits.TypeFlag != LDSP_GX_TYPEFLAG) ||
        (ldsp_pack->Control_Domain.bits.Sequence != (ldsp_handle->recv_sequence % 64)))
        return -3;

    if (ldsp_pack->Length >= (LENGTH_TO_PDU_LENGTH + PDU_INFO_LENGTH + PDU_AFTER_LENGTH)) {
        UartSyncRecvBuffer(ldsp_handle->port, &(ldsp_pack->Pdu_Packet.Control_Domain.value), PDU_INFO_LENGTH);
        if (ldsp_pack->Length > (LENGTH_TO_PDU_LENGTH + PDU_INFO_LENGTH + PDU_AFTER_LENGTH)) {
            ldsp_pack->Pdu_Packet.Data_Payload = ldsp_handle->uart_recv_pack_buffer;
            UartSyncRecvBuffer(ldsp_handle->port, ldsp_pack->Pdu_Packet.Data_Payload,
                               ldsp_pack->Length - (LENGTH_TO_PDU_LENGTH + PDU_INFO_LENGTH + PDU_AFTER_LENGTH));
        }
    }

    UartSyncRecvBuffer(ldsp_handle->port, &(ldsp_pack->Check_Sum), PDU_AFTER_LENGTH);
    // LdspDumpPacket(*ldsp_pack);

    if (ldsp_pack->Check_Sum != ldsp_pack->Length && ldsp_pack->Tail != LDSP_TAIL)
        return -4;
    ldsp_handle->recv_sequence = ldsp_pack->Control_Domain.bits.Sequence + 1;

    return 0;
}

int UartLdspSyncDone(void)
{
    s_ldsp_sync_handle[0].init_flag = 0;
    s_ldsp_sync_handle[1].init_flag = 0;

    memset(&s_ldsp_sync_handle, 0, sizeof(s_ldsp_sync_handle));

    return 0;
}

//=================================================================================================

void LdspDumpPacket(LDSP_PACKET ldsp_pack)
{
    printf("header:             %#x\n", ldsp_pack.Header);
    printf("packet length:      %#x, %d\n", ldsp_pack.Length, ldsp_pack.Length);
    printf("ctrl dm:            %#x\n", ldsp_pack.Control_Domain.value);
    printf("ctrl dm Version:    %#x\n", ldsp_pack.Control_Domain.bits.Version);
    printf("ctrl dm Priority:   %#x\n", ldsp_pack.Control_Domain.bits.Priority);
    printf("ctrl dm Sequence:   %#x, %d\n", ldsp_pack.Control_Domain.bits.Sequence, ldsp_pack.Control_Domain.bits.Sequence);
    printf("ctrl dm TypeFlag:   %#x\n", ldsp_pack.Control_Domain.bits.TypeFlag);
    printf("addr:               %#x\n", ldsp_pack.Addr.value);
    if (ldsp_pack.Pdu_Packet.Main_Command != 0) {
        printf("pdu ctdm:           %#x\n", ldsp_pack.Pdu_Packet.Control_Domain.value);
        printf("pdu ctdm Subflag:   %#x\n", ldsp_pack.Pdu_Packet.Control_Domain.bits.Subflag);
        printf("pdu ctdm Operation: %#x\n", ldsp_pack.Pdu_Packet.Control_Domain.bits.Operation);
        printf("main commander:     %#x\n", ldsp_pack.Pdu_Packet.Main_Command);
        printf("sub command:        %#x\n", ldsp_pack.Pdu_Packet.Sub_Command);
        if ((ldsp_pack.Length - NON_DATA_PART_LENGTH) > 0) {
            printf("data addr:          %#x\n", (uint32_t)ldsp_pack.Pdu_Packet.Data_Payload);
            printf("data start\n");
            for (uint8_t i = 0; i < ldsp_pack.Length - NON_DATA_PART_LENGTH; i++)
                printf("%#x \n", *(ldsp_pack.Pdu_Packet.Data_Payload + i));
            printf("data end\n");
        }
    }
    printf("check_sum:          %#x, %d\n", ldsp_pack.Check_Sum, ldsp_pack.Check_Sum);
    printf("tail:               %#x\n", ldsp_pack.Tail);
}
