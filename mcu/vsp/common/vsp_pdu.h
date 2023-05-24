/* Voice Signal Preprocess
 * Copyright (C) 2001-2022 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_pdu.h
 *
 * 注：当接收的包长度较短时，由于接收处理的时间较短，会导致板子的接收队列会溢出。
 */

#ifndef __VSP_PDU_H__
#define __VSP_PDU_H__

#include <stdint.h>

#define DEVICE_SELF_ADDR        (6)     /* 本设备地址, 大小为4bit,取值范围6-15,详见 DEVICE_ADDR */
#define BROADCAST_ADDR          (0)     /* 广播地址 */
#define LDSP_HEADER             (0xB6)  /* 代表 头 */
#define LDSP_TAIL               (0xC0)  /* 代表 尾 */
#define LDSP_20200721_VERSION   (0)     /* 代表 20200721版本 */
#define LDSP_GX_TYPEFLAG        (15)    /* 代表 国芯标志类型 */

#define NON_DATA_PART_LENGTH    (8)     /* ldsp_pack.Length 中非数据部分固定长度 */
#define HEADER_LENGTH           (1)     /* HEADER 的长度 */
#define LENGTH_TO_PDU_LENGTH    (3)     /* ldsp_pack.Length 中非 PDU 部分固定长度 */
#define LDSP_INFO_LENGTH        (7)     /* LDSP 包控制信息的长度 */
#define PDU_INFO_LENGTH         (3)     /* PDU 包控制信息的长度 */
#define PDU_BEFORE_LENGTH       (5)     /* header 到 负载数据部分的固定长度 */
#define PDU_AFTER_LENGTH        (2)     /* 负载数据之后的固定长度 */

/**
 * @brief  说明优先级
 */
typedef enum {
    LOW_PRIORITY = 1,
    MEDIUM_PRIORITY,
    HIGH_PRIORITY,
} PRIORITY_FLAG;

/**
 * @brief  说明操作类型
 */
typedef enum {
    SET_OPERATION = 1,
    GET_OPERATION,
    UPLOAD_OPERATION,
} OPERATION_FLAG;

/**
 * @brief 占用2Byte，含有一些 LDSP_PACKET 包的控制信息
 */
typedef union {
    uint16_t value;

    struct {
        uint16_t Priority : 2; /* (bit1..0)   优先级(2bit)： 0:预留, 1:低优先级,2:中优先级,3:高优先级 */
        uint16_t Version : 3;  /* (bit4..2)   链路层协议版本(3bit)： 0: 2020.07.21 初始版本, 1~7:预留 */
        uint16_t Sequence : 6; /* (bit10..5)  流水号(6bit)：各板子独立处理，每次主动发送协议时加1，0~63循环 */
        uint16_t TypeFlag : 5; /* (bit15..11) 类型标识(5bit)：标志上层PDU协议类型 */
    } bits;
} LDSP_CTRL_INFO;

/* @brief 占用1Byte,低4位为目标地址，高四位为源地址
 *
 *  4bit地址取值说明：
 *    地址取值      说明
 *       0       广播地址
 *       1       SOC地址
 *       2~5     预留
 *       6~15    各板子地址，由中心soc板分配
 */
typedef union {
    uint8_t value;

    struct {
        uint8_t DestAddr : 4; /* (bit3..0) 目标地址 */
        uint8_t SrcAddr : 4;  /* (bit7..4) 源地址 */
    } bits;
} DEVICE_ADDR;

/**
 * @brief 占用1Byte，含有一些 PDU_PACKET 包的控制信息
 */
typedef union {
    uint8_t value;

    struct {
        uint8_t : 4;           /* (bit7..3) reserve */
        uint8_t Subflag : 2;   /* (bit2)    是否携带Sub Command 0:no, 1, yes */
        uint8_t Operation : 2; /* (bit1..0) 0:reserve, 1:set, 2:get, 3:upload */
    } bits;
} PDU_CTRL_INFO;

/**
 * @brief PDU包结构体
 * (3 + 4)Byte 注：实际占用 8Byte
 * 1Byte的控制信息
 * 2Byte的命令
 * 4Byte的数据存放地址
 */
typedef struct {
    PDU_CTRL_INFO Control_Domain; /* 控制信息(1Byte) */
    uint8_t Main_Command;         /* 主命令(1Byte) */
    uint8_t Sub_Command;          /* 次命令(1Byte) */
    uint8_t *Data_Payload;        /* 负载数据(NByte) */
} PDU_PACKET;

/**
 * @brief LDSP包结构体
 * 15Byte
 */
typedef struct {
    uint8_t Header;                /* (1Byte): 0xB6 */
    uint8_t Length;                /* (1Byte): 后所有字节长度(包含Tail)  length = 2 + 1 + (3 + N) + 1 + 1 = (8 + N)(Byte) */
    LDSP_CTRL_INFO Control_Domain; /* (2Byte) */
    DEVICE_ADDR Addr;              /* (1Byte): 源地址(bit7..4), 目标地址(bit3..0) */
    PDU_PACKET Pdu_Packet;         /* (3 + 4Byte): 存放的数据长度 = Length - 2 - 1 - (3)  - 1 - 1 = 除Header外长度 - 8(Byte) */
    uint8_t Check_Sum;             /* (1Byte): 前所有字节数之和 length = (3 + N) + 1 + 2 + 1 + 1 = (8 + N)(Byte) */
    uint8_t Tail;                  /* (1Byte): 0xC0 */
    uint8_t Port;
} __attribute__((packed)) LDSP_PACKET;

/**
 * @brief 发送 LDSP 包时使用
 */
typedef struct {
    uint8_t port;
    uint8_t destaddr;       /* 目标地址(bit3..0) */
    uint8_t priority;       /* 优先级： 0:预留, 1:低优先级,2:中优先级,3:高优先级 */
    uint8_t pdu_flag;       /* 是否存在pdu负载数据 0:否，1:是 */
    uint8_t operation;      /* 操作类型 0:reserve, 1:set, 2:get, 3:upload*/
    uint8_t main_command;   /* 主命令 */
    uint8_t sub_command;    /* 次命令 */
    uint8_t data_length;
    uint8_t *data_payload;  /* 负载数据(NByte) 由于 length 占 1Byte 的限制其长度不会超过 255 */
} SEND_LDSP_PACKET;

typedef int (*LDSP_RECV_DONE_CALLBACK)(LDSP_PACKET *ldsp_packet, void *priv);

/**
 * @brief 注册一个想要接收的数据包时使用
 */
typedef struct {
    uint8_t port;
    uint8_t main_command;
    uint8_t sub_command;
    uint8_t operation;
    uint8_t priority;
    uint8_t *pdu_buffer;
    uint32_t pdu_buffer_length;
    LDSP_RECV_DONE_CALLBACK ldsp_recv_done_callback; // 当收到你注册的一个关心的包时调用它。并且最好在ldsp_recv_done_callback函数里面添加打印。
    void *priv;
} UART_LDSP_REGIST;

/**
 * @brief ldsp协议串口初始化结构体,异步与同步初始化均可使用
 */
typedef struct {
    int      port;
    uint32_t baudrate;
    uint32_t reinit_flag; // 如果你想使用异步接口时使用，设为1代表允许重复初始化，为0则相反(故若不是第一次初始化，此值又为0，那么此次初始化将无效)
} UART_LDSP_INIT_CONFIG;

/* ------------------------- 同步串口  ------------------------------------------ */

/**
 * @brief 同步 ldsp 协议串口初始化
 * @param config: UART_LDSP_INIT_CONFIG
 * @retval  0：初始化成功
 * @retval -1：初始化失败
 */
int UartLdspSyncInit(UART_LDSP_INIT_CONFIG *config);

/**
 * @brief 同步发送一个 LDSP_PACKET 包
 * @param pack
 * @retval  0: 成功
 * @retval -1: 失败
 */
int UartLdspSyncSend(SEND_LDSP_PACKET *pack);

/**
 * @brief 同步接收一个 LDSP_PACKET 包
 * @param port 接收使用的串口
 * @param ldsp_pack
 * @retval 0: 成功
 */
int UartLdspSyncRecv(uint8_t port, LDSP_PACKET *ldsp_pack);

int UartLdspSyncDone(void);

/* ------------------------- 异步串口  ------------------------------------------ */

/**
 * @brief 异步ldsp协议串口初始化
 * @param config: UART_LDSP_INIT_CONFIG
 * @retval  0：初始化成功
 * @retval -1：初始化失败
 */
int UartLdspAsyncInit(UART_LDSP_INIT_CONFIG *config);

/**
 * @brief 异步发送一个 LDSP_PACKET 包
 * @param pack
 * @retval  0：发送成功
 * @retval -1：发送失败
 */
int UartLdspAsyncSend(SEND_LDSP_PACKET *pack);

/**
 * @brief 用于接收到对应包时调用注册的回调函数，在HookProcessTick中调用即可
 * @param None
 * @retval -1: 失败
 */
int UartLdspAsyncRecvTick(void);

int UartLdspAsyncDone(void);

/* ------------------------- 其它的一些接口  ------------------------------------------ */

/**
 * @brief 打印 ldsp_packet 的内容
 * @param ldsp_pack: 需要打印的包
 * @retval None
 */
void LdspDumpPacket(LDSP_PACKET ldsp_pack);

/**
 * @brief 注册想要接收到的 ldsp 控制信息
 * @param uart_ldsp_regist
 * @retval  0：注册成功
 * @retval -1：注册失败
 */
int UartLdspAsyncRegist(UART_LDSP_REGIST *uart_ldsp_regist);

/**
 * @brief 注销想要接收到的 ldsp 控制信息
 * @param uart_ldsp_regist
 * @retval  0：注销成功
 * @retval -1：注销失败
 */
int UartLdspAsyncLogout(UART_LDSP_REGIST *uart_ldsp_regist);

#endif // __VSP_PDU_H__
