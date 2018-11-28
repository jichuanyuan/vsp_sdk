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

#include <driver/misc.h>
#include <driver/padmux.h>
#include <driver/led_aw9523b.h>
#include <driver/uart.h>
#include <driver/irr.h>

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
    {14, 2},  // PCMOUTMCLK |*DUARTTX   | SNUARTTX    | PD1PORT14
    {15, 0},  //*PCMOUTDAT0 | SPDIF     | PD1PORT15
    {16, 0},  //*PCMOUTLRCK | PD1PORT16
    {17, 0},  //*PCMOUTBCLK | PD1PORT17
    {28, 0},  //*SDA1       | PD1PORT28
    {29, 0},  //*SCL1       | PD1PORT29
    //{31, 2},  // PCM0INDAT0 | *PDMDAT2   |*PD1PORT31
    //{32, 2},  // PCM0INMCLK | *PDMDAT1   |*PD1PORT32
    //{33, 3},  // PCM0INLRCK | *PDMDAT0   | PCM0OUTLRCK |*PD1PORT33
    //{34, 3},  // PCM0INBCLK | *PDMCLK    | PCM0OUTBCLK |*PD1PORT34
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

/*static struct {
    LED_COLOR     led_color[CONFIG_BOARD_LED_NUM];
    LED_LIGHT     led_light[CONFIG_BOARD_LED_NUM];
    unsigned char phy_index[CONFIG_BOARD_LED_NUM];
} s_led_info;*/

//-------------------------------------------------------------------------------------------------

int LedInit(void)
{
    /*LedIS31FL3236AInit(1, 0x3c);

    memset(&s_led_info, 0, sizeof(s_led_info));
    for (int i = 0; i < CONFIG_BOARD_LED_NUM; i++) {
        s_led_info.phy_index[i] = CONFIG_BOARD_LED_NUM - i - 1;
        LedIS31FL3236ASetSwitch(i, LED_SWITCH_ON);
    }*/
    return 0;
}

int LedSetPixel(unsigned int index, LED_PIXEL pixel)
{
    /*s_led_info.led_color[s_led_info.phy_index[index]].r = pixel.bits.r;
    s_led_info.led_color[s_led_info.phy_index[index]].g = pixel.bits.g;
    s_led_info.led_color[s_led_info.phy_index[index]].b = pixel.bits.b;
    s_led_info.led_light[s_led_info.phy_index[index]] = (pixel.bits.a >> 5) & 0x6;*/
    return 0;
}

int LedFlush(void)
{
    /*LedIS31FL3236ASetColors(0, CONFIG_BOARD_LED_NUM, s_led_info.led_color);
    LedIS31FL3236ASetLights(0, CONFIG_BOARD_LED_NUM, s_led_info.led_light);*/
    LED_COLOR rgb[3] = {
        {255,0,0},
        {0,255,0},
        {0,0,255}
    };
    LedAW9523BInit();
    for(int i = 0; i < 3; i++)
    {
        LedAW9523BSetColor(i,rgb[i]);
    }
    return 0;
}

int LedDone(void)
{
    /*for (int i = 0; i < CONFIG_BOARD_LED_NUM; i++)
        LedIS31FL3236ASetSwitch(i, LED_SWITCH_OFF);*/
    return 0;
}

//=================================================================================================
// PLC EVENT

enum{
    Notify_wakeup_state = 0,
    Notify_music_state,
    Notify_calling_state,
    Notify_opus_pcm_data,
    Notify_origin_pcm_data,
    Notify_pcm_data_end,
    Notify_mtc_test_result,
};

enum {
    musicPlay = 0,
    musicPause,
    musicNext,
    musicPrev
};

enum {
    phoneHangup = 0,
    phoneReject,
    swtichToPhone,
    switchToBT
};

enum {
    success8008 = 0,
    unknownTypeID,
    unknownCommandID,
    badParameter,
    commandFailed
};

enum {
    generalAck = 0,
    ackGetVersion
};

static char _uartSendCommand(int id,int data);
static int _uartSendAck(int type,int id,int result,int idOfCommand);
static int _uartGetPacket(void);
static char _uartSendWavTest(void);
static char _uartSendRest(void);

static int _uartCmdHeaderCheck(char *buff)
{
    if (0x04 == buff[0] && 0xFF == buff[1] && 0xff == buff[3] &&
        0x0A == buff[4])
        return buff[2];
    else return 0;
}

static char _checkSumCalc(int *buff,int length)
{
    int i;
    int sum = 0;
    for(i = 0;i < length;i++)
        sum = sum + buff[i];
    return (0x100-sum)&0xFF;
}

static int _uartGetPacket(void)
{
    char cheader,cbuff;
    int inbuff[20];
    int i = 0;
    int length;
    if (0x04 == cheader )
    {
        UartPut(0x24);
        UartTryGet(&cheader);
        if (0xFF == cheader);
        {
            UartPut(0x25);
            UartTryGet(&cheader);
            length = cheader - 2;
            UartTryGet(&cheader);
            UartTryGet(&cheader);
            for(i = 0;i < length;i++)
            {
                UartTryGet(&cbuff);
                inbuff[i] = cbuff;
            }
            if (_checkSumCalc(&inbuff[1],inbuff[1]) == inbuff[length -1])
            {
                _uartSendAck(0x02,inbuff[2],0x00,inbuff[3]);
                return 0;
            }
        }
    }
    return -1;
}

static int _uartSendAck(int type,int id,int result,int idOfCommand)
{
    int buff[13] = {
        0x01,0x00,0xfc,0x09,
        0xff,0x08,0x55,0x04,
        0x02,0x00,0x00,0x00,0x00};
    int i;
    buff[8] = type;
    buff[9] = id;
    buff[10] = result;
    buff[11] = idOfCommand;
    buff[12] = _checkSumCalc(&buff[7],5);

    for(i = 0;i < 13;i++) UartPut(buff[i]);
    return 0;
}

static char _uartSendCommand(int id,int data)
{
    int buff[12] = {
        0x01,0x00,0xfc,0x08,
        0xff,0x08,0x55,0x03,
        0x02,0x00,0x00,0x00};
    int i;
    buff[9] = id & 0xff;
    buff[10] = data & 0xff;
    buff[11] = _checkSumCalc(&buff[7],4);
    for(i=0;i < 12;i++) UartPut(buff[i]);
    //while(_uartGetAck()) {}
    return 0;
}

static int _uartSendWavEnd(void)
{
    int buff[11] = {
        0x01,0x00,0xfc,0x07,
        0xff,0x08,0x55,0x02,
        0x02,0x05,0x00};
    int i;
    buff[10] = _checkSumCalc(&buff[7],3);
    for(i = 0;i < 11;i++)
        UartPut(buff[i]);
    return 0;
}

static char _uartSendWavPacket(int *outbuff,int packetNum)
{
    int buff[] = {
        0x01,0x00,0xfc,0x00,
        0xff,0x08,0x55,0xA5,
        0x02,0x04,0x00,0x01};
    int i;
    buff[11] = packetNum;
    for(i = 0;i < 160;i++) buff[i+12] = outbuff[i];
    buff[172] = _checkSumCalc(&buff[8],164);
    for(i = 0;i < 173;i++) UartPut(buff[i]);
    return 0;
}
static char _uartSendWavTest(void)
{
    int buff[173] = {
        0x01,0x00,0xfc,0xA7,
        0xff,0x08,0x55,0xA5,
        0x02,0x04,0x00,0x01};
    int i;
    for(i = 0;i < 160;i++) buff[i+12] = i;
    buff[172] = _checkSumCalc(&buff[8],164);
    for(i = 0;i < 173;i++) UartPut(buff[i]);
    return 0;
}
static char _uartSendRest(void)
{
    int buff[10] = {
        0x01,0x00,0xfc,0x08,
        0x55,0x03,0x02,0x07,
        0x00,0xf4
    };
    int i;
    for(i = 0;i < 10;i++) UartPut(buff[i]);
    return 0;
}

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
    switch(event_id){
        case 113:
            _uartSendCommand(Notify_music_state,musicPlay);
            break;
        case 109:
            _uartSendCommand(Notify_music_state,musicPause);
            break;
        case 110:
            _uartSendCommand(Notify_music_state,musicPlay);
            break;
        case 111:
            _uartSendCommand(Notify_music_state,musicPrev);
            break;
        case 112:
            _uartSendCommand(Notify_music_state,musicNext);
            break;
        case 103:
            _uartSendWavTest();
            _uartSendCommand(Notify_calling_state,phoneHangup);
            break;
        case 104:
            _uartSendCommand(Notify_calling_state,phoneReject);
            break;
        default:
            break;
    }

    return 0;
}

int BoardProcessIrr(unsigned char event_id)
{
    if (event_id) {
        switch(event_id) {
            case 113:
                IrrSendCode(0x12,0x34); //你好小乐
                break;
            case 105:
                IrrSendCode(0x12,0x35); //增大音量
                break;
            case 106:
                IrrSendCode(0x12,0x36); //减小音量
                break;
            case 109:
                IrrSendCode(0x12,0x37); //暂停播放
                break;
            case 110:
                IrrSendCode(0x12,0x38); //继续播放
                break;
            case 111:
                IrrSendCode(0x12,0x39); //上一首
                break;
            case 112:
                IrrSendCode(0x12,0x3A); //下一首
                break;
            default:
                break;
        }
    }
    return 0;
}

int BoardProcessTick(void)
{
    _uartGetPacket();

    return 0;
}

