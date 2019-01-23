/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * misc_board.c: Misc settings for GX8008_BT_SSD_V1.0 board
 *
 */

#include <string.h>
#include <common.h>
#include <errno.h>
#include <misc_regs.h>

#include <driver/audio_out.h>
#include <driver/audio_mic.h>
#include <driver/audio_ref.h>

#include <driver/misc.h>
#include <driver/padmux.h>
#include <driver/led_aw9523b.h>
#include <driver/uart.h>
#include <driver/irr.h>
#include <driver/gpio.h>
#include <driver/irq.h>
#include <vsp_context.h>
#include <vsp_buffer.h>
#include <vsp_plc_event.h>
#include <driver/spi_flash.h>
#include <driver/delay.h>
#include <driver/sw_fifo.h>

#define BT_CODE_ADDR_START 0x200000
#define BT_FLASH_LEN 253

//=================================================================================================
// The table is for GX8008
static const PADMUX_PAD_CONFIG _pad_configs[] = {
/*   id| func // function0  | function1 | function2   | function3  | function4 */
    //{ 1, 1},  // POWERDOWN  |*PD1PORT01 |
    { 2, 0},  //*UART0RX    | PD1PORT02 |
    { 3, 0},  //*UART0TX    | PD1PORT03 |
    //{ 4, 1},  //*OTPAVDDEN  | PD1PORT04 |
    //{ 5, 3},  // SDBGTDI    | DDBGTDI   | SNDBGTDI    |*PD1PORT05
    //{ 6, 3},  // SDBGTDO    | DDBGTDO   | SNDBGTDO    |*PD1PORT06
    //{ 7, 4},  // SDBGTMS    | DDBGTMS   | SNDBGTMS    |*PCM1INBCLK | PD1PORT07
    //{ 8, 4},  // SDBGTCK    | DDBGTCK   | SNDBGTCK    |*PCM1INLRCK | PD1PORT08
    //{ 9, 4},  // SDBGTRST   | DDBGTRST  | SNBGTRST    |*PCM1INDAT0 | PD1PORT09
    {14, 1},  // PCMOUTMCLK |*DUARTTX   | SNUARTTX    | PD1PORT14
    {15, 0},  //*PCMOUTDAT0 | SPDIF     | PD1PORT15
    {16, 0},  //*PCMOUTLRCK | PD1PORT16
    {17, 0},  //*PCMOUTBCLK | PD1PORT17
    {28, 0},  //*SDA1       | PD1PORT28
    {29, 0},  //*SCL1       | PD1PORT29
    {31, 2},  // PCM0INDAT0 | *PDMDAT2   |*PD1PORT31
    {32, 2},  // PCM0INMCLK | *PDMDAT1   |*PD1PORT32
    {33, 3},  // PCM0INLRCK | *PDMDAT0   | PCM0OUTLRCK |*PD1PORT33
    {34, 3},  // PCM0INBCLK | *PDMCLK    | PCM0OUTBCLK |*PD1PORT34
};

void BoardInit(void)
{
    int table_size = ARRAY_SIZE(_pad_configs);

    PadMuxInit(_pad_configs, table_size);

    for (int i = 0; i < table_size; i++) {
        int pad_function = PadMuxGetFunction(_pad_configs[i].pad_id);
        if (pad_function != _pad_configs[i].pad_function)
            printf("Fail to setup Pad %d, should be %d, but %d!\n",
                   _pad_configs[i].pad_id,
                   _pad_configs[i].pad_function, pad_function);
    }

    PadMuxDumpRegs();
}

void BoardDone(void)
{

}

//-------------------------------------------------------------------------------------------------

void BoardSuspend(void)
{

}

void BoardResume(void)
{

}

//=================================================================================================
// LED
/*
static struct {
    LED_COLOR     led_color[CONFIG_BOARD_LED_NUM];
    LED_LIGHT     led_light[CONFIG_BOARD_LED_NUM];
    unsigned char phy_index[CONFIG_BOARD_LED_NUM];
} s_led_info;
*/
//-------------------------------------------------------------------------------------------------

int LedInit(void)
{
    LedAW9523BInit();
    return 0;
}

int LedSetPixel(unsigned int index, LED_PIXEL pixel)
{
    LED_COLOR rgb;
    rgb.r = pixel.bits.r;
    rgb.g = pixel.bits.g;
    rgb.b = pixel.bits.b;
    LedAW9523BSetColor(index, rgb);
    return 0;
}

int LedFlush()
{
    return 0;
}

int LedDone(void)
{
    return 0;
}

//=================================================================================================
// PLC EVENT
typedef enum {
    TYPE_GENERAL = 0,
    TYPE_BT,
    TYPE_8008,
} UART_COMMAND_TYPE;

typedef enum {
    GENERAL_ACK = 0,

    //command id
    NOTIFY_WAKEUP_STATE = 0,
    NOTIFY_MUSIC_STATE,
    NOTIFY_CALLING_STATE,
    NOTIFY_OPUS_PCM_DATA,
    NOTIFY_ORIGIN_PCM_DATA,
    NOTIFY_PCM_DATA_END,
    NOTIFY_MTC_TEST_RESULT,
} UART_COMMAND_ID;

typedef enum {
    WAKE_UP = 0,

    //music state
    MUSIC_PLAY = 0,
    MUSIC_PAUSE,
    MUSIC_NEXT,
    MUSIC_PREV,
    VOLUME_UP,
    VOLUME_DOWN,

    //phone state
    PHONE_ANSWER = 0,
    PHONE_REJECT,
    SWITCH_TO_PHONE,
    SWITCH_TO_BT,
} UART_COMMAND_NOTIFY_STATE;

typedef enum {
    //command result
    COMMAND_SUCCESS = 0,
    UNKNOWN_TYPE_ID,
    UNKNOWN_COMMAND_ID,
    BAD_PARAMETER,
    COMMAND_FAILED,
} UART_COMMAND_RESULT;

typedef struct {
    unsigned char magicNumber[2];
    unsigned char totalLength;
    unsigned char ocf;
    unsigned char ogf;
    unsigned char startByte;
    unsigned char payloadLength;
    unsigned char typeID;
    unsigned char commandID;
    unsigned char commandData[5];
} UART_COMMAND_PACKET_RX;

typedef struct {
    unsigned char magicNumber[3];
    unsigned char totalLength;
    unsigned char ocf;
    unsigned char ogf;
    unsigned char startByte;
    unsigned char payloadLength;
    unsigned char typeID;
    unsigned char commandID;
    unsigned char commandData[5];
} UART_COMMAND_PACKET_TX;

//=================================================================================================
static char s_btState = -1;             //0: bluetooth connect;1: bt connected，ble unconnected;2:ble connected，bt unconnected; 3:bt,ble connected;
static char s_callingState = -1;        //0: Incoming call; 1: connected; 2: Has missed Calls; 3: call ended; 4:VR SIRI
static char s_musicState = -1;          //0: pause; 1: play
static char s_micState = -1;            //0: disable recording; 1: enable recording
static char s_ledState = -1;            //led state, default;
static char s_mtcFlag = 0;              //MTC;
//=================================================================================================
static char _UartSendMessage(UART_COMMAND_PACKET_TX *ptx, unsigned char len)
{
    for (int i = 0; i < len; i++)
        UartPut((int)*(((char *)ptx) + i));

    return 0;
}

static unsigned char _UartCheckSumCalc(unsigned char *buff, int length)
{
    unsigned char sum = 0;
    for (int i = 0; i < length; i++)
        sum = sum + buff[i];

    return (0x100-sum) & 0xFF;
}

static char _UartSendAck(UART_COMMAND_TYPE type, UART_COMMAND_ID id, UART_COMMAND_RESULT result, UART_COMMAND_ID idOfCommand)
{
    UART_COMMAND_PACKET_TX txBuff = {
        .magicNumber   = {0x01, 0x00, 0xfc},
        .totalLength   = 0x09,
        .ocf           = 0xff,
        .ogf           = 0x08,
        .startByte     = 0x55,
        .payloadLength = 0x04
    };
    txBuff.typeID = type;
    txBuff.commandID = id;
    txBuff.commandData[0] = result;
    txBuff.commandData[1] = idOfCommand;
    txBuff.commandData[2] = _UartCheckSumCalc(&(txBuff.payloadLength), txBuff.payloadLength + 1);
    _UartSendMessage(&txBuff, txBuff.totalLength + 4);

    return 0;
}

static char _UartWork(unsigned char *buff)
{
    UART_COMMAND_PACKET_RX *pCommandPacket = (UART_COMMAND_PACKET_RX *)buff;
    switch (pCommandPacket->commandID) {
        case 0x00:
        {
            s_btState = pCommandPacket->commandData[0];
            _UartSendAck(TYPE_GENERAL, GENERAL_ACK, COMMAND_SUCCESS, pCommandPacket->commandID);
            break;
        }
        case 0x03:
        {
            s_callingState = pCommandPacket->commandData[0];
            _UartSendAck(TYPE_GENERAL, GENERAL_ACK, COMMAND_SUCCESS, pCommandPacket->commandID);
            break;
        }
        case 0x06:
        {
            s_musicState = pCommandPacket->commandData[0];
            _UartSendAck(TYPE_GENERAL, GENERAL_ACK, COMMAND_SUCCESS, pCommandPacket->commandID);
            break;
        }
        case 0x07:
        {
            s_micState = pCommandPacket->commandData[0];
            _UartSendAck(TYPE_GENERAL, GENERAL_ACK, COMMAND_SUCCESS, pCommandPacket->commandID);
            break;
        }
        case 0x09:
        {
            _UartSendAck(TYPE_GENERAL, GENERAL_ACK, COMMAND_SUCCESS, pCommandPacket->commandID);
            break;
        }
        case 0x0C:
        {
            s_ledState = pCommandPacket->commandData[0];
            _UartSendAck(TYPE_GENERAL, GENERAL_ACK, COMMAND_SUCCESS, pCommandPacket->commandID);
            break;
        }
        case 0x0f:
        {
            s_mtcFlag = 1;
            break;
        }
        default:
            break;
    }

    return 0;
}

static char _UartGetPacket(void)
{
    unsigned char datalen      = UartGetUsedRxFifoLen();
    unsigned char workbuff[14] = {0};

    if (datalen > 10) {
        while (datalen > 0) {
            unsigned char headCheck = UartGet();
            --datalen;
            if (headCheck == 0x04) {
                workbuff[0] = headCheck;
                headCheck = UartGet();
                --datalen;
                if (headCheck == 0xFF) {
                    workbuff[1] = headCheck;
                    workbuff[2] = UartGet(); // get packet length;
                    if (workbuff[2] < 12)
                        UartRead((char *)&workbuff[3], (unsigned int)workbuff[2]);
                    else
                        return -1;

                    datalen = 0;
                    UART_COMMAND_PACKET_RX *pCommandPacket = (UART_COMMAND_PACKET_RX *)workbuff;
                    if (_UartCheckSumCalc(&(pCommandPacket->payloadLength), pCommandPacket->payloadLength + 1) == pCommandPacket->commandData[1])
                        _UartWork(workbuff);
                }
            }
        }
    }

    return 0;
}

static char _UartSendCommand(UART_COMMAND_ID cmd, UART_COMMAND_NOTIFY_STATE data)
{
    UART_COMMAND_PACKET_TX txBuff = {
        .magicNumber    = {0x01, 0x00, 0xfc},
        .totalLength    = 0x08,
        .ocf            = 0xff,
        .ogf            = 0x08,
        .startByte      = 0x55,
        .payloadLength  = 0x03,
        .typeID         = 0x02
    };
    txBuff.commandID = cmd;
    txBuff.commandData[0] = data;
    txBuff.commandData[1] = _UartCheckSumCalc(&txBuff.payloadLength, txBuff.payloadLength + 1);
    _UartSendMessage(&txBuff, txBuff.totalLength + 4);

    return 0;
}

static char _UartSendWavEnd(void)
{
    UART_COMMAND_PACKET_TX txBuff = {
        .magicNumber    = {0x01, 0x00, 0xfc},
        .totalLength    = 0x07,
        .ocf            = 0xff,
        .ogf            = 0x08,
        .startByte      = 0x55,
        .payloadLength  = 0x02,
        .typeID         = 0x02,
        .commandID      = 0x05
    };
    txBuff.commandData[0] = _UartCheckSumCalc(&txBuff.payloadLength, txBuff.payloadLength + 1);
    _UartSendMessage(&txBuff, txBuff.totalLength + 4);

    return 0;
}

/*
 * for 360
 *
static char _UartSendWavPacket(char *outbuff, int packetSize, char packetNum)
{
    unsigned char tempChecksum = 0;
    UART_COMMAND_PACKET_TX txBuff = {
        .magicNumber    = {0x01, 0x00, 0xfc},
        .totalLength    = 0xf8,
        .ocf            = 0xff,
        .ogf            = 0x08,
        .startByte      = 0x55,
        .payloadLength  = 0xf5,
        .typeID         = 0x02,
        .commandID      = 0x04,
    };
    txBuff.totalLength = packetSize + 8;
    txBuff.payloadLength = packetSize + 5;
    txBuff.commandData[0] = 0x00;
    txBuff.commandData[1] = packetNum;
    tempChecksum = _UartCheckSumCalc(&txBuff.payloadLength, 5);
    tempChecksum += _UartCheckSumCalc((unsigned char *)outbuff, (int)packetNum);

    _UartSendMessage(&txBuff, 12);
    for (int i = 0; i < packetNum; i++)
        UartPut((int)outbuff[i]);
    UartPut(tempChecksum);

    return 0;
}
*/

static char _UartSendTotalWav(char *outbuff)
{
    UART_COMMAND_PACKET_TX txBuff = {
        .magicNumber    = {0x01, 0x00, 0xfc},
        .totalLength    = 0xff,
        .ocf            = 0xff,
        .ogf            = 0xff,
        .startByte      = 0x55,
        .payloadLength  = 0xff,
        .typeID         = 0x02,
        .commandID      = 0x04
    };
    _UartSendMessage(&txBuff, 10);
    for (int i = 0; i < 1024; i++)
        UartPut((int)outbuff[i]);

    return 0;
}

/*
 *  TODO: for speex
 *
static char _UartSendSpeexTest(char *outbuff)
{
    UART_COMMAND_PACKET_TX txBuff = {
        .magicNumber    = {0x01, 0x00, 0xfc},
        .totalLength    = 0xff,
        .ocf            = 0xff,
        .ogf            = 0x08,
        .startByte      = 0x55,
        .payloadLength  = 0xff,
        .typeID         = 0x02,
        .commandID      = 0x03
    };
    txBuff.totalLength = 42 + 6;
    _UartSendMessage(&txBuff, 10);
    for (int i = 0; i < 42; i++)
        UartPut((int)outbuff[i]);

    return 0;
}

static char _UartSendRest(void)
{
    UART_COMMAND_PACKET_TX txBuff = {
        .magicNumber    = {0x01, 0x00, 0xfc},
        .totalLength    = 0x08,
        .ocf            = 0xff,
        .ogf            = 0x08,
        .startByte      = 0x55,
        .payloadLength  = 0x03,
        .typeID         = 0x02,
        .commandID      = 0x07,
        .commandData[0] = 0x00,
        .commandData[1] = 0xf4
    };
    _UartSendMessage(&txBuff, 12);

    return 0;
}
*/
//=================================================================================================
// Board Event Process
int BoardProcessInit(void)
{
    return 0;
}

int BoardProcessLed(unsigned char event_id)
{
    return 0;
}

int BoardProcessUart(unsigned char event_id) {
    static unsigned int send_wav_flag = 0;
    static unsigned int index = 0;
    static int vad_send_count_down = 0;
    switch(event_id) {
        case 104:
            //_UartSendRest();
            //_UartUpdateBlueToothChip();//write bk3266 test;
            break;
        case 106:
            _UartSendCommand(NOTIFY_MUSIC_STATE, VOLUME_UP);
            break;
        case 107:
            _UartSendCommand(NOTIFY_MUSIC_STATE, VOLUME_DOWN);
            break;
        case 110:
            _UartSendCommand(NOTIFY_MUSIC_STATE, MUSIC_PAUSE);
            break;
        case 111:
            _UartSendCommand(NOTIFY_MUSIC_STATE, MUSIC_PLAY);
            break;
        case 112:
            _UartSendCommand(NOTIFY_MUSIC_STATE, MUSIC_NEXT);
            break;
        case 113:
            _UartSendCommand(NOTIFY_MUSIC_STATE, MUSIC_PREV);
            break;
        case 114:
            _UartSendCommand(NOTIFY_CALLING_STATE, PHONE_ANSWER);
            break;
        case 115:
            _UartSendCommand(NOTIFY_CALLING_STATE, PHONE_REJECT);
            break;
        case 100:
            _UartSendCommand(NOTIFY_WAKEUP_STATE, WAKE_UP);
            send_wav_flag = 1;
            index = 0;
        case DSP_PROCESS_DONE_EVENT_ID: // event : DSP callback
            {
                if (send_wav_flag == 0 && s_callingState != 1) break;
                //if (_micState != 1 ) break; //for 360;
                VSP_CONTEXT *ctx_buffer;
                unsigned int ctx_size;
                if (s_callingState == 1 && index == 0) {
                    unsigned int max = 0;
                    for (int i = 0; i < CONFIG_VSP_SRAM_CONTEXT_NUM; i++) {
                        VspGetSRAMContext(i, &ctx_buffer, &ctx_size);
                        if (ctx_buffer->ctx_index > max) max = ctx_buffer->ctx_index;
                    }
                    VspGetSRAMContext(max, &ctx_buffer, &ctx_size);
                    index = max + 1;
                } else if (index) {
                    VspGetSRAMContext(index, &ctx_buffer, &ctx_size);
                    index ++;
                } else
                      break;
                /*else {
                    int tmp_flag = 1;
                    while (tmp_flag) {
                        VspGetSRAMContext(index, &ctx_buffer, &ctx_size);
                        index ++;
                        if (ctx_buffer->kws == 101 || ctx_buffer->kws == 100) {
                            index = ctx_buffer->ctx_index;
                            tmp_flag = 0;
                        }
                    }
                }
                char num = 0;
                for (unsigned int size = 0; size < ctx_header->out_buffer_size; size += 128,num++){
                    if (size + 128  > ctx_header->out_buffer_size)
                        break;
                    _uartSendWavPacket((char *)(source_addr + size), 128 ,num);
                }*/  //for 360;
                unsigned int source_addr = (unsigned int)DEV_TO_MCU(ctx_buffer->out_buffer);
                _UartSendTotalWav((char *)(source_addr));
                if ((s_callingState == 0) && (ctx_buffer->vad == 0)) {
                    vad_send_count_down ++;
                }
                if (vad_send_count_down == 20) {
                    vad_send_count_down = 0;
                    index = 0;
                    _UartSendWavEnd();
                    send_wav_flag = 0;
                }
                break;
            }
        default:
            break;
    }

    return 0;
}

int BoardProcessIrr(unsigned char event_id)
{
    if (event_id) {
        switch(event_id) {
            case 100:
                IrrSendCode(0x12, 0x34); //wake up
                break;
            case 106:
                IrrSendCode(0x12, 0x35); //volume up
                break;
            case 107:
                IrrSendCode(0x12, 0x36); //volume down
                break;
            case 110:
                IrrSendCode(0x12, 0x37); //pause
                break;
            case 111:
                IrrSendCode(0x12, 0x38); //play
                break;
            case 112:
                IrrSendCode(0x12, 0x39); //prev
                break;
            case 113:
                IrrSendCode(0x12, 0x3A); //next
                break;
            case 114:
                IrrSendCode(0x12, 0x3B); //answer the phone
                break;
            case 115:
                IrrSendCode(0x12, 0x3C); //ring off
                break;
            default:
                break;
        }
    }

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
        UartPut(buff[i]);
}

static void _CleanBTFlash4K(unsigned char addr[4])
{
    char head[8] = {0x1, 0xe0, 0xfc, 0xff, 0xf4, 0x05, 0x00, 0x0b};
    for (int i = 0; i < 8; i++)
        UartPut(head[i]);
    for (int i = 0; i < 4; i++)
        UartPut(addr[i]);
}

static void _WriteBTFlash4K(unsigned char addr[4], unsigned char *data)
{
    char head[8] = {0x01, 0xe0, 0xfc, 0xff, 0xf4, 0x05, 0x10, 0x07};
    for (int i = 0; i < 8; i++)
        UartPut(head[i]);
    for (int i = 0; i < 4; i++)
        UartPut(addr[i]);
    for (int i = 0; i < 4096; i++)
        UartPut(data[i]);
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
                UartRead(inbuff, 14);
                if (_WriteModeAckCheck(inbuff, stage, addr))
                    state = 0;
            }
            break;
        }
        case 0x01: {
            if (UartGetUsedRxFifoLen() >= 8) {
                UartRead(inbuff, 8);
                if (_WriteModeAckCheck(inbuff, stage, addr))
                    state = 1;
            }
            break;
        }
        case 0x02: {
            if (UartGetUsedRxFifoLen() >= 15) {
                UartRead(inbuff, 15);
                if (_WriteModeAckCheck(inbuff, stage, addr))
                    state = 2;
                }
            break;
        }
        case 0x03: {
            if (UartGetUsedRxFifoLen() >= 15) {
                UartRead(inbuff, 15);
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

//=================================================================================================
int BoardProcessTick(void)
{
    _UartGetPacket();

    return 0;
}

