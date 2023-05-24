/* Voice Signal Preprocess
 * Copyright (C) 2001-2019 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_main.c: MCU main routine for 8010
 *             This code should work with CPU. If you want modify the code for standalone mode,
 *             please modify the vsp_main_standalone.c
 *
 */

#include <autoconf.h>

#include <stdio.h>
#include <string.h>

#include <base_addr.h>

#include <driver/console.h>
#include <driver/irq.h>
#include <driver/delay.h>
#include <driver/timer.h>
#include <driver/dsp.h>
#include <driver/cpu.h>
#include <driver/misc.h>
#include <driver/pmu.h>
#include <driver/clock.h>
#include <driver/rtc.h>
#include <driver/otp.h>
#include <driver/usb_gadget.h>
#include <driver/udc.h>

#include <vsp_message.h>

#include "vsp_mode.h"
#include "vsp_buffer.h"
#include "vsp_upgrade.h"

#define LOG_TAG "[MAIN]"

#ifdef CONFIG_MCU_ENABLE_EASY_LOGGER
#include "common/vsp_easylog.h"
#endif

//=================================================================================================
static void _SystemInit(void)
{
    CacheInit();
    gx_irq_init();

    BoardInit();
    ConsoleInit();
    DelayInit();

    GsOpen();
#ifdef CONFIG_MCU_ENABLE_EASY_LOGGER
    easylog_init();
#endif

    // Print out system information
    printf("Voice Signal Preprocess\n");
    printf("Copyright (C) 2001-2019 NationalChip Co., Ltd\n");
    printf("ALL RIGHTS RESERVED!\n");
    printf("Hello MCU!\n");
    printf("MCU<->CPU Message Version:[%0X]\n", VSP_MESSAGE_VERSION_BTW_MCU_CPU);
    printf("MCU<->DSP Message Version:[%0X]\n", VSP_MESSAGE_VERSION_BTW_MCU_DSP);
    printf("Board Model: [%s]\n", CONFIG_BOARD_MODEL);
    printf("MCU Version: [%s]\n", MCU_VERSION);
    printf("Build Time:  [%s]\n", BUILD_TIME);

    // Print out chip information
    OtpInit(OTP_MODE_READONLY);
    char chip_name[OTP_CHIP_NAME_LENGTH + 1] = {0};
    OtpGetChipName(chip_name, OTP_CHIP_NAME_LENGTH);
    printf("CHIP NAME: %s\n", chip_name);

    unsigned long long public_id = 0;
    OtpGetPublicID(&public_id);
    printf("PUBLIC ID: %016llx\n", public_id);
    OtpDone();

    //
    TimerInit(10);
    CpuWatchdogInit();

}

//-------------------------------------------------------------------------------------------------

static void _SystemDone(void)
{
    DspDone();
    GsClose();
    TimerDone();
    BoardDone();
    gx_disable_all_interrupt();
    CacheDone();
#ifdef CONFIG_MCU_ENABLE_EASY_LOGGER
    easylog_deinit();
#endif
}

//=================================================================================================

static void _VspProcessHelloRequest(volatile VSP_MSG_CPU_MCU *request)
{
    VSP_MSG_MCU_CPU response;

    response.header.type = VMT_MC_MCU_INFO;
    response.header.size = sizeof(VMB_MC_MCU_INFO) / sizeof(unsigned int);
    response.header.magic = request->header.magic;
    response.header.param = 0;

    response.mcu_info.message_version = VSP_MESSAGE_VERSION_BTW_MCU_CPU;

    if (request->hello.message_version == VSP_MESSAGE_VERSION_BTW_MCU_CPU) {
        const VSP_BUFFER_SPEC *ddr_buffer_spec = VspGetDDRBufferSpec();

        response.mcu_info.mic_num = ddr_buffer_spec->mic_num;
        response.mcu_info.ref_num = ddr_buffer_spec->ref_num;
        response.mcu_info.rx_num  = ddr_buffer_spec->rx_num;
        response.mcu_info.out_num = ddr_buffer_spec->out_num;
#ifdef CONFIG_VSP_OUT_INTERLACED
        response.mcu_info.out_interlaced = 1;
#else
        response.mcu_info.out_interlaced = 0;
#endif
        response.mcu_info.frame_length = ddr_buffer_spec->frame_length;
        response.mcu_info.frame_num = ddr_buffer_spec->frame_num;
        response.mcu_info.sample_rate = ddr_buffer_spec->sample_rate;
        response.mcu_info.log_buffer_size = ddr_buffer_spec->log_buffer_size;
        response.mcu_info.context_size = ddr_buffer_spec->context_size;
        response.mcu_info.context_num = ddr_buffer_spec->context_num;
        response.mcu_info.frame_num_per_context = CONFIG_VSP_FRAME_NUM_PER_CONTEXT;
        response.mcu_info.ext_buffer_size = ddr_buffer_spec->ext_buffer_size;
#ifdef CONFIG_VSP_VPA_FEATURES_DIM
        response.mcu_info.features_dim = CONFIG_VSP_VPA_FEATURES_DIM;
#else
        response.mcu_info.features_dim = 0;
#endif
#ifdef CONFIG_VSP_LED_NUM
        response.mcu_info.led_number = CONFIG_VSP_LED_NUM;
        response.mcu_info.led_queue_length = CONFIG_VSP_LED_QUEUE_LENGTH;
#else
        response.mcu_info.led_number = 0;
        response.mcu_info.led_queue_length = 0;
#endif
        response.mcu_info.tmp_buffer_size = CONFIG_VSP_DDR_TEMP_BUFFER_SIZE;

        const VSP_CMD_BUFFER_SPEC *ddr_cmd_buffer_spec = VspGetDDRCmdBufferSpec();
        response.mcu_info.cmd_num = ddr_cmd_buffer_spec->cmd_num;
        response.mcu_info.cmd_size = ddr_cmd_buffer_spec->cmd_size;
        response.mcu_info.cmd_data_size = CONFIG_VSP_COMMAND_DATA_SIZE;
    }

    CpuPostVspMessage((const unsigned int *)&response, response.header.size + 1);
    printf(LOG_TAG"Send MCU Info\n");
}

//-------------------------------------------------------------------------------------------------

static void _VspProcessSwitchModeRequest(volatile VSP_MSG_CPU_MCU *request)
{
    VSP_MSG_MCU_CPU response;

    response.header.type = VMT_MC_SWITCH_MODE_DONE;
    response.header.size = 0;
    response.header.magic = request->header.magic;
    response.header.param = VspSwitchMode(request->header.param);

    CpuPostVspMessage((const unsigned int *)&response, response.header.size + 1);
    printf(LOG_TAG"Switch Mode to %d\n", response.header.param);
}

//-------------------------------------------------------------------------------------------------

static void _VspProcessBatteryVoltageRequest(volatile VSP_MSG_CPU_MCU *request)
{
    unsigned short voltage = 0;
    VSP_MSG_MCU_CPU response;

#ifdef CONFIG_BOARD_HAS_PMU
    PmuReadVoltage(&voltage);
#endif

    response.header.type = VMT_MC_GET_BATTERY_INFO_DONE;
    response.header.size = sizeof(VMB_MC_GET_BATTERY_INFO_DONE) / sizeof(unsigned int);;
    response.header.magic = 0;
    response.header.param = 0;
    response.header.magic = request->header.magic;
    response.get_battery_info_done.voltage = voltage;

    CpuPostVspMessage((const unsigned int *)&response, response.header.size + 1);
    printf(LOG_TAG"Send Battery Voltage to Cpu\n");
}

//-------------------------------------------------------------------------------------------------

static void _CpuVspCallback(volatile unsigned int *body, void *priv)
{
    volatile VSP_MSG_CPU_MCU *request = (volatile VSP_MSG_CPU_MCU *)body;
    if (VspModeTaskProcess(request)) {
        switch (request->header.type)
        {
            case VMT_CM_HELLO:
                _VspProcessHelloRequest(request);
                break;

            case VMT_CM_SWITCH_MODE:
                _VspProcessSwitchModeRequest(request);
                break;

            case VMT_CM_GET_BATTERY_INFO:
                _VspProcessBatteryVoltageRequest(request);
                break;

            case VMT_CM_LOAD_MCU:
                VspExit(VSP_EXIT_TO_LOAD_MCU);
                break;

            case VMT_CM_PM_REQUEST:
                switch (request->header.param)
                {
                    case VSP_PM_REQUEST_REBOOT:
                        printf(LOG_TAG"PM Request Fallback -> Reboot CPU!\n");
                        // We must switch to IDLE to keep CPU from abnormal
                        VspSwitchMode(VSP_MODE_IDLE);
                        CpuReboot();
                        break;

                    case VSP_PM_REQUEST_SUSPEND:
                        printf(LOG_TAG"PM Request Fallback -> Suspend&Resume CPU!\n");
                        CpuSuspend();
                        CpuResume(VSP_CPU_WAKEUP_REASON_ILLEGAL);
                        break;

                    default:
                        break;
                }
                break;

            default:
                break;
        }
    }
}

//=================================================================================================

int main(int argc, char **argv)
{
    /* clear BSS section */
    extern int _start_bss_ , _end_bss_;
    memset(&_start_bss_, 0, (uint32_t)&_end_bss_ - (uint32_t)&_start_bss_);

    // Check whether Coldboot or Dualboot
    VSP_MSG_CPU_MCU request;
    CpuGetVspMessage(&request.header.value, sizeof(VMB_CM_LOAD_MCU));
    if (request.header.type == VMT_CM_LOAD_MCU) {
        // In dual boot, MUST NOT init clock
        _SystemInit();

        VSP_MSG_MCU_CPU response;
        response.header.type = VMT_MC_LOAD_MCU_DONE;
        response.header.magic = request.header.magic;
        response.header.param = 0;
        response.header.size = 0;
        CpuPostVspMessage(&response.header.value, response.header.size + 1);

        VspInitMode(VSP_MODE_IDLE);
        printf(LOG_TAG"Succeed to reload MAIN!\n");
    }
    else {
        // In cold boot
        ClockInit();
        _SystemInit();

#if defined(CONFIG_VSP_INIT_WORKMODE_BOOT)
        VspInitMode(VSP_MODE_BOOT);
#else
        VspInitMode(VSP_MODE_IDLE);
#endif
    }

    CpuSetVspCallback(_CpuVspCallback, NULL);
    while(VspModeTick()) {
//      Debug Example:
//        CpuDumpRegs(0);
//        DspDumpRegs(1);
//        AudioInDumpRegs(1);
//        AUDIO_OUT_DUMP_FLAGS flags;
//        flags.value = 0;
//        flags.pcm_w = 1;
//        flags.generic = 1;
//        flags.detail = 1;
//        AudioOutDumpRegs(flags);
    }
    _SystemDone();

#ifdef CONFIG_VSP_HAS_UPGRADE_MODE
    if (VspGetExitReason() == VSP_EXIT_TO_ENTER_UPGRADE)
        VspUpgrade();
#endif

    return 0;
}
