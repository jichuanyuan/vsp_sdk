/* Voice Signal Preprocess
 * Copyright (C) 2001-2019 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_mode_combo.c: VSP COMBO mode
 *                   which is a combination of ACTIVE and STANDBY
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
#include <vsp_param.h>

#include "common/vsp_led_player.h"
#include "common/vsp_vpa.h"

#include "vsp_mode.h"
#include "vsp_buffer.h"

#include "vsp_mode_standby_led.h"

#ifdef CONFIG_VSP_COMBO_MODE_ENABLE_PLC
#include "vsp_plc_event.h"
#endif

#define LOG_TAG "[COMBO]"

//=================================================================================================
// Timeout Count
#define VAD_TIMEOUT_COUNT      (20)

// Check Configuration
#if    ((defined CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_BUTTON)  ||\
        (defined CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_KWS)     ||\
        (defined CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_VAD)     ||\
        (defined CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_WIFI)    ||\
        (defined CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_RTC)     ||\
        (defined CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_CHARGER))
#else
        #error  "CONFIG ERROR: The STANDBY workmode must have at least one wake up method!"
#endif

//-------------------------------------------------------------------------------------------------

typedef enum {
    VSP_COMBO_STATE_ACTIVE,
    VSP_COMBO_STATE_WAIT,       // AudioIn wait for the AVAD signal
    VSP_COMBO_STATE_AVAD,       // Process Audio for VAD signal
    VSP_COMBO_STATE_WAKUP,      // Wait for CPU resume
} VSP_COMBO_STATE;

typedef enum {
    VSP_COMBO_CPU_STATE_RUNNING,
    VSP_COMBO_CPU_STATE_SUSPENDED,
    VSP_COMBO_CPU_STATE_STOPPED,
} VSP_COMBO_CPU_STATE;

static struct {
    VSP_COMBO_STATE     state;
    VSP_COMBO_CPU_STATE cpu_state;
    int                 count_down;         // Count Down
    unsigned int        context_num_need_copy;
    unsigned long long  timestamp;
} s_combo_state = {0};

static const VSP_LED_TASK s_wake_led_task = {
    .mode = VSP_LED_MODE_MASTER,
    .origin = 0,
    .frame_num = sizeof(vsp_wake_led_buffer) / sizeof(vsp_wake_led_buffer[0]) / 12,
    .pixel_num = 12,
    .loop_times = 1,
    .frames = (void *)vsp_wake_led_buffer,
};

//=================================================================================================
// Combo Common Routine
static int _ComboDspCallback(volatile VSP_MSG_DSP_MCU *request, void *priv)
{
    if (s_combo_state.state == VSP_COMBO_STATE_ACTIVE) {
        if (request->header.type == VMT_DM_PROCESS_DONE) {
            if (request->header.param == VSP_PROCESS_ACTIVE) {
#ifdef CONFIG_VSP_COMBO_MODE_ENABLE_PLC
                VSP_CONTEXT *context = (VSP_CONTEXT *)DEV_TO_MCU(request->process_done.context_addr);
                if (context->kws) {
                    PLC_EVENT plc_event = {.event_id = context->kws};
                    VspTriggerPlcEvent(plc_event);
                }
#endif
                // Post the context to CPU.
                VSP_MSG_MCU_CPU message;
                message.header.type = VMT_MC_PROCESS_DONE;
                message.header.size = sizeof(VMB_MC_PROCESS_DONE) / sizeof(unsigned int);
                message.header.magic = request->header.magic;
                message.header.param = request->header.param;
                message.process_done.context_addr = request->process_done.context_addr;
                message.process_done.context_size = request->process_done.context_size;
                CpuPostVspMessage(&message.header.value, message.header.size + 1);
            }
        }
        else if (request->header.type == VMT_DM_SET_PARAM_DONE) {
            VSP_MSG_MCU_CPU message;
            message.header.type = VMT_MC_SET_PARAM_DONE;
            message.header.size = sizeof(VMB_MC_SET_PARAM_DONE) / sizeof(unsigned int);
            message.header.magic = request->header.magic;
            message.header.param = request->header.param;
            message.set_param_done.param_addr = request->set_param_done.param_addr;
            message.set_param_done.param_size = request->set_param_done.param_size;
            VSP_PARAM *vsp_param = (VSP_PARAM *)DEV_TO_MCU(request->set_param_done.param_addr);
            if (VSP_PARAM_TYPE_OTP_KEY == vsp_param->type) return 0;
            CpuPostVspMessage(&message.header.value, message.header.size + 1);
        }
    }
    else {  // For Standby
        if (request->header.type == VMT_DM_PROCESS_DONE) {
            if (request->header.param == VSP_PROCESS_STANDBY) {
                VSP_CONTEXT *context = (VSP_CONTEXT *)DEV_TO_MCU(request->process_done.context_addr);
                if (s_combo_state.state == VSP_COMBO_STATE_AVAD) {
                    if (context->kws) {
                        s_combo_state.state = VSP_COMBO_STATE_WAKUP;
                        CpuResume(VSP_CPU_WAKEUP_REASON_KEYWORD);
                        s_combo_state.cpu_state = VSP_COMBO_CPU_STATE_RUNNING;
                        s_combo_state.timestamp = get_time_us();
                        // led for awake
                        VspLedPlay(&s_wake_led_task);
                    }
#ifndef CONFIG_VSP_COMBO_MODE_KEEP_DATA_BEFORE_VAD
                    else if (context->vad) {
                        s_combo_state.count_down = VAD_TIMEOUT_COUNT;
                    }
                    else {  // Count down
                        s_combo_state.count_down--;
                        if (!s_combo_state.count_down) {
                            s_combo_state.state = VSP_COMBO_STATE_WAIT;
                        }
                    }
#endif
                }
                s_combo_state.context_num_need_copy = context->ctx_index;
            }
        }
    }
    return 0;
}

//-------------------------------------------------------------------------------------------------

// AUDIO IN related
static int _ComboAudioInRecordCallback(int frame_index, void *priv)
{
    // Delay a frame to make sure REF is fullfilled or algorithm may visit data across context
#if defined (CONFIG_VSP_COMBO_MODE_KEEP_DATA_CONTEXT_NUM)
    if (frame_index > CONFIG_VSP_COMBO_MODE_KEEP_DATA_CONTEXT_NUM) {
        unsigned ctx_index = frame_index - (CONFIG_VSP_COMBO_MODE_KEEP_DATA_CONTEXT_NUM + 1);
#else
    if (frame_index > 0) {
        unsigned ctx_index = frame_index - 1;
#endif
        VSP_CONTEXT *ctx_addr;
        unsigned int ctx_size;

        if (s_combo_state.state == VSP_COMBO_STATE_ACTIVE) {
            VspGetDDRContext(ctx_index, &ctx_addr, &ctx_size);

            ctx_addr->mic_mask      = AudioInGetMicEnable();
            ctx_addr->ref_mask      = 0xFFFF;
            ctx_addr->frame_index   = ctx_index * CONFIG_VSP_FRAME_NUM_PER_CONTEXT;
            ctx_addr->ctx_index     = ctx_index;
            ctx_addr->vad           = 0;
            ctx_addr->kws           = 0;
            ctx_addr->mic_gain      = AudioInGetMicGain();
            ctx_addr->ref_gain      = AudioInGetRefGain();
            ctx_addr->direction     = -1;

            // Send a context to DSP
            VSP_MSG_MCU_DSP message;
            message.header.type     = VMT_MD_PROCESS;
            message.header.magic    = ctx_index;
            message.header.size     = sizeof(VMB_MD_PROCESS) / sizeof(unsigned int);
            message.header.param    = VSP_PROCESS_ACTIVE;
            message.process.context_addr = (void *)MCU_TO_DEV(ctx_addr);
            message.process.context_size = ctx_size;
            DspPostVspMessage((unsigned int *)&message, message.header.size + 1);
        }
#ifdef CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_KWS
        else {
            VspGetSRAMContext(ctx_index, &ctx_addr, &ctx_size);

            ctx_addr->mic_mask      = AudioInGetMicEnable();
            ctx_addr->ref_mask      = 0x0;
            ctx_addr->frame_index   = ctx_index * CONFIG_VSP_FRAME_NUM_PER_CONTEXT;
            ctx_addr->ctx_index     = ctx_index;
            ctx_addr->vad           = 0;
            ctx_addr->kws           = 0;
            ctx_addr->mic_gain      = AudioInGetMicGain();
            ctx_addr->ref_gain      = AudioInGetRefGain();
            ctx_addr->direction     = -1;

            // Send a context to DSP
            VSP_MSG_MCU_DSP message;
            message.header.type     = VMT_MD_PROCESS;
            message.header.magic    = frame_index;
            message.header.size     = sizeof(VMB_MD_PROCESS) / sizeof(unsigned int);
            message.header.param    = VSP_PROCESS_STANDBY;
            message.process.context_addr = (void *)MCU_TO_DEV(ctx_addr);
            message.process.context_size = ctx_size;
            DspPostVspMessage((unsigned int *)&message, message.header.size + 1);
        }
#endif
    }

    return 0;
}

static int _ComboAudioInAvadCallback(uint8_t state, void *priv)
{
    if (s_combo_state.state != VSP_COMBO_STATE_ACTIVE) {
#ifdef CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_VAD
        s_combo_state.state = VSP_COMBO_STATE_WAKUP;
        CpuResume(VSP_CPU_WAKEUP_REASON_OTHER);
        s_combo_state.cpu_state = VSP_COMBO_CPU_STATE_RUNNING;
        s_combo_state.timestamp = get_time_us();
#else
        s_combo_state.state = VSP_COMBO_STATE_AVAD;
        s_combo_state.count_down = VAD_TIMEOUT_COUNT;
#endif
        s_combo_state.context_num_need_copy = 0;
    }
    else {
        printf(LOG_TAG"AVAD is invoked!\n");
    }
    return 0;
}

static int _ComboInitAudioIn(int enable_avad)
{
    AUDIO_IN_CONFIG audio_in_config;
    VspGetSRAMAudioInConfig(&audio_in_config);
    audio_in_config.record_callback = _ComboAudioInRecordCallback;
    audio_in_config.avad_callback = _ComboAudioInAvadCallback;
    if (AudioInInit(&audio_in_config, enable_avad)) {
        printf(LOG_TAG"Failed to initialize the Audio In Device!\n");
        return -1;
    }
    return 0;
}

//=================================================================================================
// ACTIVE related
static int _ActiveLEDFrameDone(unsigned int index, void *priv_data)
{
    VSP_MSG_MCU_CPU message;
    message.header.type = VMT_MC_SYNC_LED_QUEUE;
    message.header.size = 0;
    CpuPostVspMessage(&message.header.value, message.header.size + 1);
    return 0;
}

static const VSP_LED_TASK s_active_led_task = {
    .mode = VSP_LED_MODE_SLAVE,
    .frame_done = _ActiveLEDFrameDone,
};

//-------------------------------------------------------------------------------------------------

static int _ActiveModeProcSetParam(volatile VSP_MSG_CPU_MCU *request)
{

    VSP_PARAM *vsp_param = (VSP_PARAM *)DEV_TO_MCU(request->set_param.param_addr);
    if (vsp_param->type == VSP_PARAM_TYPE_KWS) {
#ifdef CONFIG_VSP_COMBO_MODE_ENABLE_PLC
        PLC_EVENT plc_event = {.event_id = (unsigned char)vsp_param->param.kws.kws_value};
        VspTriggerPlcEvent(plc_event);
#endif
        VSP_MSG_MCU_CPU message;
        message.header.type = VMT_MC_SET_PARAM_DONE;
        message.header.size = sizeof(VMB_MC_SET_PARAM_DONE) / sizeof(unsigned int);
        message.header.magic = request->header.magic;
        message.header.param = request->header.param;
        message.set_param_done.param_addr = request->set_param.param_addr;
        message.set_param_done.param_size = request->set_param.param_size;
        CpuPostVspMessage(&message.header.value, message.header.size + 1);
    } else {
        // Send a opt to DSP
        VSP_MSG_MCU_DSP message;
        message.header.type  = VMT_MD_SET_PARAM;
        message.header.param = request->header.param;
        message.header.magic = request->header.magic;
        message.header.size  = sizeof(VMB_CM_SET_PARAM) / sizeof(unsigned int);
        message.set_param.param_addr = request->set_param.param_addr;
        message.set_param.param_size = request->set_param.param_size;

        DspPostVspMessage((unsigned int *)&message, message.header.size + 1);
    }

    return 0;
}

//-------------------------------------------------------------------------------------------------

static int _ActiveModeInit(VSP_MODE_TYPE prev_mode)
{
    printf(LOG_TAG"Enter COMBO[ACTIVE] mode\n");

    if (VspLedPlay(&s_active_led_task)) {
        printf(LOG_TAG"Failed to start LED Ring!\n");
        return -1;
    }

    if (prev_mode == VSP_MODE_IDLE) {
        if (VspInitComboBuffer()) {
            printf(LOG_TAG"Failed to initialize Buffer!\n");
            return -1;
        }

        VspDumpContextHeader(VspGetDDRContextHeader());
        if (VspInitializeVpa(VspGetDDRContextHeader(), _ComboDspCallback, NULL)) {
            printf(LOG_TAG"Failed to initialize VPA!\n");
            return -1;
        }

        if (_ComboInitAudioIn(0)) {
            return -1;
        }
    }
    else if (prev_mode == VSP_MODE_STANDBY) {
#ifndef CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_KWS
        // If Wakeup by VAD is enabled, need init Vpa
        if (VspInitializeVpa(VspGetDDRContextHeader(), _ComboDspCallback, NULL)) {
            printf(LOG_TAG"Failed to initialize VPA!\n");
            return -1;
        }
#endif
#if !(defined(CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_KWS) || \
        defined(CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_VAD))
        if (_ComboInitAudioIn(0)) {
            return -1;
        }
#endif
#ifdef CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_KWS
        // Copy processed Contexts to DDR
        int ctx_index = s_combo_state.context_num_need_copy > (CONFIG_VSP_SRAM_CONTEXT_NUM - CONFIG_VSP_CONTEXT_GAP) ?  \
                        s_combo_state.context_num_need_copy - (CONFIG_VSP_SRAM_CONTEXT_NUM - CONFIG_VSP_CONTEXT_GAP) : 0;
        while(ctx_index <= s_combo_state.context_num_need_copy) {
            VSP_CONTEXT *ctx_src;
            VSP_CONTEXT *ctx_dst;
            unsigned int ctx_size;
            VspGetSRAMContext(ctx_index, &ctx_src, &ctx_size);
            VspGetDDRContext(ctx_index, &ctx_dst, &ctx_size);
            ctx_dst->ctx_header = MCU_TO_DEV(VspGetDDRContextHeader());
            ctx_dst->mic_mask   = ctx_src->mic_mask;
            ctx_dst->ref_mask   = ctx_src->ref_mask;
            ctx_dst->mic_mask   = ctx_src->mic_mask;
            ctx_dst->ctx_index  = ctx_src->ctx_index;
            ctx_dst->vad        = ctx_src->vad;
            ctx_dst->kws        = ctx_src->kws;
            ctx_dst->mic_gain   = ctx_src->mic_gain;
            ctx_dst->ref_gain   = ctx_src->ref_gain;
            ctx_dst->direction  = ctx_src->direction;
            VSP_CONTEXT_HEADER *ctx_header = DEV_TO_MCU(ctx_dst->ctx_header);
            memcpy(DEV_TO_MCU(ctx_dst->out_buffer), DEV_TO_MCU(ctx_src->out_buffer), ctx_header->out_buffer_size);
            memcpy(DEV_TO_MCU(ctx_dst->features), DEV_TO_MCU(ctx_src->features), ctx_header->features_dim_per_frame * CONFIG_VSP_FRAME_NUM_PER_CONTEXT * sizeof(float));
            memcpy(DEV_TO_MCU(ctx_dst->snpu_buffer), DEV_TO_MCU(ctx_src->snpu_buffer), ctx_header->snpu_buffer_size);
            memcpy(DEV_TO_MCU(ctx_dst->ext_buffer), DEV_TO_MCU(ctx_src->ext_buffer), ctx_header->ext_buffer_size);
            ctx_index++;
        }
#endif
        printf(LOG_TAG"Wakeup from COMBO[STANDBY] in %llu us.\n", get_time_us() - s_combo_state.timestamp);
    }

#ifdef CONFIG_VSP_COMBO_MODE_ENABLE_PLC
    static int first = 1;
    if (first) {
        VspInitializePlcEvent();
        first = 0;
    }

    PLC_EVENT plc_event = {.event_id = VSP_WAKE_UP_EVENT_ID};
    VspTriggerPlcEvent(plc_event);
#endif

    s_combo_state.state = VSP_COMBO_STATE_ACTIVE;
    return 0;
}

static void _ActiveModeDone(VSP_MODE_TYPE next_mode)
{
    AudioInDone();
    VspCleanupVpa();
    VspLedStop();
    if (next_mode == VSP_MODE_STANDBY) {
        // Invalidate all DDR contexts;
        for (int i = 0; i < CONFIG_VSP_DDR_CONTEXT_NUM; i++) {
            VSP_CONTEXT *context_addr;
            unsigned int context_size;
            VspGetDDRContext(i, &context_addr, &context_size);
            context_addr->ctx_header = NULL;
        }
    }
    printf(LOG_TAG"Exit COMBO[ACTIVE] mode\n");
}

static int _ActiveModeProc(volatile VSP_MSG_CPU_MCU *request)
{
    switch (request->header.type) {
        case VMT_CM_SET_PARAM:
            return _ActiveModeProcSetParam(request);
        default:
            return -1;
    }
}

static void _ActiveModeTick(void)
{
#ifdef CONFIG_VSP_COMBO_MODE_ENABLE_PLC
    VspPlcEventTick();
#endif
    VspLedFlush();
}

const VSP_MODE_INFO vsp_active_mode_info = {
    .type = VSP_MODE_ACTIVE,
    .init = _ActiveModeInit,
    .done = _ActiveModeDone,
    .proc = _ActiveModeProc,
    .tick = _ActiveModeTick,
};

//=================================================================================================

#ifdef CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_RTC
static int _StandbyWakeupRtcISR(int irq, void *pdata)
{
    RtcSetISR(NULL, NULL);
    s_combo_state.state = VSP_COMBO_STATE_WAKUP;
    CpuResume(VSP_CPU_WAKEUP_REASON_RTC);
    s_combo_state.cpu_state = VSP_COMBO_CPU_STATE_RUNNING;
    s_combo_state.timestamp = get_time_us();
    return 0;
}
#endif

#if (defined CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_BUTTON) || (defined CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_WIFI)
static int _StandbyWakeupGpioCallback(unsigned int port, void *pdata)
{
    s_combo_state.state = VSP_COMBO_STATE_WAKUP;
    CpuResume((unsigned int)pdata);
    s_combo_state.cpu_state = VSP_COMBO_CPU_STATE_RUNNING;
    s_combo_state.timestamp = get_time_us();
    return 0;
}
#endif

//-------------------------------------------------------------------------------------------------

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
           alarm_mask & RTC_ALARM_MASK_MICROSECOND  ? "## "     : "us");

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
    printf(LOG_TAG"Enter COMBO[STANDBY] mode\n");

#if defined(CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_KWS)
    VspDumpContextHeader(VspGetSRAMContextHeader());
    VspInitializeVpa(VspGetSRAMContextHeader(), _ComboDspCallback, NULL);
#endif
#if defined(CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_KWS) || defined(CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_VAD)
    if (_ComboInitAudioIn(0))
        return -1;
#endif

#if defined(CONFIG_VSP_COMBO_MODE_KEEP_DATA_BEFORE_VAD) && defined(CONFIG_VSP_STANDBY_MODE_ENABLE_WAKEUP_KWS)
    s_combo_state.state = VSP_COMBO_STATE_AVAD;
#else
    s_combo_state.state = VSP_COMBO_STATE_WAIT;
#endif

    s_combo_state.cpu_state = VSP_COMBO_CPU_STATE_RUNNING;
    return 0;
}

static void _StandbyModeDone(VSP_MODE_TYPE next_mode)
{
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
    printf(LOG_TAG"Exit COMBO[STANDBY] mode\n");
}

static int _StandbyModeProc(volatile VSP_MSG_CPU_MCU *request)
{
    switch (request->header.type)
    {
        case VMT_CM_PM_REQUEST:
            if (request->header.param == VSP_PM_REQUEST_SUSPEND) {
                // postpone cpu suspend to StandbyTick
                s_combo_state.cpu_state = VSP_COMBO_CPU_STATE_SUSPENDED;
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
#ifdef CONFIG_VSP_COMBO_MODE_ENABLE_PLC
    VspPlcEventTick();
#endif
    // Currently we can't turn off MCU clock while we need data before VAD.
#ifndef CONFIG_VSP_COMBO_MODE_KEEP_DATA_BEFORE_VAD
    if (s_combo_state.state == VSP_COMBO_STATE_WAIT && s_combo_state.cpu_state == VSP_COMBO_CPU_STATE_STOPPED) {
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
        _ComboInitAudioIn(1);
        wakeup_source |= WAKEUP_SOURCE_AVAD;
#endif
        // Sleep MCU Here!
        printf(LOG_TAG"Sleep...");
        ClockSleep(wakeup_source);
        VspResumeVpa();
        printf("Wake!\n");
    }
#endif

    if (s_combo_state.cpu_state == VSP_COMBO_CPU_STATE_SUSPENDED) {
        // Flush LED state before suspend
        gx_disable_irq();
        VspLedFlush();
        CpuSuspend();
        s_combo_state.cpu_state = VSP_COMBO_CPU_STATE_STOPPED;
        _StandbyRegisterWakeupSource();
        gx_enable_irq();
        printf(LOG_TAG"See you later, CPU!\n");
    }

    if (s_combo_state.cpu_state == VSP_COMBO_CPU_STATE_RUNNING) {
        // Flush LED state
        VspLedFlush();
    }
}

//-------------------------------------------------------------------------------------------------

const VSP_MODE_INFO vsp_standby_mode_info = {
    .type = VSP_MODE_STANDBY,
    .init = _StandbyModeInit,
    .done = _StandbyModeDone,
    .proc = _StandbyModeProc,
    .tick = _StandbyModeTick,
};
