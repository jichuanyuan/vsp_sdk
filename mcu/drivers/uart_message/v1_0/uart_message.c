/* Voice Signal Preprocess
 * Copyright (C) 2001-2019 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * misc_board.c: Misc settings for GX8008_BT_SSD_V1.0 board
 *
 */

#include <string.h>
#include <common.h>
#include <errno.h>
#include <misc_regs.h>


#include <driver/misc.h>
#include <driver/uart.h>
#include <driver/gpio.h>
#include <driver/delay.h>
#include <driver/sw_fifo.h>
#include <driver/imageinfo.h>
#include <driver/otp.h>
#include <driver/uart_message.h>

typedef struct {
    unsigned char magic_number[2];
    unsigned char total_length;
    unsigned char ocf;
    unsigned char ogf;
    unsigned char start_byte;
    unsigned char payload_length;
    unsigned char type_id;
    unsigned char command_id;
    unsigned char command_data[32];
} UART_COMMAND_PACKET_RX;

typedef struct {
    unsigned char magic_number[3];
    unsigned char total_length;
    unsigned char ocf;
    unsigned char ogf;
    unsigned char start_byte;
    unsigned char payload_length;
    unsigned char type_id;
    unsigned char command_id;
    unsigned char command_data[32];
} UART_COMMAND_PACKET_TX;


//=================================================================================================
static UART_COMMAND_PACKET_RX s_command_packet;

//=================================================================================================
static unsigned char _UartCalcCheckSum(unsigned char *buff, int length)
{
    unsigned char sum = 0;
    for (int i = 0; i < length; i++)
        sum = sum + buff[i];

    return (0x100-sum) & 0xFF;
}

static char _UartSendMessage(UART_COMMAND_PACKET_TX *ptx, unsigned char len)
{
    for (int i = 0; i < len; i++)
        UartSendByte(UART_PORT0, (int)*(((char *)ptx) + i));

    return 0;
}

char UartGetPacket(void)
{
    unsigned char *buff = (unsigned char *)&s_command_packet;
    unsigned char ch = 0;
    while (UartTryRecvByte(UART_PORT0, &ch) == 0) {
        if (ch == 0x04) {
            buff[0] = ch;
            ch = UartRecvByte(UART_PORT0);
            if (ch == 0xff) {
                buff[1] = ch;
                buff[2] = UartRecvByte(UART_PORT0);
                if (buff[2] <= (sizeof(s_command_packet.command_data)+6))
                    for (int i = 0; i < buff[2]; i++) buff[i + 3] = UartRecvByte(UART_PORT0);
                else
                    return -1;
                
                UART_COMMAND_PACKET_RX *pCommandPacket = (UART_COMMAND_PACKET_RX *)buff;
                if (_UartCalcCheckSum(&(pCommandPacket->payload_length), pCommandPacket->payload_length + 1) == pCommandPacket->command_data[pCommandPacket->payload_length-2])
                    return 0;
            }
        }
    }

    return -1;
}

char UartSendCommand(UART_COMMAND_ID cmd, UART_COMMAND_ACTION data)
{
    UART_COMMAND_PACKET_TX tx_buff = {
        .magic_number    = {0x42, 0x75, 0x78},
        .total_length    = 0x08,
        .ocf            = 0xff,
        .ogf            = 0x08,
        .start_byte      = 0x55,
        .payload_length  = 0x03,
        .type_id         = 0x02
    };
    tx_buff.command_id = cmd;
    tx_buff.command_data[0] = data;
    tx_buff.command_data[1] = _UartCalcCheckSum(&tx_buff.payload_length, tx_buff.payload_length + 1);
    _UartSendMessage(&tx_buff, tx_buff.total_length + 4);

    return 0;
}

char UartSendWavEnd(void)
{
    UART_COMMAND_PACKET_TX tx_buff = {
        .magic_number    = {0x42, 0x75, 0x78},
        .total_length    = 0x07,
        .ocf            = 0xff,
        .ogf            = 0x08,
        .start_byte      = 0x55,
        .payload_length  = 0x02,
        .type_id         = 0x02,
        .command_id      = 0x05
    };
    tx_buff.command_data[0] = _UartCalcCheckSum(&tx_buff.payload_length, tx_buff.payload_length + 1);
    _UartSendMessage(&tx_buff, tx_buff.total_length + 4);

    return 0;
}

static void _GetImageinfoVersion(unsigned char *image_info, unsigned char len)
{
    uint32_t version;

    if (len < 3) return;
    ImageInfoGetImageVersion(&version);
    if (version != 0xFFFFFFFF) {
        image_info[0] = (version>>16) & 0xFF;
        image_info[1] = (version>>8) & 0xFF;
        image_info[2] = (version) & 0xFF;
    }
    else {
        // Default version 1.0.0
        image_info[0] = 1;
        image_info[1] = 0;
        image_info[2] = 0;
    }

    if (len < (3+OTP_CHIP_NAME_LENGTH)) return;
    OtpGetChipName((char *)image_info+3, OTP_CHIP_NAME_LENGTH);
}

char UartSendImageinfo(void)
{
    UART_COMMAND_PACKET_TX tx_buff = {
        .magic_number    = {0x42, 0x75, 0x78},
        .total_length    = 0x00,
        .ocf             = 0xff,
        .ogf             = 0x08,
        .start_byte      = 0x55,
        .payload_length  = 0x00,
        .type_id         = 0x02,
        .command_id      = UCI_NOTIFY_TX_IMAGEINFO
    };
    unsigned char image_info[3+OTP_CHIP_NAME_LENGTH] = {0};
    unsigned char temp_checksum = 0;

    _GetImageinfoVersion(image_info, sizeof(image_info));
    tx_buff.total_length = sizeof(image_info) + 6;
    tx_buff.payload_length = sizeof(image_info) + 2;
    temp_checksum = _UartCalcCheckSum(&tx_buff.payload_length, 3);
    temp_checksum += _UartCalcCheckSum(image_info, sizeof(image_info));

    _UartSendMessage(&tx_buff, 10);
    for (int i = 0; i < sizeof(image_info); i++)
        UartSendByte(UART_PORT0, (int)image_info[i]);
    UartSendByte(UART_PORT0, (int) temp_checksum);

    return 0;
}

char UartSendPrepareBurnBtResult(unsigned char res)
{
    UART_COMMAND_PACKET_TX tx_buff = {
        .magic_number    = {0x42, 0x75, 0x78},
        .total_length    = 0x00,
        .ocf             = 0xff,
        .ogf             = 0x08,
        .start_byte      = 0x55,
        .payload_length  = 0x00,
        .type_id         = 0x02,
        .command_id      = UCI_NOTIFY_TX_PREPARE_BURN_BT
    };
    unsigned char temp_checksum = 0;

    tx_buff.total_length = sizeof(res) + 6;
    tx_buff.payload_length = sizeof(res) + 2;
    temp_checksum = _UartCalcCheckSum(&tx_buff.payload_length, 3);
    temp_checksum += _UartCalcCheckSum(&res, sizeof(res));

    _UartSendMessage(&tx_buff, 10);
    UartSendByte(UART_PORT0, (int)res);
    UartSendByte(UART_PORT0, (int) temp_checksum);

    return 0;
}

char UartSendWav(char *outbuff, unsigned int outbuff_length)
{
    UART_COMMAND_PACKET_TX tx_buff = {
        .magic_number    = {0x42, 0x75, 0x78},
        .total_length    = 0xff,
        .ocf            = 0xff,
        .ogf            = 0xff,
        .start_byte      = 0x55,
        .payload_length  = 0xff,
        .type_id         = 0x02,
        .command_id      = 0x04
    };
    _UartSendMessage(&tx_buff, 10);
    for (int i = 0; i < outbuff_length; i++)
        UartSendByte(UART_PORT0, (int)outbuff[i]);

    return 0;
}

int UartGetCommandID(void)
{
    return (int)s_command_packet.command_id;
}

int UartGetCommandState(void)
{
    return (int)s_command_packet.command_data[0];
}

unsigned char *UartGetCommandData(void)
{
    return s_command_packet.command_data;
}

char UartSendCompressedAudio(char *outbuff, char length)
{
    UART_COMMAND_PACKET_TX tx_buff = {
        .magic_number    = {0x42, 0x75, 0x78},
        .total_length    = 0x00,
        .ocf             = 0xff,
        .ogf             = 0x08,
        .start_byte      = 0x55,
        .payload_length  = 0x00,
        .type_id         = 0x02,
        .command_id      = 0x03
    };
    tx_buff.total_length = length + 6;
    tx_buff.payload_length = length + 2;
    char temp_checksum = _UartCalcCheckSum(&tx_buff.payload_length, 3);
    temp_checksum += _UartCalcCheckSum((unsigned char *)outbuff, length);
    _UartSendMessage(&tx_buff, 10);
    for (int i = 0; i < length; i++)
        UartSendByte(UART_PORT0, (int)outbuff[i]);
    UartSendByte(UART_PORT0, (int) temp_checksum);

    return 0;
}

//=================================================================================================
/*
 *  mcu load fw from mcu_flash to bluetooth_flash
 *
static void _StayInRomBT(void)
{
    char buff[6] = {0x01, 0xe0, 0xfc, 0x02, 0xaa, 0x55};
    for (int i = 0; i < 6; i++)
        UartSendByte(UART_PORT0, buff[i]);
}

static void _CleanBTFlash4K(unsigned char addr[4])
{
    char head[8] = {0x1, 0xe0, 0xfc, 0xff, 0xf4, 0x05, 0x00, 0x0b};
    for (int i = 0; i < 8; i++)
        UartSendByte(UART_PORT0, head[i]);
    for (int i = 0; i < 4; i++)
        UartSendByte(UART_PORT0, addr[i]);
}

static void _WriteBTFlash4K(unsigned char addr[4], unsigned char *data)
{
    char head[8] = {0x01, 0xe0, 0xfc, 0xff, 0xf4, 0x05, 0x10, 0x07};
    for (int i = 0; i < 8; i++)
        UartSendByte(UART_PORT0, head[i]);
    for (int i = 0; i < 4; i++)
        UartSendByte(UART_PORT0, addr[i]);
    for (int i = 0; i < 4096; i++)
        UartSendByte(UART_PORT0, data[i]);
}

static char _WriteModeAckCheck(char *inbuff, char state, unsigned char *addr)
{
    switch(state) {
        case 0x01: {// Check acknowledge :  "set writemode successed" ,from bluetooth chip's
            if (inbuff[0] == 0x04 && inbuff[1] == 0x0e && inbuff[2] == 0x05 &&
                inbuff[3] == 0x01 && inbuff[4] == 0xe0 && inbuff[5] == 0xfc &&
                inbuff[6] == 0xaa && inbuff[7] == 0x55)
                return 1;
            else
                return 0;

            break;
        }
        case 0x02: {// Check acknowledge :  "clean 4k flash successed" ,from bluetooth chip's
            if (inbuff[0] == 0x04 && inbuff[1] == 0x0e && inbuff[2] == 0xff &&
                inbuff[3] == 0x01 && inbuff[4] == 0xe0 && inbuff[5] == 0xfc &&
                inbuff[6] == 0xf4 && inbuff[7] == 0x06 && inbuff[8] == 0x00 &&
                inbuff[9] == 0x0b && inbuff[10] == 0x00 && inbuff[11] == addr[0] &&
                inbuff[12] == addr[1] && inbuff[13] == addr[2] && inbuff[14] == addr[3])
                return 1;
            else
                return 0;

            break;
        }
        case 0x03: {// Check acknowledge :  "write 4k flash successed" ,from bluetooth chip's
            if (inbuff[0] == 0x04 && inbuff[1] == 0x0e && inbuff[2] == 0xff &&
                inbuff[3] == 0x01 && inbuff[4] == 0xe0 && inbuff[5] == 0xfc &&
                inbuff[6] == 0xf4 && inbuff[7] == 0x06 && inbuff[8] == 0x00 &&
                inbuff[9] == 0x07 && inbuff[10] == 0x00 && inbuff[11] == addr[0] &&
                inbuff[12] == addr[1] && inbuff[13] == addr[2] && inbuff[14] == addr[3])
                return 1;
            else
                return 0;

            break;
        }
        default:

            return 0;
    }
}

static char _WriteModeUartGet(char stage, unsigned char addr[4])
{
    char inbuff[20] = {0};
    char state = -1;
    switch(stage) {
        case 0x00: {
            if (UartGetUsedRxFifoLen() >= 14) {
                UartRecvBuffer(inbuff, 14);
                if (_WriteModeAckCheck(inbuff, stage, addr))
                    state = 0;
            }
            break;
        }
        case 0x01: {
            if (UartGetUsedRxFifoLen() >= 8) {
                UartRecvBuffer(inbuff, 8);
                if (_WriteModeAckCheck(inbuff, stage, addr))
                    state = 1;
            }
            break;
        }
        case 0x02: {
            if (UartGetUsedRxFifoLen() >= 15) {
                UartRecvBuffer(inbuff, 15);
                if (_WriteModeAckCheck(inbuff, stage, addr))
                    state = 2;
                }
            break;
        }
        case 0x03: {
            if (UartGetUsedRxFifoLen() >= 15) {
                UartRecvBuffer(inbuff, 15);
                if (_WriteModeAckCheck(inbuff, stage, addr))
                    state = 3;
            }
            break;
        }
    }

    return state;
}

extern void serial_init_port(int baudrate);
static char _UartUpdateBlueToothChip(void)
{
    char tmp_flag = 1;
    unsigned char addr[4] = {0x00, 0x00, 0x00, 0x00};
    int overtime_cnt = 0;
    int btCodeAddr = 0x200000;
    LED_PIXEL ledWriteMode = {
        .bits = {2,0,0,0}
    };
    LED_PIXEL ledWrong = {
        .bits = {0,0,2,0}
    };
    LED_PIXEL ledFinish = {
        .bits = {0,2,0,0}
    };

    gx_disable_irq();
    LedSetPixel(0, ledWriteMode);
    serial_init_port(115200);
    //write mode
    while (tmp_flag) {
        _StayInRomBT();
        mdelay(5);
        overtime_cnt++;
        if (_WriteModeUartGet(0x01, addr) == 1)
            tmp_flag = 0;
        if (overtime_cnt > 2000) {
            LedSetPixel(0, ledWrong);
            while (1) {
                // TODO : Time out
            };
        }
    }
    //clean bluetooth flash
    tmp_flag = 1;
    overtime_cnt = 0;
    for (int i = 0; i < 256; i++) {
        _CleanBTFlash4K(addr);
        while (tmp_flag) {
            overtime_cnt++;
            mdelay(5);
            if (_WriteModeUartGet(0x02, addr) == 2)
                tmp_flag = 0;
            if (overtime_cnt > 2000) {
                LedSetPixel(0, ledWrong);
                while (1) {
                    // TODO : Time out
                };
            }
        }
        tmp_flag = 1;
        overtime_cnt = 0;
        addr[1] += 0x10;
        if (addr[1] == 0x00) {
            addr[2] += 0x01;
        }
    }
    //write bluetooth flash
    tmp_flag = 1;
    overtime_cnt = 0;
    btCodeAddr = BT_CODE_ADDR_START;
    addr[0] = 0x00;
    addr[1] = 0x00;
    addr[2] = 0x00;
    addr[3] = 0x00;
    for (int i = 0; i < BT_FLASH_LEN; i++) {
        unsigned char btUpdateData[4096];
        if (SpiFlashRead(btCodeAddr, btUpdateData, 4096) == -1) {
            LedSetPixel(0, ledWrong);
            while (1) {
                // TODO : Time out
            };
        }
        _WriteBTFlash4K(addr, btUpdateData);
        while (tmp_flag) {
            overtime_cnt++;
            mdelay(5);
            if (_WriteModeUartGet(0x03, addr) == 3)
                tmp_flag = 0;
            if (overtime_cnt > 2000) {
                LedSetPixel(0, ledWrong);
                while (1) {
                    // TODO : Time out
                };
            }
        }
        tmp_flag = 1;
        overtime_cnt = 0;
        addr[1] += 0x10;
        btCodeAddr += 0x1000;
        if (addr[1] == 0x00)
            addr[0] += 0x01;
    }

    tmp_flag = 1;
    LedSetPixel(0, ledFinish);
    while(tmp_flag) {
        mdelay(10);
        if (overtime_cnt++ > 1000)
            tmp_flag = 0;
    }

    return 0;
}
*/


