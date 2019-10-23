/* Voice Signal Preprocess
 * Copyright (C) 2001-2019 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_mode_factory.c: VSP Factory mode
 *
 */

#include <autoconf.h>

#include <stdio.h>
#include <string.h>
#include <base_addr.h>

#include <driver/audio_mic.h>
#include <driver/audio_ref.h>
#include <driver/audio_out.h>
#include <driver/cpu.h>
#include <driver/dsp.h>
#include <driver/delay.h>
#include <driver/misc.h>
#include <driver/uart.h>
#include <driver/usb_gadget.h>
#include <driver/uart_message.h>
#include <driver/otp.h>
#include <driver/oem.h>

#include "common/vsp_vpa.h"

#include "vsp_mode.h"
#include "vsp_buffer.h"
#include "vsp_mode_factory_wav.h"

#define MUSIC_BUFFER ((const short *)vsp_mode_factory_speaker_test_wav_buffer)
#define MUSIC_LENGTH ((vsp_mode_factory_speaker_test_wav_buffer_len - 48)  / 1024 * 1024)

#define FACTORY_TEST_MIC_PREFORMANCE_MAX_COUNT  (CONFIG_VSP_VPA_FACTORY_SIGNAL_SHIFT_TIME + 10)
#define FACTORY_TEST_MIC_CONSISTENCY_THRESHOLD  6

#define LOG_TAG "[Factory]"

//=================================================================================================

typedef void (*VSP_FACTORY_INIT_FUNC)(void);
typedef void (*VSP_FACTORY_DONE_FUNC)(void);
typedef void (*VSP_FACTORY_PROC_FUNC)(void);
typedef struct {
    char *name;
    unsigned char tag;
    VSP_FACTORY_INIT_FUNC init;
    VSP_FACTORY_DONE_FUNC done;
    VSP_FACTORY_PROC_FUNC function;
} VSP_FACTORY_TEST_SUITE;

typedef struct {
    int level;     // The dB of amplitude
    int amplitude; // The signal of amplitude
    int frequency; // The frequency at maximum energy
    int snr;       // The snr of the microphone board
} VSP_FACTORY_MIC_PERFORMANCE;

//=================================================================================================

static void _TestLedInit(void)
{
    printf (LOG_TAG"Test Led Init\n");
    LedInit();
}

static void _TestLedFunction(void)
{
    printf (LOG_TAG"Test Led Function\n");
    LED_PIXEL led_pixel;
    led_pixel.value = 0xffff;
    LedSetPixel(0, led_pixel);
    mdelay(400);

    led_pixel.value = 0xff00ff;
    LedSetPixel(0, led_pixel);
    mdelay(400);

    led_pixel.value = 0xff0000ff;
    LedSetPixel(0, led_pixel);
    mdelay(400);
}

static void _TestLedDone(void)
{
    printf (LOG_TAG"Test Led Done\n\n\n");
    LedDone();
}

//-------------------------------------------------------------------------------------------------

static int _TestMicAudioInRecordCallback(int frame_index, void *priv)
{
    // Delay a frame to make sure REF is fullfilled or algorithm may visit data across context
    if (frame_index > 0) {
        VSP_CONTEXT *ctx_addr;
        unsigned int ctx_size;
        unsigned context_index = frame_index - 1; // prev_context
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
        message.header.param = VSP_PROCESS_ACTIVE;
        message.header.magic = context_index;
        message.header.size = sizeof(VMB_MD_PROCESS) / sizeof(unsigned int);
        message.process.context_addr = (void *)MCU_TO_DEV(ctx_addr);
        message.process.context_size = ctx_size;

        DspPostVspMessage((unsigned int *)&message, message.header.size + 1);
    }

    return 0;
}

static int g_context_index = 0; // Record the number of context has been  processed
static int _TestMicDspCallback(volatile VSP_MSG_DSP_MCU *request, void *priv)
{
    if (request->header.type == VMT_DM_PROCESS_DONE) {
        if (request->header.param == VSP_PROCESS_ACTIVE) {
            //VSP_CONTEXT *context = DEV_TO_MCU(request->process_done.context_addr);
            //if (context->ctx_index % FACTORY_TEST_MIC_PREFORMANCE_MAX_COUNT == 0) g_context_index++;
            g_context_index++;
        }
    }

    return 0;
}

static void _TestMicInit(void)
{
    printf (LOG_TAG"Test Mic Init\n");

    if (VspInitializeVpa(VspGetSRAMContextHeader(), _TestMicDspCallback, NULL)) {
        printf(LOG_TAG"Failed to initialize VPA!\n");
        return;
    }

    AUDIO_IN_CONFIG audio_in_config;
    AUDIO_REF_CONFIG audio_ref_config;
    if (VspGetSRAMAudioInConfig(&audio_in_config) || VspGetSRAMAudioRefConfig(&audio_ref_config)) {
        printf(LOG_TAG"Can't get Audio Configuration!\n");
        return;
    }

    audio_in_config.record_callback = _TestMicAudioInRecordCallback;
    audio_in_config.avad_callback = NULL;
    if (AudioInInit(&audio_in_config, 0)) {
        printf(LOG_TAG"Failed to initialize the Audio In Device!\n");
        return;
    }
}

static void _TestMicFunction(void)
{
    printf (LOG_TAG"Test Mic Function\n");
    int k = 1; // Need initialize 1
    int test_result = 1;
    int fail_count = 0;

    VSP_FACTORY_MIC_PERFORMANCE mic_performance[CONFIG_MIC_ARRAY_MIC_NUM];
    while (k < FACTORY_TEST_MIC_PREFORMANCE_MAX_COUNT) {
        if (k < g_context_index) {
            for (; k < g_context_index; k++) {
                VSP_CONTEXT *ctx_addr = NULL;
                unsigned int ctx_size = 0;
                VspGetSRAMContext(k, &ctx_addr, &ctx_size);
                float *features = DEV_TO_MCU(ctx_addr->features);
                for (int i = 0; i < CONFIG_MIC_ARRAY_MIC_NUM; i++) {
                    int level     = features[i * 4 + 0];
                    int amplitude = features[i * 4 + 1] * 1000000;
                    int frequency = features[i * 4 + 2];
                    int snr       = features[i * 4 + 3];
                    mic_performance[i].level     = level;
                    mic_performance[i].amplitude = amplitude;
                    mic_performance[i].frequency = frequency;
                    mic_performance[i].snr       = snr;
                    printf (LOG_TAG" Mic%d: [Level:%d dB, Amp:0.%06d, Fre:%d Hz, SNR:%d]\n", i, level, amplitude, frequency, snr);
                }

                // Check microphone consistency
                for (int i = 1; i < CONFIG_MIC_ARRAY_MIC_NUM; i++) {
                    int level_difference     = mic_performance[i].level - mic_performance[i - 1].level;
                    int frequency_difference = mic_performance[i].frequency - mic_performance[i - 1].frequency;
                    int threshold            = FACTORY_TEST_MIC_CONSISTENCY_THRESHOLD;
                    if (level_difference < threshold && level_difference > -threshold && frequency_difference == 0 && mic_performance[i-1].amplitude > 0 && mic_performance[i].amplitude > 0) {
                        printf (LOG_TAG" Test Mic%d and Mic%d consistency -------------> Pass\n", i - 1, i);
                    }
                    else {
                        printf (LOG_TAG" Test Mic%d and Mic%d consistency -------------> Failed\n", i - 1, i);
                        fail_count++;
                    }
                }
                printf ("\n");
            }
        }
        mdelay(VSP_FRAME_LENGTH);
    }

    if(fail_count > 5)
    {
        test_result = 0;
    }

    printf("Mic Test Result : %s\n", test_result ? "Mic Pass" : "Mic Failed");

    g_context_index = 0;
}

static void _TestMicDone(void)
{
    AudioInDone();
    VspCleanupVpa();
    printf (LOG_TAG"Test Mic Done\n\n\n");
}

//-------------------------------------------------------------------------------------------------

static void _TestSpeakerInit(void)
{
    printf (LOG_TAG"Test Speaker Init\n");

    const unsigned char *music_buffer = (unsigned char *)MUSIC_BUFFER;
    unsigned int music_length         = MUSIC_LENGTH;
    AUDIO_OUT_BUFFER_CONFIG buffer_config = {
        .sample_rate  = AUDIO_OUT_SAMPLE_RATE_16000,
        .channel_type = AUDIO_OUT_CHANNEL_MONO,
        .buffer_addr  = (const short *)music_buffer,
        .buffer_size  = music_length
    };
    music_buffer = MCU_TO_DEV(music_buffer + 48);
    buffer_config.buffer_addr  = (const short *)music_buffer;
    buffer_config.buffer_size  = music_length;
    AudioOutInit(NULL, &buffer_config);
}

static void _TestSpeakerFunction(void)
{
    printf (LOG_TAG"Test Speaker Function\n");
    unsigned int music_length = MUSIC_LENGTH;
    AudioOutSetVolume(AUDIO_OUT_ROUTE_BUFFER, 128);
    AudioOutPlay(AUDIO_OUT_ROUTE_BUFFER, 0, music_length);
    mdelay(1500);
}

static void _TestSpeakerDone(void)
{
    printf (LOG_TAG"Test Speaker Done\n\n\n");
}

static void _TestUartInit(void)
{
    printf (LOG_TAG"Test Uart Init\n");
    UartInit(UART_PORT0, 460800);
}

static void _TestUartFunction(void)
{
    int times = 2000;
    int tmp_id = 0;
    int tmp_state = 0;
    UartSendCommand(UCI_NOTIFY_TX_MTC, UCA_TEST_DATA);
    while (times--) {
        UartGetPacket();
        tmp_id = UartGetCommandID();
        tmp_state = UartGetCommandState();
        if ((tmp_id == UCI_NOTIFY_RX_MTC_STATE) && (tmp_state == UCA_TEST_SUCCESS)) {
            printf("Uart Test Result : Uart Pass\n");
            return;
        }
    }
    if (times <= 0) printf("Uart Test Result : Uart Failed\n");
}

static void _TestUartDone(void)
{
    printf(LOG_TAG"Test Uart Done\n\n\n");
}

static void _TestSnInit(void)
{
    OtpInit(OTP_MODE_READONLY);
}

static void _TestSnDone(void)
{
    printf(LOG_TAG"Test Sn Done\n\n\n");
}

static void _TestSnFunction(void)
{
    unsigned long long public_id = 0;
    OtpGetPublicID(&public_id);
    printf("PUBLIC ID: %016llx\n", public_id);
}

static void _TestOTPInit(void)
{
    OtpInit(OTP_MODE_READONLY);
}

static void _TestOTPDone(void)
{
    unsigned int lock = 0;
    OtpGetLock(&lock);
    printf("OTP Test Result : %s\n", lock ? "OTP Pass" : "OTP Failed");
}

static void _TestOTPFunction(void)
{
    printf(LOG_TAG"Test OTP Done\n\n\n");
}

static void _TestFinishInit(void)
{
}

static void _TestFinishDone(void)
{
}

static void _TestFinishFunction(void)
{
    printf("Finish Test Result : Finish Pass\n");
}

static void _ReadOemInit(void) {}

static void _ReadOemDone(void) {}

static void _ReadOemFunction(void)
{
    OEM_INFO oem_info;

    OemRead(&oem_info);

    printf("ROEM");
    UartSendBuffer(UART_PORT0, (unsigned char *)(&oem_info), sizeof(OEM_INFO));
    printf("RMEO");
}

static void _WriteOemInit(void) {}

static void _WriteOemDone(void) {}

static void _WriteOemFunction(void)
{
    OEM_INFO oem_info;

    printf("WOEM");
    UartRecvBuffer(UART_PORT0, (unsigned char *)(&oem_info), sizeof(OEM_INFO));
    printf("WMEO");

    OemWrite(&oem_info);
}

static void _ReadUserInit(void) {}

static void _ReadUserDone(void) {}

static void _ReadUserFunction(void)
{
    USER_DATA user_data;

    UserDataRead(&user_data);

    printf("RUSER");
    UartSendBuffer(UART_PORT0, (unsigned char *)(&user_data), sizeof(USER_DATA));
    printf("RRESU");
}

static void _WriteUserInit(void) {}

static void _WriteUserDone(void) {}

static void _WriteUserFunction(void)
{
    USER_DATA user_data;

    printf("WUSER");
    UartRecvBuffer(UART_PORT0, (unsigned char *)(&user_data), sizeof(USER_DATA));
    printf("WRESU");

    UserDataWrite(&user_data);
}

//-------------------------------------------------------------------------------------------------

static VSP_FACTORY_TEST_SUITE g_factory_test_suite[] = {
    {"Test Led",     '1', _TestLedInit,     _TestLedDone,     _TestLedFunction},
    {"Test Mic",     '2', _TestMicInit,     _TestMicDone,     _TestMicFunction},
    {"Test Speaker", '3', _TestSpeakerInit, _TestSpeakerDone, _TestSpeakerFunction},
    {"Test Uart",    '4', _TestUartInit,    _TestUartDone,    _TestUartFunction},
    {"Test SN",      '5', _TestSnInit,      _TestSnDone,      _TestSnFunction},
    {"Test OTP",     '6', _TestOTPInit,     _TestOTPDone,     _TestOTPFunction},
    {"Test Finish",  '7', _TestFinishInit,  _TestFinishDone,  _TestFinishFunction},


    {"Cmd Read OEM",    'a', _ReadOemInit,   _ReadOemDone,   _ReadOemFunction},
    {"Cmd Write OEM",   'b', _WriteOemInit,  _WriteOemDone,  _WriteOemFunction},
    {"Cmd Read User",   'c', _ReadUserInit,  _ReadUserDone,  _ReadUserFunction},
    {"Cmd Write User",  'd', _WriteUserInit, _WriteUserDone, _WriteUserFunction},
};

static int _FactoryMenu(void)
{
    int items_num = sizeof(g_factory_test_suite) / sizeof(VSP_FACTORY_TEST_SUITE);
    printf (LOG_TAG"------- Factory Menu Start -------\n");
    printf (LOG_TAG" Have %d Test Items\n", items_num);
    for (int i = 0; i < items_num; i++) {
        printf (LOG_TAG" %c %s\n", g_factory_test_suite[i].tag, g_factory_test_suite[i].name);
    }
    printf (LOG_TAG"------- Factory Menu End -------\n\n\n");
    return 0;
}

static int _FactoryFunction(unsigned char c)
{
    for (int i = 0; i < sizeof(g_factory_test_suite) / sizeof(VSP_FACTORY_TEST_SUITE); i++) {
        if (c == g_factory_test_suite[i].tag) {
            g_factory_test_suite[i].init();
            g_factory_test_suite[i].function();
            g_factory_test_suite[i].done();
            _FactoryMenu();
            return 0;
        }
    }

    printf (LOG_TAG"Input Error Cmd\n\n\n");
    _FactoryMenu();
    return 0;
}

//=================================================================================================

static void _FactoryUartRecvCmd(void)
{
    char c = 0;
#ifdef CONFIG_MCU_ENABLE_UART_PRINTF
    if (0 == UartTryRecvByte(UART_PORT0, (unsigned char *)(&c))) {
        printf (LOG_TAG" Get Input: %c\n", c);
        _FactoryFunction(c);
    }
#else
    if (0 != GsRead(&c,1)) {
        printf (LOG_TAG" Get Input: %c\n", c);
        _FactoryFunction(c);
    }
#endif

}

//=================================================================================================

static const UAC2_DEVICE_DESCRIPTION udc_desc = {
    .manufacturer_name = "NationalChip",
    .product_name = "NationalChip ACM Device",
    .serial_number = "88156088",
};

#define AUDIO_OUT_BUFFER_SIZE (1024)
static char s_audio_out_buffer[AUDIO_OUT_BUFFER_SIZE+256] __attribute__((aligned(8)));
static int _FactoryModeInit(VSP_MODE_TYPE prev_mode)
{
    printf(LOG_TAG"Init Factory mode\n");

    UsbCompositeInit(NULL, NULL, &udc_desc, NULL, NULL);

    // Load VPA from Flash
    if (VspLoadVpaFromFlash(CONFIG_VSP_FACTORY_LOAD_DSP_FROM, s_audio_out_buffer, AUDIO_OUT_BUFFER_SIZE)) {
        printf(LOG_TAG"LoadDSP Failed !\n");
        return -1;
    }

    if (VspInitSRAMBuffer()) {
        printf(LOG_TAG"Failed to initialize Buffer!\n");
        return -1;
    }

    mdelay(50);
    _FactoryMenu();
    return 0;
}

static void _FactoryModeDone(VSP_MODE_TYPE next_mode)
{
    UsbCompositeDone();

    VspCleanupVpa();
    printf(LOG_TAG"Exit FACTORY mode\n");
}

static void _FactoryModeTick(void)
{
    _FactoryUartRecvCmd();
}

//-------------------------------------------------------------------------------------------------

const VSP_MODE_INFO vsp_factory_mode_info = {
    .type = VSP_MODE_FACTORY,
    .init = _FactoryModeInit,
    .done = _FactoryModeDone,
    .proc = NULL,
    .tick = _FactoryModeTick,
};
