/* Voice Signal Preprocess
 * Copyright (C) 2001-2020 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_main.c: DSP main routine
 *
 */

#include <autoconf.h>
#include <string.h>

#include <xtensa/xtruntime.h>
#include <xtensa/config/core.h>
#include <xtensa/tie/xt_interrupt.h>
#include <xtensa/tie/xt_core.h>

#include <setjmp.h>

#include <mcu_regs.h>
#include <base_addr.h>

#include <base/base_reg.h>
#include <base/base_printf.h>
#include <base/base_mcu.h>
#include <base/base_otp.h>

#include <vsp_message.h>

#include <vsp/vsp_process.h>

#include "vsp_queue.h"

#define LOG_TAG "[MAIN]"

//=================================================================================================

#ifdef CONFIG_DSP_ENABLE_EXCEPTION_HANDLER

static jmp_buf s_jump_env;

#define _DEFINE_EXCEPTION_HANDLER(value, info) \
static void _VspExceptionHandler_##value(void) \
{ \
    unsigned int epc1 = XT_RSR_EPC1();\
    unsigned int exccause = XT_RSR_EXCCAUSE();\
    printf(LOG_TAG"[Exception %d at %x] %s!\n", exccause, epc1, info); \
    longjmp(s_jump_env, value + 1); \
}

_DEFINE_EXCEPTION_HANDLER(EXCCAUSE_ILLEGAL, " 0) Illegal instruction")
//_DEFINE_EXCEPTION_HANDLER(EXCCAUSE_SYSCALL, " 1) System call (SYSCALL instruction)")
_DEFINE_EXCEPTION_HANDLER(EXCCAUSE_INSTR_ERROR, " 2) Instruction fetch error")
_DEFINE_EXCEPTION_HANDLER(EXCCAUSE_LOAD_STORE_ERROR, " 3) Load or store error")
//_DEFINE_EXCEPTION_HANDLER(EXCCAUSE_LEVEL1_INTERRUPT, " 4) Priority level 1 interrupt")
//_DEFINE_EXCEPTION_HANDLER(EXCCAUSE_ALLOCA, " 5) Stack extension assist (MOVSP instruction) for alloca")
_DEFINE_EXCEPTION_HANDLER(EXCCAUSE_DIVIDE_BY_ZERO, " 6) Integer divide by zero")

_DEFINE_EXCEPTION_HANDLER(EXCCAUSE_PRIVILEGED, " 8) Privileged instruction")
_DEFINE_EXCEPTION_HANDLER(EXCCAUSE_UNALIGNED, " 9) Unaligned load or store")

_DEFINE_EXCEPTION_HANDLER(EXCCAUSE_INSTR_DATA_ERROR, "12) PIF data error on instruction fetch")
_DEFINE_EXCEPTION_HANDLER(EXCCAUSE_LOAD_STORE_DATA_ERROR, "13) PIF data error on load or store")
_DEFINE_EXCEPTION_HANDLER(EXCCAUSE_INSTR_ADDR_ERROR, "14) PIF address error on instruction fetch")
_DEFINE_EXCEPTION_HANDLER(EXCCAUSE_LOAD_STORE_ADDR_ERROR, "15) PIF address error on load or store")
_DEFINE_EXCEPTION_HANDLER(EXCCAUSE_ITLB_MISS, "16) ITLB miss (no entry matches, hw refill also missed)")
_DEFINE_EXCEPTION_HANDLER(EXCCAUSE_ITLB_MULTIHIT, "17) ITLB multihit (multiple entries match)")
_DEFINE_EXCEPTION_HANDLER(EXCCAUSE_INSTR_RING, "18) Ring privilege violation on instruction fetch")

_DEFINE_EXCEPTION_HANDLER(EXCCAUSE_INSTR_PROHIBITED, "20) Cache attribute does not allow instruction fetch")

_DEFINE_EXCEPTION_HANDLER(EXCCAUSE_DTLB_MISS, "24) DTLB miss (no entry matches, hw refill also missed)")
_DEFINE_EXCEPTION_HANDLER(EXCCAUSE_DTLB_MULTIHIT, "25) DTLB multihit (many entries match)")
_DEFINE_EXCEPTION_HANDLER(EXCCAUSE_LOAD_STORE_RING, "26) Ring privilege violation on load or store")
_DEFINE_EXCEPTION_HANDLER(EXCCAUSE_LOAD_PROHIBITED, "28) Cache attribute does not allow load")
_DEFINE_EXCEPTION_HANDLER(EXCCAUSE_STORE_PROHIBITED, "29) Cache attribute does not allow store")

_DEFINE_EXCEPTION_HANDLER(EXCCAUSE_CP0_DISABLED, "32) Access to coprocessor 0 when it is disabled")
_DEFINE_EXCEPTION_HANDLER(EXCCAUSE_CP1_DISABLED, "33) Access to coprocessor 1 when it is disabled")
_DEFINE_EXCEPTION_HANDLER(EXCCAUSE_CP2_DISABLED, "34) Access to coprocessor 2 when it is disabled")
_DEFINE_EXCEPTION_HANDLER(EXCCAUSE_CP3_DISABLED, "35) Access to coprocessor 3 when it is disabled")
_DEFINE_EXCEPTION_HANDLER(EXCCAUSE_CP4_DISABLED, "36) Access to coprocessor 4 when it is disabled")
_DEFINE_EXCEPTION_HANDLER(EXCCAUSE_CP5_DISABLED, "37) Access to coprocessor 5 when it is disabled")
_DEFINE_EXCEPTION_HANDLER(EXCCAUSE_CP6_DISABLED, "38) Access to coprocessor 6 when it is disabled")
_DEFINE_EXCEPTION_HANDLER(EXCCAUSE_CP7_DISABLED, "39) Access to coprocessor 7 when it is disabled")

#define _INSTALL_EXCEPTION_HANDLER(name) \
_xtos_set_exception_handler(name, _VspExceptionHandler_##name)

static void _VspInstallExceptionHandler(void)
{
    _INSTALL_EXCEPTION_HANDLER(EXCCAUSE_ILLEGAL);
//    _INSTALL_EXCEPTION_HANDLER(EXCCAUSE_SYSCALL);
    _INSTALL_EXCEPTION_HANDLER(EXCCAUSE_INSTR_ERROR);
    _INSTALL_EXCEPTION_HANDLER(EXCCAUSE_LOAD_STORE_ERROR);
//    _INSTALL_EXCEPTION_HANDLER(EXCCAUSE_LEVEL1_INTERRUPT);
//    _INSTALL_EXCEPTION_HANDLER(EXCCAUSE_ALLOCA);
    _INSTALL_EXCEPTION_HANDLER(EXCCAUSE_DIVIDE_BY_ZERO);
    _INSTALL_EXCEPTION_HANDLER(EXCCAUSE_PRIVILEGED);
    _INSTALL_EXCEPTION_HANDLER(EXCCAUSE_UNALIGNED);
    _INSTALL_EXCEPTION_HANDLER(EXCCAUSE_INSTR_DATA_ERROR);
    _INSTALL_EXCEPTION_HANDLER(EXCCAUSE_LOAD_STORE_DATA_ERROR);
    _INSTALL_EXCEPTION_HANDLER(EXCCAUSE_INSTR_ADDR_ERROR);
    _INSTALL_EXCEPTION_HANDLER(EXCCAUSE_LOAD_STORE_ADDR_ERROR);
    _INSTALL_EXCEPTION_HANDLER(EXCCAUSE_ITLB_MISS);
    _INSTALL_EXCEPTION_HANDLER(EXCCAUSE_ITLB_MULTIHIT);
    _INSTALL_EXCEPTION_HANDLER(EXCCAUSE_INSTR_RING);
    _INSTALL_EXCEPTION_HANDLER(EXCCAUSE_INSTR_PROHIBITED);
    _INSTALL_EXCEPTION_HANDLER(EXCCAUSE_DTLB_MISS);
    _INSTALL_EXCEPTION_HANDLER(EXCCAUSE_DTLB_MULTIHIT);
    _INSTALL_EXCEPTION_HANDLER(EXCCAUSE_LOAD_STORE_RING);
    _INSTALL_EXCEPTION_HANDLER(EXCCAUSE_LOAD_PROHIBITED);
    _INSTALL_EXCEPTION_HANDLER(EXCCAUSE_STORE_PROHIBITED);
    _INSTALL_EXCEPTION_HANDLER(EXCCAUSE_CP0_DISABLED);
    _INSTALL_EXCEPTION_HANDLER(EXCCAUSE_CP1_DISABLED);
    _INSTALL_EXCEPTION_HANDLER(EXCCAUSE_CP2_DISABLED);
    _INSTALL_EXCEPTION_HANDLER(EXCCAUSE_CP3_DISABLED);
    _INSTALL_EXCEPTION_HANDLER(EXCCAUSE_CP4_DISABLED);
    _INSTALL_EXCEPTION_HANDLER(EXCCAUSE_CP5_DISABLED);
    _INSTALL_EXCEPTION_HANDLER(EXCCAUSE_CP6_DISABLED);
    _INSTALL_EXCEPTION_HANDLER(EXCCAUSE_CP7_DISABLED);
}

#endif

//=================================================================================================

#define TASK_QUEUE_BUFFER_SIZE 256

static unsigned int s_task_queue_buffer[TASK_QUEUE_BUFFER_SIZE];
static VSP_QUEUE s_task_queue;

static void _VspMcuMessageHandler()
{
    VSP_MSG_HEADER message_header;
    message_header.value = DspReadReg(REG_MCU_REG0);

    if(message_header.type == VMT_MD_HALT) {
        unsigned int value;
        while (VspQueueGet(&s_task_queue, &value));
//        XT_WAITI(0);
    }
#ifdef CONFIG_VSP_VPA_NEED_AUTHORIZE_KEY
    else if (message_header.type == VMT_MD_REQUEST_AUTHORIZE_KEY_DONE) {
        extern void VspRequestAuthorizeKeyDone(void);
        VspRequestAuthorizeKeyDone();
        MCU_DSP_INT mcu_dsp_clear = {.value = 0};
        mcu_dsp_clear.vsp_flag = 1;
        DspWriteReg(REG_MCU_DSP_CLEAR, mcu_dsp_clear.value);
        return;
    }
#endif
    if ((message_header.size + 1) < VspQueueGetFreeSize(&s_task_queue)) {
        // Put Message to circular queue
        VspQueuePut(&s_task_queue, message_header.value);
        for (int i = 0; i < message_header.size; i++) {
            VspQueuePut(&s_task_queue, DspReadReg(REG_MCU_REG1 + i * 4));
        }
    }
    else {
        //printf("Work Queue is Full!\n");
    }

    MCU_DSP_INT mcu_dsp_clear = {.value = 0};
    mcu_dsp_clear.vsp_flag = 1;
    DspWriteReg(REG_MCU_DSP_CLEAR, mcu_dsp_clear.value);
}

//=================================================================================================
#if defined(CONFIG_DSP_ENABLE_PROCESS_CYCLE_STATISTIC)||defined(CONFIG_DSP_ENABLE_CTC_CYCLE_STATISTIC)
static struct {
    unsigned int ctx_cycles;            // cycles per context;
    unsigned int cur_cycles;            // cycles used by last context;
    unsigned int max_cycles;            // maxium cycles used;
    unsigned int min_cycles;            // minium cycles used;
} s_dsp_cycles = {0};

static void _VspDspCyclesInit(unsigned int context_duration)
{
#if defined(CONFIG_DSP_FREQUENCE_100M)
    s_dsp_cycles.ctx_cycles = context_duration * 100000;
#elif defined(CONFIG_DSP_FREQUENCE_150M)
    s_dsp_cycles.ctx_cycles = context_duration * 150000;
#elif defined(CONFIG_DSP_FREQUENCE_200M)
    s_dsp_cycles.ctx_cycles = context_duration * 200000;
#elif defined(CONFIG_DSP_FREQUENCE_400M)
    s_dsp_cycles.ctx_cycles = context_duration * 400000;
#elif defined(CONFIG_DSP_FREQUENCE_516M)
    s_dsp_cycles.ctx_cycles = context_duration * 516000;
#endif
    s_dsp_cycles.max_cycles = 0;
    s_dsp_cycles.min_cycles = s_dsp_cycles.ctx_cycles;
    s_dsp_cycles.cur_cycles = 0;
}
#endif

int __attribute__((weak)) VspProcessNoisy (VSP_CONTEXT *context) {return 0;}

static int _VspProcess(VSP_PROCESS_TYPE type, VSP_CONTEXT *context, unsigned int size)
{
#ifdef CONFIG_DSP_ENABLE_PROCESS_CYCLE_STATISTIC
    unsigned int ccount_begin = xthal_get_ccount();
#endif

    xthal_dcache_region_invalidate(context, size);
    if (!context->ctx_header) {
        printf(LOG_TAG"ctx_header is NULL\n");
        return -1;
    }

    xthal_dcache_region_invalidate(context->ctx_header, sizeof(VSP_CONTEXT_HEADER));
    int result = -1;
    switch (type)
    {
        case VSP_PROCESS_ACTIVE:
            result = VspProcessActive(context);
            break;
        case VSP_PROCESS_STANDBY:
            result = VspProcessStandby(context);
            break;
        case VSP_PROCESS_TALKING:
            result = VspProcessTalking(context);
            break;
        case VSP_PROCESS_TEST:
            result = VspProcessTest(context);
            break;
        case VSP_PROCESS_NOISY:
            result = VspProcessNoisy(context);
            break;
#ifdef CONFIG_VSP_ENABLE_MODEM
        case VSP_PROCESS_MODEM:
            result = VspProcessModem(context);
            break;
#endif
        default:
            break;
    }
    xthal_dcache_region_writeback(context, size);

#ifdef CONFIG_DSP_ENABLE_PROCESS_CYCLE_STATISTIC
    unsigned int ccount_end = xthal_get_ccount();
    s_dsp_cycles.cur_cycles = ccount_begin < ccount_end ? (ccount_end - ccount_begin) : (~0 - ccount_begin + ccount_end);
    if (s_dsp_cycles.cur_cycles > s_dsp_cycles.max_cycles)
        s_dsp_cycles.max_cycles = s_dsp_cycles.cur_cycles;
    if (s_dsp_cycles.cur_cycles < s_dsp_cycles.min_cycles)
        s_dsp_cycles.min_cycles = s_dsp_cycles.cur_cycles;

    if (s_dsp_cycles.ctx_cycles) {
        float max_load = 100.0f * s_dsp_cycles.max_cycles / s_dsp_cycles.ctx_cycles;
        float min_load = 100.0f * s_dsp_cycles.min_cycles / s_dsp_cycles.ctx_cycles;
        float cur_load = 100.0f * s_dsp_cycles.cur_cycles / s_dsp_cycles.ctx_cycles;
        printf("Context Load: %.2f%% < %.2f%% < %.2f%%\n", min_load, cur_load, max_load);
    }
#endif

#ifdef CONFIG_DSP_ENABLE_HEAP_MEMORY_MONITOR
    VspHeapMonitorRun();
#endif
    return result;
}

//=================================================================================================

int main(int argc, char **argv)
{
    // Clear BSS Section
    extern int _bss_start , _bss_end;
    memset(&_bss_start, 0, (unsigned int)&_bss_end - (unsigned int)&_bss_start);

#ifdef CONFIG_DSP_ENABLE_HEAP_MEMORY_MONITOR
    VspHeapMonitorInit();
#endif

    DspLogInit();

#ifdef CONFIG_DSP_ENABLE_EXCEPTION_HANDLER
    int exception = setjmp(s_jump_env);
    if (exception) {
        printf("Exception %d was invoked before its handler is installed, Halt!\n", exception - 1);
        return 0;
    }
    _VspInstallExceptionHandler();
#endif

    // Initialize the task queue
    VspQueueInit(&s_task_queue, s_task_queue_buffer, TASK_QUEUE_BUFFER_SIZE);

    // Register the task message interrupt handler and enable the interrupt
    McuSetVspCallback(_VspMcuMessageHandler);
    McuEnableVspCallback(1);

    printf("Voice Signal Preprocess\n");
    printf("Copyright (C) 2001-2018 NationalChip Co., Ltd\n");
    printf("ALL RIGHTS RESERVED!\n");
    printf("Hello DSP! [Mcu<->Dsp MsgVer: %0X]\n", VSP_MESSAGE_VERSION_BTW_MCU_DSP);
    printf("DSP Version [%s]\n", DSP_VERSION);
    printf("Build Time  [%s]\n", BUILD_TIME);

#ifdef CONFIG_DSP_PRINT_PUBLIC_ID
    printf("PUBLIC ID: %08X %08X\n", OtpGetValue(OTP_PUBLIC_ID_HIGH), OtpGetValue(OTP_PUBLIC_ID_LOW));
#endif
#ifdef CONFIG_DSP_PRINT_DSP_KEY
    printf("DSP KEY:   %08X %08X\n", OtpGetValue(OTP_DSP_KEY_HIGH), OtpGetValue(OTP_DSP_KEY_LOW));
#endif

    // Get the task and execute it
    while(1) {
        VSP_MSG_MCU_DSP request;
        VSP_MSG_DSP_MCU response;

        if (VspQueueGet(&s_task_queue, &request.header.value)) {
#ifdef CONFIG_DSP_ENABLE_EXCEPTION_HANDLER
            int exception = setjmp(s_jump_env);
            if (exception) {
                VspHandleException(exception - 1);
                continue;
            }
#endif
            switch (request.header.type) {
                case VMT_MD_HALT:
                    break;
                case VMT_MD_HELLO:
                {
                    printf(LOG_TAG"VMT_MD_HELLO\n");

                    if (0 == VspQueueGet(&s_task_queue, &request.hello.message_version)) continue;
                    if (0 == VspQueueGet(&s_task_queue, (unsigned int *)&request.hello.context_header_addr)) continue;
                    if (0 == VspQueueGet(&s_task_queue, &request.hello.context_header_size)) continue;

                    response.header.type = VMT_DM_HELLO_DONE;
                    response.header.magic = request.header.magic;
                    response.header.size = 1;
                    response.hello_done.message_version = VSP_MESSAGE_VERSION_BTW_MCU_DSP;

                    if (request.hello.message_version != VSP_MESSAGE_VERSION_BTW_MCU_DSP)
                        response.header.param = 1;
                    else if (request.hello.context_header_size != sizeof(VSP_CONTEXT_HEADER))
                        response.header.param = 2;
                    else {
                        xthal_dcache_region_invalidate(request.hello.context_header_addr, request.hello.context_header_size);
                        VSP_CONTEXT_HEADER *context_header = request.hello.context_header_addr;
                        if (context_header->version != VSP_CONTEXT_VERSION)
                            response.header.param = 3;
                        else {
                            response.header.param = VspInitialize(context_header);
#if defined(CONFIG_DSP_ENABLE_PROCESS_CYCLE_STATISTIC)||defined(CONFIG_DSP_ENABLE_CTC_CYCLE_STATISTIC)
                            _VspDspCyclesInit(context_header->frame_length * context_header->frame_num_per_context);
#endif
                        }
                    }

                    McuPostVspMessage(&response.header.value, response.header.size + 1);
                    break;
                }
                case VMT_MD_CLEANUP:
                {
                    printf(LOG_TAG"VMT_MD_CLEANUP\n");

#ifdef CONFIG_VSP_ENABLE_MODEM
                    VspFreeModemResources();
#endif
                    response.header.type = VMT_DM_CLEANUP_DONE;
                    response.header.param = VspCleanUp();
                    response.header.magic = request.header.magic;
                    response.header.size = 0;
                    McuPostVspMessage(&response.header.value, response.header.size + 1);

                    break;
                }
                case VMT_MD_PROCESS:
                {
                    unsigned int context_addr;
                    unsigned int context_size;
                    if (0 == VspQueueGet(&s_task_queue, &context_addr)) continue;
                    if (0 == VspQueueGet(&s_task_queue, &context_size)) continue;
                    _VspProcess(request.header.param, (VSP_CONTEXT *)context_addr, context_size);

                    response.header.type = VMT_DM_PROCESS_DONE;
                    response.header.param = request.header.param;
                    response.header.magic = request.header.magic;
                    response.header.size = sizeof(response.process_done) / sizeof(unsigned int);
                    response.process_done.context_addr = (void *)context_addr;
                    response.process_done.context_size = context_size;

                    McuPostVspMessage(&response.header.value, response.header.size + 1);
                    break;
                }
                case VMT_MD_SET_PARAM:
                {
                    unsigned int param_addr;
                    unsigned int param_size;
                    if (0 == VspQueueGet(&s_task_queue, &param_addr)) continue;
                    if (0 == VspQueueGet(&s_task_queue, &param_size)) continue;
                    VspSetParam((void *)param_addr, param_size);

                    response.header.type = VMT_DM_SET_PARAM_DONE;
                    response.header.param = request.header.param;
                    response.header.magic = request.header.magic;
                    response.header.size = sizeof(response.set_param_done) / sizeof(unsigned int);
                    response.set_param_done.param_addr = (void *)param_addr;
                    response.set_param_done.param_size = param_addr;

                    McuPostVspMessage(&response.header.value, response.header.size + 1);
                    break;
                }
#ifdef CONFIG_VSP_VPA_NEED_SNPU
                case VMT_MD_RUN_SNPU_TASK_DONE:
                {
                    unsigned int module_id;
                    unsigned int state;
                    unsigned int private_data;

                    if (0 == VspQueueGet(&s_task_queue, &module_id)) continue;
                    if (0 == VspQueueGet(&s_task_queue, &state)) continue;
                    if (0 == VspQueueGet(&s_task_queue, &private_data)) continue;
#ifdef CONFIG_DSP_ENABLE_CTC_CYCLE_STATISTIC
                    unsigned int ccount_begin;
                    unsigned int ccount_end;
                    int batch_index = module_id & 0xf;
                    if (0 == batch_index) {
                        ccount_begin = xthal_get_ccount();
                    }
#endif
                    VspSnpuCallback(module_id, state, (void *)private_data);
#ifdef CONFIG_DSP_ENABLE_CTC_CYCLE_STATISTIC
                    if (CONFIG_VSP_VPA_ARACH_BEAMFORMING_BATCH_NUM - 1 == batch_index) {
                        ccount_end = xthal_get_ccount();
                        s_dsp_cycles.cur_cycles = ccount_begin < ccount_end ? (ccount_end - ccount_begin) : (~0 - ccount_begin + ccount_end);
                        if (s_dsp_cycles.cur_cycles > s_dsp_cycles.max_cycles)
                            s_dsp_cycles.max_cycles = s_dsp_cycles.cur_cycles;
                        if (s_dsp_cycles.cur_cycles < s_dsp_cycles.min_cycles)
                            s_dsp_cycles.min_cycles = s_dsp_cycles.cur_cycles;

                        if (s_dsp_cycles.ctx_cycles) {
                            float max_load = 100.0f * s_dsp_cycles.max_cycles / s_dsp_cycles.ctx_cycles;
                            float min_load = 100.0f * s_dsp_cycles.min_cycles / s_dsp_cycles.ctx_cycles;
                            float cur_load = 100.0f * s_dsp_cycles.cur_cycles / s_dsp_cycles.ctx_cycles;
                            printf("Ctc Load: %.2f%% < %.2f%% < %.2f%%\n", min_load, cur_load, max_load);
                        }
                    }
#endif
                    break;
                }
#endif
                case VMT_MD_REQUEST_FLASH_BRIDGE_DONE:
                {
                    // request.header.param == -1 or can not received this message, mean's Failed
                    // request.header.param == 0 : write; request.header.param == 1 : read;
                    if (0 == VspQueueGet(&s_task_queue, (unsigned int *)&request.response_flash_bridge.addr)) continue;
                    if (0 == VspQueueGet(&s_task_queue, (unsigned int *)&request.response_flash_bridge.size)) continue;
                    break;
                }
                default:
                {
                    // Unknown Message
                    printf(LOG_TAG"UNKNOWN_MESSAGE\n");
                    unsigned int message_body;
                    for (int i = 0; i < request.header.size; i++) {
                        if (0 == VspQueueGet(&s_task_queue, &message_body)) break;
                    }
                    break;
                }
            }
        }
        else {
            // No task, we let dsp enter wait mode
            // DspWriteReg(CPU_INT_EN, 1 << 31);
#ifdef CONFIG_DSP_PRINT_SUSPEND_RESUME
            printf("Suspend...");
# ifdef CONFIG_DSP_ENABLE_WAITI
            XT_WAITI(0);
# endif
            printf("Resume\n");
#else
# ifdef CONFIG_DSP_ENABLE_WAITI
            XT_WAITI(0);
# endif
#endif
        }
    }

    return 0;
}
