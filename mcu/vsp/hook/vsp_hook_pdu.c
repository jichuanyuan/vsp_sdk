/* Voice Signal Preprocess
 * Copyright (C) 2001-2022 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_hook_pdu.c
 *
 */
#include <autoconf.h>
#include <stdio.h>
#include <string.h>
#include <stddef.h>
#include <driver/uart.h>
#include <driver/delay.h>

#include "vsp_hook.h"
#include "../common/vsp_pdu.h"

#define LOG_TAG "[HOOK]"

#ifdef CONFIG_VSP_PDU_TEST_ASYNC_UART

static uint8_t buffer1[255] = {0};
static uint8_t buffer2[255] = {0};

static int LdspPrintf1(LDSP_PACKET *ldsp_packet, void *priv)
{
    printf("seq1: %d\n", ldsp_packet->Control_Domain.bits.Sequence);

    static uint8_t buffer[] = "hello world!";
    SEND_LDSP_PACKET ldsp_pack;
    ldsp_pack.port = UART_PORT0;
    ldsp_pack.destaddr = 13;
    ldsp_pack.priority = MEDIUM_PRIORITY;
    ldsp_pack.pdu_flag = 1;
    ldsp_pack.operation = UPLOAD_OPERATION;
    ldsp_pack.main_command = 1;
    ldsp_pack.data_payload = buffer;
    ldsp_pack.data_length = sizeof(buffer);
    UartLdspAsyncSend(&ldsp_pack);

    return 0;
}

static int LdspPrintf2(LDSP_PACKET *ldsp_packet, void *priv)
{
    static uint8_t recvseq;
    recvseq = ldsp_packet->Control_Domain.bits.Sequence;
    printf("seq2: %d\n", ldsp_packet->Control_Domain.bits.Sequence);

    SEND_LDSP_PACKET ldsp_pack;
    ldsp_pack.port = UART_PORT0;
    ldsp_pack.destaddr = 13;
    ldsp_pack.priority = MEDIUM_PRIORITY;
    ldsp_pack.pdu_flag = 1;
    ldsp_pack.operation = UPLOAD_OPERATION;
    ldsp_pack.main_command = 3;
    ldsp_pack.data_payload = &recvseq;
    ldsp_pack.data_length = sizeof(recvseq);
    UartLdspAsyncSend(&ldsp_pack);

    return 0;
}

static int _Uart0ProcessInit(void)
{
    UART_LDSP_INIT_CONFIG config;
    config.port = UART_PORT0;
    config.baudrate = 115200;
    config.reinit_flag = 1;

    UartLdspAsyncInit(&config);

    UART_LDSP_REGIST regist1;
    regist1.port = UART_PORT0;
    regist1.pdu_buffer = buffer1;
    regist1.pdu_buffer_length = sizeof(buffer1);
    regist1.main_command = 0x1;
    regist1.sub_command = 0x2;
    regist1.operation = UPLOAD_OPERATION;
    regist1.ldsp_recv_done_callback = LdspPrintf1;
    regist1.priv = NULL;
    UartLdspAsyncRegist(&regist1);

    UART_LDSP_REGIST regist2;
    regist2.port = UART_PORT0;
    regist2.pdu_buffer = buffer2;
    regist2.pdu_buffer_length = sizeof(buffer2);
    regist2.main_command = 0x3;
    regist2.sub_command = 0x2;
    regist2.operation = UPLOAD_OPERATION;
    regist2.ldsp_recv_done_callback = LdspPrintf2;
    regist2.priv = NULL;
    UartLdspAsyncRegist(&regist2);

    return 0;
}
#endif

//=================================================================================================

int HookProcessInit(void)
{
#ifdef CONFIG_VSP_PDU_TEST_ASYNC_UART
    _Uart0ProcessInit(); /* 初始化串口0, 并注册一些想要收到的包 */
#endif

#ifdef CONFIG_VSP_PDU_TEST_SYNC_UART
    UART_LDSP_INIT_CONFIG config;
    config.port = UART_PORT0;
    config.baudrate = 115200;
    UartLdspSyncInit(&config);

    uint8_t buffer[] = "hello world!";
    SEND_LDSP_PACKET ldsp_pack;
    memset(&ldsp_pack, 0, sizeof(SEND_LDSP_PACKET));
    ldsp_pack.port = UART_PORT0;
    ldsp_pack.destaddr = 13;
    ldsp_pack.priority = MEDIUM_PRIORITY;
    ldsp_pack.pdu_flag = 1;
    ldsp_pack.operation = UPLOAD_OPERATION;
    ldsp_pack.main_command = 1;
    ldsp_pack.data_payload = buffer;
    ldsp_pack.data_length = sizeof(buffer);
    UartLdspSyncSend(&ldsp_pack);

    SEND_LDSP_PACKET ldsp_pack2;
    memset(&ldsp_pack2, 0, sizeof(SEND_LDSP_PACKET));
    ldsp_pack2.port = UART_PORT0;
    ldsp_pack2.destaddr = 13;
    ldsp_pack2.priority = MEDIUM_PRIORITY;
    ldsp_pack2.pdu_flag = 1;
    ldsp_pack2.operation = UPLOAD_OPERATION;
    ldsp_pack2.main_command = 3;
    ldsp_pack2.sub_command = 2;
    UartLdspSyncSend(&ldsp_pack2);

    while (1) {
        LDSP_PACKET ldsp_pack1;
        int ret = UartLdspSyncRecv(UART_PORT0, &ldsp_pack1);
        if (ret == 0)
            printf("seq %d\n", ldsp_pack1.Control_Domain.bits.Sequence);
        else
            printf(LOG_TAG "recv error %d\n", ret);
    }

#endif

    return 0;
}

int HookEventResponse(PLC_EVENT plc_event)
{
    return 0;
}

int HookProcessTick(void)
{
#ifdef CONFIG_VSP_PDU_TEST_ASYNC_UART
    UartLdspAsyncRecvTick(); // 监听接收结果
#endif

    return 0;
}
