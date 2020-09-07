/* Voice Signal Preprocess
 * Copyright (C) 2001-2019 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_hook_arc_hb1688.c
 *
 */

#include <stdio.h>
#include <string.h>
#include <ArcLib.h>
#include <base_addr.h>
#include <vsp_context.h>

#include "vsp_hook.h"
#include "driver/uart.h"
#include "driver/audio_mic.h"
#include "driver/spi_flash.h"
#include "driver/delay.h"

#include "../vsp_buffer.h"
#include "../common/vsp_plc_event.h"
#include "../common/vsp_vpa.h"

#define LOG_TAG "[HOOK]"

#define HB1688_STORAGE_OFFSET USER_STORAGE_OFFSET

#ifndef FLASH_BLOCK_SIZE
#define FLASH_BLOCK_SIZE 64*1024
#endif

#define DATA_LEN 255
#define IRR_DATA_LEN 208

typedef enum {
    ARC_CMD_OPEN_AIRCONDITIONER,
    ARC_CMD_CLOSE_AIRCONDITIONER,
    ARC_CMD_SET_TMP,
    ARC_CMD_TMP_HIGHER,
    ARC_CMD_TMP_LOWER,
    ARC_CMD_HEAT_MODE,
    ARC_CMD_COOL_MODE,
    ARC_CMD_FAN_MODE,
    ARC_CMD_AUTO_MODE,
    ARC_CMD_HIGH_WIND,
    ARC_CMD_MIDDLE_WIND,
    ARC_CMD_LOW_WIND,
    ARC_CMD_AUTO_WIND,
    ARC_CMD_WIND_UP,
    ARC_CMD_WIND_DOWN,
    ARC_CMD_OPEN_LEFT_RIGHT_WIND,
    ARC_CMD_OPEN_UP_DOWN_WIND,
    ARC_CMD_CLOSE_LEFT_RIGHT_WIND,
    ARC_CMD_CLOSE_UP_DOWN_WIND,
    ARC_CMD_CLEAN_WET,
    ARC_CMD_SUPPORT_HOT,
    ARC_CMD_CANCEL_HOT
} ARC_CMD;

// data info
#define IR_HEAD                 0x16
#define IR_VERSION_CMD          0x08
#define IR_VERSION_SUCCESS      0x88
#define IR_VERSION_FAIL         0xc8
#define ARC_SEND_CMD            0x0d
#define ARC_SEND_SUCCESS        0x8d
#define ARC_SEND_FAIL           0xcd
#define ARC_LEARN_CMD           0x0c
#define ARC_LEARN_SUCCESS       0x8c
#define ARC_LEARN_FAIL          0xcc
#define URC_SEND_CMD            0x07
#define URC_SEND_SUCCESS        0x87
#define URC_SEND_FAIL           0xc7
#define URC_LEARN_CMD           0x06
#define URC_LEARN_SUCCESS       0x86
#define URC_LEARN_FAIL          0xc6
#define IR_TAIL                 0x08

#define MSG_PORT UART_PORT0
#define MSG_BAUDRATE 19200

unsigned char ArcIRdataBuff[240];

static unsigned char send_buf[DATA_LEN] = {0};
static unsigned char recv_buf[DATA_LEN] = {0};
static unsigned int group_number[10] = {0xffff};
static unsigned int s_group_number = 0xffff;
static PLC_EVENT plc_event;

//=================================================================================================
static void EnableIrrChip(void)
{
    char enable = 0x00;
    UartSendByte(MSG_PORT, enable);
}

static int GetCheckSum(unsigned char *buf)
{
    int data_sum = 0;
    int len = buf[2];

    for (int i = 0; i < len+3; i++)
        data_sum += buf[i];

    return data_sum % 256;
}

static void ShowBuff(unsigned char *buf)
{
    printf("cmd = %x\n", buf[1]);
    printf("len = %d\n", buf[2]);
    for(int i=0; i<buf[2]; i++)
        printf("data[%d] = 0x%x\n", i, buf[i+3]);
}

static void UartSendIrrData(unsigned char *buf)
{
    EnableIrrChip();
    UartSyncSendBuffer(MSG_PORT, buf, buf[2]+5);
}

//=================================================================================================
//irr
static void StateVarInit(void)
{
    ADR_VAR[0] = ARC_MODE_COOL;
    ADR_VAR[1] = 9;
    ADR_VAR[2] = 0;
    ADR_VAR[3] = ARC_FANDIR_1;
    ADR_VAR[4] = ARC_AFANDIR_1;
    ADR_VAR[5] = ARC_MFANDIR_1;
    ADR_VAR[7] = 0;
    ADR_VAR[8] = 0;
    ADR_VAR[9] = ARC_NO_KEY;
    ADR_VAR[10] = 0;
    ADR_VAR[12] = ARC_T3_NOTIME;
}

int IrrArcSendCMD(ARC_CMD cmd, void *arg)
{
    memset(send_buf, 0, DATA_LEN);

    send_buf[0] = IR_HEAD;
    send_buf[1] = ARC_SEND_CMD;
    send_buf[2] = IRR_DATA_LEN;
    if (s_group_number == 0xffffffff) {
        printf("no airconditioner matched\n");
        return -1;
    }
    if (cmd == ARC_CMD_OPEN_AIRCONDITIONER) {
        ADR_VAR[9] = 0;
        ADR_VAR[10] &= SYSFLAG_LIGHT;
        ADR_VAR[10] |= 1 << ADSF_POWER;
    } else if (cmd == ARC_CMD_SET_TMP) {
        int tmp = *((int *)arg) - 16;
        printf("set tmp ------> %d\n", tmp + 16);
        if (tmp >= 0 && tmp <= 16) {
            if (ADR_VAR[1] > tmp)
                ADR_VAR[9] = ARC_KEY_TDOWN;
            else
                ADR_VAR[9] = ARC_KEY_TUP;
            ADR_VAR[1] = tmp;
        }
    } else if (cmd == ARC_CMD_CLOSE_AIRCONDITIONER) {
        ADR_VAR[9] = 0;
        ADR_VAR[10] &= SYSFLAG_LIGHT;
    } else if (cmd == ARC_CMD_TMP_HIGHER) {
        if (ADR_VAR[1] < ARC_TMP_H)
            ADR_VAR[1]++;
        ADR_VAR[9] = ARC_KEY_TUP;
    } else if (cmd == ARC_CMD_TMP_LOWER) {
        if (ADR_VAR[1] > ARC_TMP_L)
            ADR_VAR[1]--;
        ADR_VAR[9] = ARC_KEY_TDOWN;
    } else if (cmd == ARC_CMD_HEAT_MODE) {
        ADR_VAR[0] = ARC_MODE_HEAT;
        ADR_VAR[9] = ARC_KEY_MODE;
    } else if (cmd == ARC_CMD_AUTO_MODE) {
        ADR_VAR[0] = ARC_MODE_AUTO;
        ADR_VAR[9] = ARC_KEY_MODE;
    } else if (cmd == ARC_CMD_COOL_MODE) {
        ADR_VAR[0] = ARC_MODE_COOL;
    } else if (cmd == ARC_CMD_HIGH_WIND) {
        ADR_VAR[2] = ARC_FANLEV_4;
        ADR_VAR[9] = ARC_KEY_FANLEV;
    } else if (cmd == ARC_CMD_MIDDLE_WIND) {
        ADR_VAR[2] = ARC_FANLEV_3;
        ADR_VAR[9] = ARC_KEY_FANLEV;
    } else if (cmd == ARC_CMD_LOW_WIND) {
        ADR_VAR[2] = ARC_FANLEV_2;
        ADR_VAR[9] = ARC_KEY_FANLEV;
    } else if (cmd == ARC_CMD_AUTO_WIND) {
        ADR_VAR[2] = ARC_FANLEV_1;
        ADR_VAR[9] = ARC_KEY_FANLEV;
    } else if (cmd == ARC_CMD_WIND_UP) {
        if (ADR_VAR[2] < ARC_FANLEV_4)
            ADR_VAR[2]++;
        ADR_VAR[9] = ARC_KEY_FANLEV;
    } else if (cmd == ARC_CMD_WIND_DOWN) {
        if (ADR_VAR[2] > ARC_FANLEV_1)
            ADR_VAR[2]--;
        ADR_VAR[9] = ARC_KEY_FANLEV;
    } else if (cmd == ARC_CMD_OPEN_LEFT_RIGHT_WIND) {
        ADR_VAR[4] = ARC_AFANDIR_2;
        ADR_VAR[3] = ADR_VAR[4];
        ADR_VAR[9] = ARC_KEY_AFANDIR;
    } else if (cmd == ARC_CMD_OPEN_UP_DOWN_WIND) {
        ADR_VAR[5] = ARC_MFANDIR_2;
        ADR_VAR[3] = ADR_VAR[5];
        ADR_VAR[9] = ARC_KEY_MFANDIR;
    } else if (cmd == ARC_CMD_CLOSE_LEFT_RIGHT_WIND) {
        ADR_VAR[4] = ARC_AFANDIR_1;
        ADR_VAR[3] = ADR_VAR[4];
        ADR_VAR[9] = ARC_KEY_AFANDIR;
    } else if (cmd == ARC_CMD_CLOSE_UP_DOWN_WIND) {
        ADR_VAR[5] = ARC_AFANDIR_1;
        ADR_VAR[3] = ADR_VAR[5];
        ADR_VAR[9] = ARC_KEY_MFANDIR;
    } else if (cmd == ARC_CMD_CLEAN_WET) {
        ADR_VAR[0] = ARC_MODE_DHMD;
        ADR_VAR[9] = ARC_KEY_MODE;
    }else if (cmd == ARC_CMD_FAN_MODE) {
        ADR_VAR[0] = ARC_MODE_FAN;
        ADR_VAR[9] = ARC_KEY_MODE;
    } else if (cmd == ARC_CMD_SUPPORT_HOT) {
        ADR_VAR[10] |= 1 << ADSF_HEAT;
        ADR_VAR[9] = ARC_KEY_HEAT;
    } else if (cmd == ARC_CMD_CANCEL_HOT) {
        ADR_VAR[10] |= ~(1 << ADSF_HEAT);
        ADR_VAR[9] = ARC_KEY_HEAT;
    } else {
        return -1;
    }

    printf("ARC s_gronp_number --> %u\n", s_group_number);
    Read_ARC_IR_Data((int)s_group_number, ADR_VAR, HB1688);
    memcpy(send_buf + 3, ArcIRdataBuff, IRR_DATA_LEN);
    for (int i = 0; i < IRR_DATA_LEN; i++) {
        if (ArcIRdataBuff[i] != 0)
            break;
        if (i + 1 == IRR_DATA_LEN)
            return -1;
    }

    send_buf[3 + IRR_DATA_LEN] = GetCheckSum(send_buf);
    send_buf[4 + IRR_DATA_LEN] = IR_TAIL;

    UartSendIrrData(send_buf);
    return 0;
}


static int IrrArcMatch(void)
{
    memset(send_buf, 0, DATA_LEN);

    send_buf[0] = IR_HEAD;
    send_buf[1] = ARC_LEARN_CMD;
    send_buf[2] = 0;
    send_buf[3] = GetCheckSum(send_buf);
    send_buf[4] = IR_TAIL;

    UartSendIrrData(send_buf);
    return 0;
}

static int IrrGetVersion(void)
{
    memset(send_buf, 0, DATA_LEN);
    send_buf[0] = IR_HEAD;
    send_buf[1] = IR_VERSION_CMD;
    send_buf[2] = 0;
    send_buf[3] = GetCheckSum(send_buf);
    send_buf[4] = IR_TAIL;

    UartSendIrrData(send_buf);
    return 0;
}

// Halt DSP to disable flash access
static void _HaltDsp(void)
{
    AudioInDone();
    VspSuspendVpa();
}

// Copy from vsp_mode_plc.c
static int _PlcAudioInRecordCallback(int frame_index, void *priv)
{
    if (frame_index > CONFIG_VSP_PLC_CONTEXT_OFFSET_BETWEEN_MIC_AND_REF) {
        VSP_CONTEXT *ctx_addr;
        unsigned int ctx_size;
        unsigned context_index = frame_index - (CONFIG_VSP_PLC_CONTEXT_OFFSET_BETWEEN_MIC_AND_REF + 1);
        VspGetSRAMContext(context_index, &ctx_addr, &ctx_size);

        ctx_addr->mic_mask      = AudioInGetMicEnable();
        ctx_addr->ref_mask      = 0xFFFF;
        ctx_addr->frame_index   = context_index * CONFIG_VSP_FRAME_NUM_PER_CONTEXT;
        ctx_addr->ctx_index     = context_index;
        ctx_addr->vad           = 0;
        ctx_addr->kws           = 0;
        ctx_addr->mic_gain      = AudioInGetMicGain();
        ctx_addr->ref_gain      = AudioInGetRefGain();
        ctx_addr->direction     = -1;

        // Send a context to DSP
        VSP_MSG_MCU_DSP message;
        message.header.type = VMT_MD_PROCESS;

        PLC_STATUS plc_status = {.vpa_mode = PLC_STATUS_VPA_ACTIVE};
        VspGetPlcStatus(PST_SWITCH_VPA_MODE, &plc_status);
        if (plc_status.vpa_mode == PLC_STATUS_VPA_TALKING) {
            message.header.param = VSP_PROCESS_TALKING;
        } else if (plc_status.vpa_mode == PLC_STATUS_VPA_ACTIVE) {
            message.header.param = VSP_PROCESS_ACTIVE;
        }

        message.header.magic = context_index;
        message.header.size = sizeof(VMB_MD_PROCESS) / sizeof(unsigned int);
        message.process.context_addr = (void *)MCU_TO_DEV(ctx_addr);
        message.process.context_size = ctx_size;
        DspPostVspMessage((unsigned int *)&message, message.header.size + 1);
    }

    return 0;
}

// Resume DSP
static void _ResumeDsp(void)
{
    VspResumeVpa();
    // Retart Audio In
    AUDIO_IN_CONFIG audio_in_config;
    VspGetSRAMAudioInConfig(&audio_in_config);
    audio_in_config.record_callback = _PlcAudioInRecordCallback;
    if (AudioInInit(&audio_in_config, 0)) {
        printf(LOG_TAG"Failed to initialize the Audio In Device!\n");
    }
}

static int FlashSaveGroupNumber(unsigned int group_number)
{
    _HaltDsp();
    gx_disable_irq();

    if (SpiFlashInit(NULL, 0) != 0) {
        printf(LOG_TAG"Flash init error!\n");
        return 1;
    }

    SpiFlashErase(HB1688_STORAGE_OFFSET, FLASH_BLOCK_SIZE);
    SpiFlashWrite(HB1688_STORAGE_OFFSET, (unsigned char *)&group_number, sizeof(unsigned int));

    gx_enable_irq();
    _ResumeDsp();

    return 0;
}

static int FlashGetGroupNumber(unsigned int *group_number)
{
    if (SpiFlashInit(NULL, 0) != 0) {
        printf(LOG_TAG"Flash init error!\n");
        return 1;
    }

    SpiFlashRead(HB1688_STORAGE_OFFSET, (unsigned char *)group_number, sizeof(unsigned int));

    printf("group_number --- %u\n", *group_number);
    if (*group_number == 0xffff || *group_number == 0xffffffff) {
        printf("[*] no airconditioner in flash!!!\n");
    }

    return 0;
}

//=================================================================================================
// Hook Event Process
static int _UartGetIrrPacket(void)
{
    unsigned char *buff = recv_buf;
    unsigned char ch = 0;
    while (UartTryRecvByte(MSG_PORT, &ch) == 0)
    {
        if (ch == IR_HEAD)
        {
            buff[0] = ch;
            buff[1] = UartRecvByte(MSG_PORT);
            buff[2] = UartRecvByte(MSG_PORT);
            for (int i = 0; i < buff[2]+2; i++)
                buff[i + 3] = UartRecvByte(MSG_PORT);
            int len = recv_buf[2];
            if (GetCheckSum(recv_buf)==recv_buf[len+3] && buff[len+4]==IR_TAIL) {
                return 0;
            }
            else {
                printf("checksum = %x, sum = %x", GetCheckSum(recv_buf), recv_buf[len+3]);
                return -1;
            }
        }
    }
    return -1;
}

static int set_tmp = 0;
static int _HookProcessUart(unsigned int event_id)
{
    printf(LOG_TAG "event_id = %u\n", event_id);
    switch (event_id) {
    case 100: /* 空调小宝 */
        IrrGetVersion();
        break;
    case 101: /* 匹配空调 */
        IrrArcMatch();
        break;
    case 102: /* 退出匹配 */
        break;
    case 103: /* 使用指南 */
        break;
    case 104: /* 打开空调 */
        IrrArcSendCMD(ARC_CMD_OPEN_AIRCONDITIONER, NULL);
        break;
    case 143: /* 关闭空调 */
        IrrArcSendCMD(ARC_CMD_CLOSE_AIRCONDITIONER, NULL);
        break;
    case 105: /* 静音模式 */
        break;
    case 106: /* 取消静音 */
        break;
    case 107: /* 制冷模式 */
        IrrArcSendCMD(ARC_CMD_COOL_MODE, NULL);
        break;
    case 108: /* 加热模式 */
        IrrArcSendCMD(ARC_CMD_HEAT_MODE, NULL);
        break;
    case 109: /* 送风模式 */
        IrrArcSendCMD(ARC_CMD_FAN_MODE, NULL);
        break;
    case 110: /* 除湿模式 */
        IrrArcSendCMD(ARC_CMD_CLEAN_WET, NULL);
        break;
    case 111: /* 自动模式 */
        IrrArcSendCMD(ARC_CMD_AUTO_MODE, NULL);
        break;
    case 112: /* 高风速 */
        IrrArcSendCMD(ARC_CMD_HIGH_WIND, NULL);
        break;
    case 113: /* 中风速 */
        IrrArcSendCMD(ARC_CMD_MIDDLE_WIND, NULL);
        break;
    case 114: /* 低风速 */
        IrrArcSendCMD(ARC_CMD_LOW_WIND, NULL);
        break;
    case 128: /* 十六度 */
        set_tmp = 16;
        IrrArcSendCMD(ARC_CMD_SET_TMP, (void *)&set_tmp);
        break;
    case 129: /* 十七度 */
        set_tmp = 17;
        IrrArcSendCMD(ARC_CMD_SET_TMP, (void *)&set_tmp);
        break;
    case 130: /* 十八度 */
        set_tmp = 18;
        IrrArcSendCMD(ARC_CMD_SET_TMP, (void *)&set_tmp);
        break;
    case 131: /* 十九度 */
        set_tmp = 19;
        IrrArcSendCMD(ARC_CMD_SET_TMP, (void *)&set_tmp);
        break;
    case 132: /* 二十度 */
        set_tmp = 20;
        IrrArcSendCMD(ARC_CMD_SET_TMP, (void *)&set_tmp);
        break;
    case 133: /* 二十一度 */
        set_tmp = 21;
        IrrArcSendCMD(ARC_CMD_SET_TMP, (void *)&set_tmp);
        break;
    case 134: /* 二十二度 */
        set_tmp = 22;
        IrrArcSendCMD(ARC_CMD_SET_TMP, (void *)&set_tmp);
        break;
    case 135: /* 二十三度 */
        set_tmp = 23;
        IrrArcSendCMD(ARC_CMD_SET_TMP, (void *)&set_tmp);
        break;
    case 136: /* 二十四度 */
        set_tmp = 24;
        IrrArcSendCMD(ARC_CMD_SET_TMP, (void *)&set_tmp);
        break;
    case 137: /* 二十五度 */
        set_tmp = 25;
        IrrArcSendCMD(ARC_CMD_SET_TMP, (void *)&set_tmp);
        break;
    case 138: /* 二十六度 */
        set_tmp = 26;
        IrrArcSendCMD(ARC_CMD_SET_TMP, (void *)&set_tmp);
        break;
    case 139: /* 二十七度 */
        set_tmp = 27;
        IrrArcSendCMD(ARC_CMD_SET_TMP, (void *)&set_tmp);
        break;
    case 140: /* 二十八度 */
        set_tmp = 28;
        IrrArcSendCMD(ARC_CMD_SET_TMP, (void *)&set_tmp);
        break;
    case 141: /* 二十九度 */
        set_tmp = 29;
        IrrArcSendCMD(ARC_CMD_SET_TMP, (void *)&set_tmp);
        break;
    case 142: /* 三十度 */
        set_tmp = 30;
        IrrArcSendCMD(ARC_CMD_SET_TMP, (void *)&set_tmp);
        break;
    default:
        break;
    }
    return 0;
}

int HookProcessInit(void)
{
    printf (LOG_TAG" init [arc hb1688]\n");
    UartInit(MSG_PORT, MSG_BAUDRATE);
    StateVarInit();
    ArcLibInit();
    FlashGetGroupNumber(&s_group_number);

    return 0;
}

int HookEventResponse(PLC_EVENT plc_event)
{
    if (plc_event.event_id < 100) return 0;
    _HookProcessUart(plc_event.event_id);
    return 0;
}

int HookProcessTick(void)
{

    if (!_UartGetIrrPacket()) {
        unsigned char irr_data[IRR_DATA_LEN] = {0};

        ShowBuff(recv_buf);
        switch (recv_buf[1]) {
            case IR_VERSION_FAIL:
            case ARC_SEND_FAIL:
            case URC_SEND_FAIL:
                printf("IRR RESULT::FAIL!\n");
                break;
            case IR_VERSION_SUCCESS:
                printf("IRR VERSION::%2.2x%2.2x\n", recv_buf[3], recv_buf[4]);
                break;
            case ARC_SEND_SUCCESS:
            case URC_SEND_SUCCESS:
                printf("IRR DATA SEND::SUCCESS!\n");
                break;
            case URC_LEARN_FAIL:
                printf("IRR URC_LEARN_FAIL!\n");
                break;
            case ARC_LEARN_FAIL:
                plc_event.event_id = 257;
                VspTriggerPlcEvent(plc_event);
                printf("IRR ARC_LEARN_FAIL!\n");
                break;
            case URC_LEARN_SUCCESS:
                break;
            case ARC_LEARN_SUCCESS:
                memcpy(irr_data, recv_buf+3, IRR_DATA_LEN);
                Arc_Identification((unsigned char *)irr_data, group_number, HB1688);
                printf("group num = %u\n", group_number[0]);
                if (group_number[0] != 0xffff) {
                    printf("IRR MATCH::SUCCESS!\n");
                    s_group_number = group_number[0];
                    FlashSaveGroupNumber(s_group_number);
                    plc_event.event_id = 256;
                    VspTriggerPlcEvent(plc_event);
                } else {
                    printf("no airconditioner matched\n");
                    plc_event.event_id = 258;
                    VspTriggerPlcEvent(plc_event);
                }
                break;
            default:
                break;
        }
    }
    return 0;
}
