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

#include <driver/audio_out.h>
#include <driver/audio_mic.h>
#include <driver/audio_ref.h>

#include <driver/misc.h>
#include <driver/padmux.h>
#include <driver/led_aw9523b.h>
#include <driver/irr.h>
#include <driver/gpio.h>

#include <driver/uart_message.h>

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


#define DSP_PROCESS_DONE_EVENT_ID     (98)  // Used to notify board to send wav to bluetooth

//=================================================================================================
static int s_connect_state = -1;                  //0: bluetooth connect;1: bt connected，ble unconnected;2:ble connected，bt unconnected; 3:bt,ble connected;
static int s_wav_stream_state = 0;                //0:stop wav stream; 1:start pcm wav stream;2:start opus wav stream;
static int s_music_state = -1;                    //0: pause; 1: play
static int s_led_state = -1;                      //led state, default;
static int s_mtc_flag = 0;                        //MTC;
//=================================================================================================

static char _UartGetState(void)
{
    switch (UartGetCommandID()) {
        case UCI_NOTIFY_RX_CONNECT_STATE:
        {
            s_connect_state = UartGetCommandState();
            break;
        }
        case UCI_NOTIFY_RX_WAV_STREAM_STATE:
        {
            s_wav_stream_state = UartGetCommandState();
            break;
        }
        case UCI_NOTIFY_RX_MUSIC_STATE:
        {
            s_music_state = UartGetCommandState();
            break;
        }
        case UCI_NOTIFY_RX_LED_STATE:
        {
           s_led_state = UartGetCommandState();
            break;
        }
        case UCI_NOTIFY_RX_MTC_STATE:
        {
            s_mtc_flag = UartGetCommandState();
            break;
        }
        default:
            break;
    }

    return 0;
}

int BoardProcessUartSendWav(char *wav_addr, unsigned int wav_length)
{
    return UartSendWav(wav_addr, wav_length);
}


int BoardProcessUartSendWavEnd(void)
{
    return UartSendWavEnd();
}

int BoardProcessUartSendOpusData(char *data_addr, unsigned int data_length)
{
    return UartSendCompressedAudio(data_addr, data_length);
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
    static unsigned int send_wav_flag = 0;
    static unsigned int index = 0;
    switch(event_id) {
        case 105:
            UartSendCommand(UCI_NOTIFY_TX_MUSIC_STATE, UCA_VOLUME_UP);
            break;
        case 106:
            UartSendCommand(UCI_NOTIFY_TX_MUSIC_STATE, UCA_VOLUME_DOWN);
            break;
        case 103:
            UartSendCommand(UCI_NOTIFY_TX_MUSIC_STATE, UCA_MUSIC_PAUSE);
            break;
        case 104:
            UartSendCommand(UCI_NOTIFY_TX_MUSIC_STATE, UCA_MUSIC_PLAY);
            break;
        case 113:
            UartSendCommand(UCI_NOTIFY_TX_MUSIC_STATE, UCA_MUSIC_NEXT);
            break;
        case 112:
            UartSendCommand(UCI_NOTIFY_TX_MUSIC_STATE, UCA_MUSIC_PREV);
            break;
        case 114:
            UartSendCommand(UCI_NOTIFY_TX_CALLING_STATE, UCA_PHONE_ANSWER);
            break;
        case 115:
            UartSendCommand(UCI_NOTIFY_TX_CALLING_STATE, UCA_PHONE_REJECT);
            break;
        case 101:
        case 100:
            UartSendCommand(UCI_NOTIFY_TX_WAKEUP_STATE, UCA_WAKE_UP);
            //s_wav_stream_state = 1;
            index = 0;
        case DSP_PROCESS_DONE_EVENT_ID: // event : DSP callback
            {
                if (s_wav_stream_state == 1) {
                    send_wav_flag = 1;
                    return UPR_SEND_WAV;
                } else if (s_wav_stream_state == 2) {
                    send_wav_flag = 1;
                    return UPR_SEND_OPUS_DATA;
                } else if (send_wav_flag) {
                    send_wav_flag = 0;
                    return UPR_SEND_WAV_END;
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
int BoardProcessTick(void)
{

    if (UartGetPacket() == 0) {
        _UartGetState();
    }

    return 0;
}

//=================================================================================================
int BoardGetTalkingStatus(void)
{
    if (1 == s_wav_stream_state) return 1;
    else return 0;
}

