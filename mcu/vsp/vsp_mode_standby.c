/* Voice Signal Preprocess
 * Copyright (C) 2001-2020 NationalChip Co., Ltd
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
#include <driver/rtc.h>

#include "vsp_mode.h"
#include "vsp_buffer.h"

#include "common/vsp_vpa.h"
#include "common/vsp_led_player.h"

#include "vsp_mode_standby_led.h"

#define LOG_TAG "[STANDBY]"

//=================================================================================================
// Timeout Count
#define AVAD_TIMEOUT_COUNT      (20)
#define DVAD_TIMEOUT_COUNT      (20)

// Check Configuration
#if    ((defined CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_BUTTON) ||\
        (defined CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_KWS)||\
        (defined CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_VAD) ||\
        (defined CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_WIFI)||\
        (defined CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_RTC)||\
        (defined CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_CHARGER))
#else
#error  "CONFIG ERROR: The STANDBY workmode must have at least one wake up method!"
#endif

//-------------------------------------------------------------------------------------------------

typedef enum {
    VSP_STANDBY_STATE_WAIT,         // AudioIn wait for the AVAD signal
    VSP_STANDBY_STATE_AVAD,         // Process Audio for VAD signal
    VSP_STANDBY_STATE_DVAD,         // Process Audio for KWS signal
    VSP_STANDBY_STATE_WAKUP,        // Wait for CPU resume
} VSP_STANDBY_STATE;

typedef enum {
    VSP_STANDBY_CPU_STATE_RUNNING,
    VSP_STANDBY_CPU_STATE_SUSPENDED,
    VSP_STANDBY_CPU_STATE_STOPPED,
} VSP_STANDBY_CPU_STATE;

static struct {
    VSP_STANDBY_STATE       state;
    VSP_STANDBY_CPU_STATE   cpu_state;
    int                     count_down;         // Count Down
    SNPU_TASK               kws_task;
} s_standby_state = {0};

#ifdef CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_KWS
static const VSP_LED_TASK s_wake_led_task = {
    .mode = VSP_LED_MODE_MASTER,
    .origin = 0,
    .frame_num = sizeof(vsp_wake_led_buffer) / sizeof(vsp_wake_led_buffer[0]) / 12,
    .pixel_num = 12,
    .loop_times = 1,
    .frames = (void *)vsp_wake_led_buffer,
};
#endif

//=================================================================================================

#ifdef CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_KWS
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
                    s_standby_state.cpu_state = VSP_STANDBY_CPU_STATE_RUNNING;
                    // led for awake
                    VspLedPlay(&s_wake_led_task);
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

    return 0;
}

//-------------------------------------------------------------------------------------------------

static int _StandbyAudioInRecordCallback(int frame_index, void *priv)
{
    // Delay a frame to make sure REF is fullfilled or algorithm may visit data across context
    if (frame_index > 0) {
        VSP_CONTEXT *ctx_addr;
        unsigned int ctx_size;
        unsigned context_index = frame_index - 1;
        VspGetSRAMContext(context_index, &ctx_addr, &ctx_size);

        ctx_addr->mic_mask      = AudioInGetMicEnable();
        ctx_addr->ref_mask      = 0;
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
        message.header.magic = frame_index;
        message.header.size = sizeof(VMB_MD_PROCESS) / sizeof(unsigned int);
        message.header.param = VSP_PROCESS_STANDBY;

        message.process.context_addr = (void *)MCU_TO_DEV(ctx_addr);
        message.process.context_size = ctx_size;
        DspPostVspMessage((unsigned int *)&message, message.header.size + 1);
    }
    return 0;
}

static int _StandbyAudioInAvadCallback(uint8_t state, void *priv)
{
    s_standby_state.state = VSP_STANDBY_STATE_AVAD;
    s_standby_state.count_down = AVAD_TIMEOUT_COUNT;
    return 0;
}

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

#ifdef CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_VAD

static int _StandbyAudioInAvadCallback(uint8_t state, void *priv)
{
    s_standby_state.state = VSP_STANDBY_STATE_WAKUP;
    CpuResume(VSP_CPU_WAKEUP_REASON_OTHER);
    s_standby_state.cpu_state = VSP_STANDBY_CPU_STATE_RUNNING;
    return 0;
}

static int _StandbyInitAudioIn(void)
{
    AUDIO_IN_CONFIG audio_in_config;
    VspGetSRAMAudioInConfig(&audio_in_config);
    audio_in_config.ref_channel_num = 0;
    audio_in_config.record_callback = NULL;
    audio_in_config.avad_callback = _StandbyAudioInAvadCallback;
    if (AudioInInit(&audio_in_config, 1)) {
        printf(LOG_TAG"Failed to initialize the Audio In Device!\n");
        return -1;
    }
    return 0;
}
#endif

//=================================================================================================

#ifdef CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_RTC
static int _StandbyWakeupRtcISR(int irq, void *pdata)
{
    s_standby_state.state = VSP_STANDBY_STATE_WAKUP;
    CpuResume(VSP_CPU_WAKEUP_REASON_RTC);
    s_standby_state.cpu_state = VSP_STANDBY_CPU_STATE_RUNNING;
    RtcSetISR(NULL, NULL);
    return 0;
}
#endif

#if (defined CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_BUTTON) || \
    (defined CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_WIFI)
static int _StandbyWakeupGpioCallback(unsigned int port, void *pdata)
{
    s_standby_state.state = VSP_STANDBY_STATE_WAKUP;
    CpuResume((unsigned int)pdata);
    s_standby_state.cpu_state = VSP_STANDBY_CPU_STATE_RUNNING;
    return 0;
}
#endif

//=================================================================================================

static int _StandbyRegisterWakeupSource(void)
{
#ifdef CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_RTC
    RTC_DATE_TIME date_time;
    RtcGetTime(&date_time);
    printf(LOG_TAG"Current Date Time: %04d-%02d-%02d %d %02d:%02d:%02d %06d\n",
           date_time.year, date_time.month, date_time.month_day, date_time.week_day,
           date_time.hour, date_time.minute, date_time.second, date_time.microsecond);
    RTC_ALARM_MASK alarm_mask;
    RtcGetAlarmTime(RTC_ITEM_ALARM1, &date_time, &alarm_mask);
    printf(LOG_TAG"  Alarm Date Time: %04d-%02d-%02d %d %02d:%02d:%02d %06d\n",
           date_time.year, date_time.month, date_time.month_day, date_time.week_day,
           date_time.hour, date_time.minute, date_time.second, date_time.microsecond);
    printf(LOG_TAG"       Alarm Mask: %s-%s-%s %s %s:%s:%s %s%s\n",
           alarm_mask & RTC_ALARM_MASK_YEAR         ? "####"    : "YYYY",
           alarm_mask & RTC_ALARM_MASK_MONTH        ? "##"      : "MM",
           alarm_mask & RTC_ALARM_MASK_MONTH_DAY    ? "##"      : "DD",
           alarm_mask & RTC_ALARM_MASK_WEEK_DAY     ? "#"       : "W",
           alarm_mask & RTC_ALARM_MASK_HOUR         ? "##"      : "hh",
           alarm_mask & RTC_ALARM_MASK_MINUTE       ? "##"      : "mm",
           alarm_mask & RTC_ALARM_MASK_SECOND       ? "##"      : "ss",
           alarm_mask & RTC_ALARM_MASK_MILLISECOND  ? "###"     : "ms ",
           alarm_mask & RTC_ALARM_MASK_MICROSECOND  ? "##"      : "us");

    if (RtcSetISR(_StandbyWakeupRtcISR, NULL)) {
        printf(LOG_TAG"Failed to register RTC ISR!\n");
        return -1;
    }
#endif

#ifdef CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_BUTTON
    if (GpioEnableTrigger(CONFIG_BOARD_WAKEUP_BUTTON_GPIO, GPIO_TRIGGER_EDGE_FALLING,
                          _StandbyWakeupGpioCallback, (void *)VSP_CPU_WAKEUP_REASON_BUTTON)) {
        printf(LOG_TAG"Failed to register Button GPIO trigger!\n");
        return -1;
    }
#endif  /* CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_BUTTON */

#ifdef CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_WIFI
    if (GpioEnableTrigger(CONFIG_BOARD_WAKEUP_WIFI_GPIO, GPIO_TRIGGER_LEVEL_LOW,
                          _StandbyWakeupGpioCallback, (void *)VSP_CPU_WAKEUP_REASON_WIFI)) {
        printf(LOG_TAG"Failed to register Wi-Fi GPIO trigger!\n");
        return -1;
    }
#endif  /* CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_WIFI */
    return 0;
}

static int _StandbyModeInit(VSP_MODE_TYPE prev_mode)
{
    printf(LOG_TAG"Enter STANDBY mode\n");

#ifdef CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_KWS
    VspInitSRAMBuffer();
    if (VspInitializeVpa(VspGetSRAMContextHeader(), _StandbyDspCallback, NULL)) {
        printf(LOG_TAG"Failed to initialize VPA!\n");
        return -1;
    }
#endif

#if defined(CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_KWS) || defined(CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_VAD)
    if (_StandbyInitAudioIn())
        return -1;
#endif
    s_standby_state.state = VSP_STANDBY_STATE_WAIT;
    s_standby_state.cpu_state = VSP_STANDBY_CPU_STATE_RUNNING;

    printf(LOG_TAG"Finish init STANDBY mode\n");
    return 0;
}

static void _StandbyModeDone(VSP_MODE_TYPE next_mode)
{
#if defined(CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_KWS) || \
    defined(CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_VAD)
    AudioInDone();
#endif

#ifdef CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_KWS
    VspCleanupVpa();
#endif  /* CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_KWS */

#ifdef CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_BUTTON
    GpioDisableTrigger(CONFIG_BOARD_WAKEUP_BUTTON_GPIO);
#endif  /* CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_BUTTON */
#ifdef CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_WIFI
    GpioDisableTrigger(CONFIG_BOARD_WAKEUP_WIFI_GPIO);
#endif  /* CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_WIFI */

#ifdef CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_RTC
    RtcSetISR(NULL, NULL);
#endif

    VspLedStop();
    printf(LOG_TAG"Exit STANDBY mode\n");
}

static int _StandbyModeProc(volatile VSP_MSG_CPU_MCU *request)
{
    switch (request->header.type)
    {
        case VMT_CM_PM_REQUEST:
            if (request->header.param == VSP_PM_REQUEST_SUSPEND) {
                s_standby_state.cpu_state = VSP_STANDBY_CPU_STATE_SUSPENDED;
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
    if (s_standby_state.state == VSP_STANDBY_STATE_WAIT &&
        s_standby_state.cpu_state == VSP_STANDBY_CPU_STATE_STOPPED) {
        WAKEUP_SOURCE wakeup_source = 0;
#ifdef CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_RTC
        wakeup_source |= WAKEUP_SOURCE_RTC;
#endif
#if defined(CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_BUTTON) || \
    defined(CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_WIFI)
        wakeup_source |= WAKEUP_SOURCE_GPIO;
#endif
#if defined(CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_KWS) || \
    defined(CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_VAD)
        // Restart AudioIn
        AudioInDone();
        VspSuspendVpa();
        _StandbyInitAudioIn();
        wakeup_source |= WAKEUP_SOURCE_AVAD;
#endif
        // Sleep MCU Here!
        printf(LOG_TAG"Sleep...");
        ClockSleep(wakeup_source);
        VspResumeVpa();
        printf("Wake!\n");
    }
    if (s_standby_state.cpu_state == VSP_STANDBY_CPU_STATE_SUSPENDED) {
        // Flush LED state before suspend
        gx_disable_irq();
        VspLedFlush();
        CpuSuspend();
        s_standby_state.cpu_state = VSP_STANDBY_CPU_STATE_STOPPED;
        _StandbyRegisterWakeupSource();
        gx_enable_irq();
        printf(LOG_TAG"See you later, CPU!\n");
    }

    if (s_standby_state.cpu_state == VSP_STANDBY_CPU_STATE_RUNNING) {
        // Flush LED state
        VspLedFlush();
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
