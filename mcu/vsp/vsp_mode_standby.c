/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_mode_bypass.c: VSP STANDBY mode
 *      In STANDBY mode, we only open the audio in record
 *
 */
#include <autoconf.h>

#include <stdio.h>
#include <string.h>

#include <board_config.h>

#include <driver/audio_mic.h>
#include <driver/dsp.h>
#include <driver/timer.h>
#include <driver/cpu.h>
#include <driver/gpio.h>
#include <driver/delay.h>
#include <driver/snpu.h>
#include <driver/clock.h>

#include "vsp_mode.h"
#include "vsp_buffer.h"
#include "vsp_snpu.h"

#define LOG_TAG "[STANDBY]"

//=================================================================================================
// Timeout Count
#define AVAD_TIMEOUT_COUNT      (20)
#define DVAD_TIMEOUT_COUNT      (20)

// Check Configuration
#if    ((defined CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_BUTTON) ||\
        (defined CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_KEYWORD)||\
        (defined CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_VAD) ||\
        (defined CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_WIFI)||\
        (defined CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_RTC)||\
        (defined CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_CHARGER))
#else
#error  "CONFIG ERROR: The STANDBY workmode must have at least one wake up method!"
#endif

//-------------------------------------------------------------------------------------------------

typedef enum {
    VSP_STANDBY_STATE_WAIT,     // AudioIn wait for the AVAD signal
    VSP_STANDBY_STATE_AVAD,     // Process Audio for VAD signal
    VSP_STANDBY_STATE_DVAD,     // Process Audio for KWS signal
    VSP_STANDBY_STATE_WAKUP,      // Wait for CPU resume
} VSP_STANDBY_STATE;

static struct {
    VSP_STANDBY_STATE   state;
    int                 count_down;         // Count Down
    unsigned int        cpu_is_suspended;
    SNPU_TASK           kws_task;
} s_standby_state = {0};

//=================================================================================================

#if defined(CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_KEYWORD) || \
    defined(CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_VAD)

static int _StandbyAudioInRecordCallback(int frame_index, void *priv)
{
    VSP_CONTEXT *ctx_addr;
    unsigned int ctx_size;
    VspGetSRAMContext(frame_index, &ctx_addr, &ctx_size);

    // Send a context to DSP
    VSP_MSG_MCU_DSP message;
    message.header.type = VMT_MD_PROCESS;
    message.header.magic = frame_index;
    message.header.size = sizeof(VMB_MD_PROCESS) / sizeof(unsigned int);
    message.header.param = VSP_PROCESS_STANDBY;
    ctx_addr->frame_index = frame_index * CONFIG_VSP_FRAME_NUM_PER_CONTEXT;
    ctx_addr->ctx_index = frame_index;
    ctx_addr->mic_mask = AudioInGetMicEnable();
    ctx_addr->ref_mask = 0;
    message.process.context_addr = (void *)MCU_TO_DEV(ctx_addr);
    message.process.context_size = ctx_size;
    DspPostVspMessage((unsigned int *)&message, message.header.size + 1);

    return 0;
}

static int _StandbyAudioInAvadCallback(uint8_t state, void *priv)
{
#ifdef CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_VAD
    s_standby_state.state = VSP_STANDBY_STATE_WAKUP;
    CpuResume(VSP_CPU_WAKEUP_REASON_OTHER);
    s_standby_state.cpu_is_suspended = 0;
#else
    s_standby_state.state = VSP_STANDBY_STATE_AVAD;
    s_standby_state.count_down = AVAD_TIMEOUT_COUNT;
#endif
    return 0;
}

//-------------------------------------------------------------------------------------------------

static int _StandbyDspCallback(volatile VSP_MSG_DSP_MCU *request, void *priv)
{
    if (request->header.type != VMT_DM_PROCESS_DONE)
        return 0;

    VSP_CONTEXT *context = (VSP_CONTEXT *)DEV_TO_MCU(request->process_done.context_addr);
    if (request->header.param == VSP_PROCESS_STANDBY) {
        if (s_standby_state.state == VSP_STANDBY_STATE_AVAD) {
            if (context->vad) { // if VAD, switch to DVAD
                s_standby_state.state = VSP_STANDBY_STATE_DVAD;
                s_standby_state.count_down = DVAD_TIMEOUT_COUNT;
            }
            else {  // Count down
                s_standby_state.count_down--;
                if (!s_standby_state.count_down) {
                    s_standby_state.state = VSP_STANDBY_STATE_WAIT;
                }
            }
        }
        else if (s_standby_state.state == VSP_STANDBY_STATE_DVAD) {
            if (context->vad) {
                s_standby_state.count_down = DVAD_TIMEOUT_COUNT;

                if (context->kws) {
                    s_standby_state.state = VSP_STANDBY_STATE_WAKUP;
                    CpuResume(VSP_CPU_WAKEUP_REASON_KEYWORD);
                    s_standby_state.cpu_is_suspended = 0;
                }
            }
            else {  // Count down
                s_standby_state.count_down--;
                if (!s_standby_state.count_down) {
                    s_standby_state.state = VSP_STANDBY_STATE_AVAD;
                    s_standby_state.count_down = AVAD_TIMEOUT_COUNT;
                }
            }
        }
    }
    else if (request->header.type == VMT_DM_RUN_SNPU_TASK) {
        VspRunSnpuTask((VMB_DM_RUN_SNPU_TASK *)&request->run_snpu_task);
    }

    return 0;
}

//=================================================================================================

static int _StandbyInitializeDspCallback(volatile VSP_MSG_DSP_MCU *response, void *priv)
{
    VSP_MSG_MCU_DSP *request = (VSP_MSG_MCU_DSP *)priv;
    if (response->header.magic == request->header.magic &&
        response->header.type == VMT_DM_HELLO_DONE &&
        response->header.param == 0 &&
        response->hello_done.message_version == VSP_MESSAGE_VERSION)
        return 0;
    return -1;
}

static int _StandbyInitializeDsp(unsigned timeout_ms)
{
    VSP_CONTEXT *context_addr;
    unsigned int context_size;
    if (VspGetSRAMContext(0, &context_addr, &context_size))
        return -1;

    VSP_MSG_MCU_DSP message;
    message.header.type = VMT_MD_HELLO;
    message.header.magic = get_time_ms();
    message.header.param = 0;
    message.header.size = sizeof(VMB_MD_HELLO) / sizeof(unsigned int);
    message.hello.message_version = VSP_MESSAGE_VERSION;
    message.hello.context_header_addr = context_addr->ctx_header;
    message.hello.context_header_size = sizeof(VSP_CONTEXT_HEADER);
    return DspSendVspMessage((unsigned int *)&message, message.header.size + 1,
                             _StandbyInitializeDspCallback, &message, timeout_ms);
}

//-------------------------------------------------------------------------------------------------

static int _StandbyCleanUpDspCallback(volatile VSP_MSG_DSP_MCU *response, void *priv)
{
    VSP_MSG_MCU_DSP *request = (VSP_MSG_MCU_DSP *)priv;
    if (response->header.magic == request->header.magic && response->header.type == VMT_DM_CLEANUP_DONE)
        return 0;
    return -1;
}

static int _StandbyCleanUpDsp(unsigned timeout_ms)
{
    VSP_MSG_MCU_DSP message;
    message.header.type = VMT_MD_CLEANUP;
    message.header.magic = get_time_ms();
    message.header.param = 0;
    message.header.size = 0;
    return DspSendVspMessage((unsigned int *)&message, message.header.size + 1,
                             _StandbyCleanUpDspCallback, &message, timeout_ms);
}

//=================================================================================================

static int _StandbyInitAudioIn(void)
{
    AUDIO_IN_CONFIG audio_in_config;
    VspGetSRAMAudioInConfig(&audio_in_config);
    audio_in_config.ref_channel_num = 0;
    audio_in_config.record_callback = _StandbyAudioInRecordCallback;
    audio_in_config.avad_callback = _StandbyAudioInAvadCallback;
    if (AudioInInit(&audio_in_config, 1)) {
        printf(LOG_TAG"Failed to initialize the Audio In Device!\n");
        return -1;
    }
    return 0;
}

#endif

//=================================================================================================

#if (defined CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_BUTTON) || (defined CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_WIFI)
static int _StandbyWakeupGpioCallback(unsigned int port, void *pdata)
{
    s_standby_state.state = VSP_STANDBY_STATE_WAKUP;
    CpuResume((unsigned int)pdata);
    s_standby_state.cpu_is_suspended = 0;
    return 0;
}
#endif

//=================================================================================================

static int _StandbyModeInit(void)
{
    printf(LOG_TAG"Init STANDBY mode\n");
#ifdef CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_BUTTON
    if (GpioEnableTrigger(CONFIG_BOARD_WAKEUP_BUTTON_GPIO, GPIO_TRIGGER_EDGE_FALLING,
                          _StandbyWakeupGpioCallback, (void *)VSP_CPU_WAKEUP_REASON_BUTTON)) {
        printf(LOG_TAG"Failed to register Button GPIO trigger!\n");
        return -1;
    }
#endif  /* CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_BUTTON */

#ifdef CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_WIFI
    if (GpioEnableTrigger(CONFIG_BOARD_WAKEUP_WIFI_GPIO, GPIO_TRIGGER_EDGE_FALLING,
                          _StandbyWakeupGpioCallback, (void *)VSP_CPU_WAKEUP_REASON_WIFI)) {
        printf(LOG_TAG"Failed to register Wi-Fi GPIO trigger!\n");
        return -1;
    }
#endif  /* CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_WIFI */

#if defined(CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_KEYWORD) || \
    defined(CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_VAD)
    VspSnpuInit();

    VspInitSRAMBuffer();
    if (_StandbyInitializeDsp(50)) {
        printf(LOG_TAG"Failed to initialize DSP!\n");
        return -1;
    }
    DspSetVspCallback(_StandbyDspCallback, NULL);

    if (_StandbyInitAudioIn())
        return -1;

#endif  /* CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_KEYWORD */
    s_standby_state.state = VSP_STANDBY_STATE_WAIT;
    s_standby_state.cpu_is_suspended = 0;

    return 0;
}

static void _StandbyModeDone(void)
{
#if defined(CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_KEYWORD) || \
    defined(CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_VAD)
    VspSnpuDone();
    AudioInDone();
    DspSetVspCallback(NULL, NULL);
    _StandbyCleanUpDsp(50);
#endif  /* CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_KEYWORD */

#ifdef CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_BUTTON
    GpioDisableTrigger(CONFIG_BOARD_WAKEUP_BUTTON_GPIO);
#endif  /* CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_BUTTON */
#ifdef CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_WIFI
    GpioDisableTrigger(CONFIG_BOARD_WAKEUP_WIFI_GPIO);
#endif  /* CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_WIFI */

    printf(LOG_TAG"Exit STANDBY mode\n");
}

static int _StandbyModeProc(volatile VSP_MSG_CPU_MCU *request)
{
    switch (request->header.type)
    {
        case VMT_CM_PM_REQUEST:
            if (request->header.param == 2) {
                CpuSuspend();
                s_standby_state.cpu_is_suspended = 1;
                printf(LOG_TAG"See you later, CPU!\n");
            } else {
                return -1;
            }
            break;
        default:
            return -1;
    }
    return 0;
}

static void _StandbyModeTick(void)
{
    if (s_standby_state.state == VSP_STANDBY_STATE_WAIT && s_standby_state.cpu_is_suspended) {
        WAKEUP_SOURCE wakeup_source = 0;
#ifdef CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_RTC
        wakeup_source |= WAKEUP_SOURCE_RTC;
#endif
#if defined(CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_BUTTON) || \
    defined(CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_WIFI)
        wakeup_source |= WAKEUP_SOURCE_GPIO;
#endif
#if defined(CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_KEYWORD) || \
    defined(CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_VAD)
        // Restart AudioIn
        AudioInDone();
        _StandbyInitAudioIn();
        wakeup_source |= WAKEUP_SOURCE_AVAD;
#endif
        // Sleep MCU Here!
        printf(LOG_TAG"Sleep...");
        ClockSleep(wakeup_source);
        printf("Wake!\n");
    }
}

//=================================================================================================

const VSP_MODE_INFO vsp_standby_mode_info = {
    .type = VSP_MODE_STANDBY,
    .init = _StandbyModeInit,
    .done = _StandbyModeDone,
    .proc = _StandbyModeProc,
    .tick = _StandbyModeTick,
};
