/* Voice Signal Preprocess
 * Copyright (C) 2001-2020 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_core.c: VSP Core Implement
 *
 */

#include <autoconf.h>

#include <mcu_regs.h>
#include <vsp_message.h>
#include <vsp_command.h>
#include <base_addr.h>
#include <vsp_firmware.h>

#include <linux/completion.h>
#include <linux/interrupt.h>
#include <linux/sched.h>
#include <linux/io.h>
#include <linux/dma-mapping.h>
#include <linux/platform_device.h>

#include "common/log.h"
#include "common/osdep.h"
#include "common/dma.h"

#include "vsp_core.h"

#include <vsp_param.h>

#ifdef CONFIG_CPU_DRV_LINK_DSP_FIRMWARE

#include <dsp_ptcm.h>
#include <dsp_dtcm.h>
#include <dsp_sram.h>
#ifdef CONFIG_DSP_ENABLE_DDR
#include <dsp_ddr.h>
#endif

static const VMB_CM_LOAD_DSP s_dsp_firmware = {
    .ptcm_addr = (void *)dsp_ptcm,
    .ptcm_size = sizeof(dsp_ptcm),
    .dtcm_addr = (void *)dsp_dtcm,
    .dtcm_size = sizeof(dsp_dtcm),
    .sram_addr = (void *)dsp_sram,
    .sram_size = sizeof(dsp_sram),
    .sram_base = (void *)((CONFIG_SOC_SRAM_SIZE_KB - CONFIG_DSP_SRAM_SIZE_KB) * 1024),
#ifdef CONFIG_DSP_ENABLE_DDR
    .ddr_addr  = (void *)dsp_ddr,
    .ddr_size  = sizeof(dsp_ddr),
    .ddr_base  = (void *)(CONFIG_DSP_LOAD_FRAM_DDR)
#else
    .ddr_addr  = (void *)0,
    .ddr_size  = 0,
    .ddr_base  = (void *)0
#endif
};

#endif

#ifdef CONFIG_CPU_DRV_LINK_MCU_FIRMWARE

#include <mcu_main.h>

static const VMB_CM_LOAD_MCU s_mcu_firmware = {
    .main_addr = (void *)mcu_main_bin,
    .main_size = sizeof(mcu_main_bin),
};

#endif

typedef struct {
    void                   *virt_addr;
    unsigned long           phys_addr;
    unsigned long           size;
} VSP_CORE_BUFFER;

// Maybe list is better, but more complex
typedef struct {
    VSP_CORE_CALLBACK       callback;
    void                   *private_data;
} VSP_CORE_CALLBACK_ITEM;

#define VSP_CORE_CALLBACK_NUM 4

struct VspCore {
    /* I/O related */
    struct device          *dev;
    void __iomem           *regs;
    int                     irq;
    volatile MCU_INT_REGS  *mcu_int_regs;
    volatile unsigned int  *a7_ck_regs;
    unsigned int            a7_ck_regs_size;
    volatile unsigned int  *ck_a7_regs;
    unsigned int            ck_a7_regs_size;

    /* Request & response related */
    gx_mutex_t              request_mutex;
    struct completion       request_completion;
    unsigned long           request_timeout;
    unsigned int            request_magic;
    VSP_MSG_MCU_CPU        *response;

    /* Buffer related */
    VMB_MC_MCU_INFO         mcu_info;
    unsigned int            frame_size;                 /* bytes */
    unsigned int            channel_size;               /* bytes */
    unsigned int            output_size;                /* bytes */
    VSP_CORE_BUFFER         all_buffer;
    VSP_CORE_BUFFER         mic_buffer;
    VSP_CORE_BUFFER         ref_buffer;
    VSP_CORE_BUFFER         spk_buffer;
    VSP_CORE_BUFFER         ctx_buffer;
    VSP_CORE_BUFFER         ctx_header;
    VSP_CORE_BUFFER         log_buffer;
    VSP_CORE_BUFFER         tmp_buffer;

    int                     context_index;
    wait_queue_head_t       vsp_wait_queue;
    VSP_CORE_CALLBACK_ITEM  callbacks[VSP_CORE_CALLBACK_NUM];

    /* Workmode related */
    VSP_MODE_TYPE           current_mode;
    unsigned int            open_count;

    /* LED related */
    VSP_CORE_BUFFER         led_queue_buffer;
    VSP_CORE_BUFFER         led_frame_buffer;
    VSP_LED_QUEUE          *led_queue;
    gx_mutex_t              led_queue_mutex;
    wait_queue_head_t       led_queue_wait_queue;

    /* CMD related */
    int                     command_index;
    VSP_CORE_BUFFER         cmd_buffer;
    VSP_CORE_BUFFER         cmd_header;
    wait_queue_head_t       cmd_wait_queue;
};

struct VspHandle {
    VSP_CORE               *vsp_core;
    struct mutex            mutex;
    int                     context_read_index;
    int                     context_write_index;
    int                     command_read_index;
    int                     command_write_index;
    unsigned long           timeout;
};

static VSP_CORE s_vsp_core = {0};

//=================================================================================================

#if 0
static void _VspDumpCKA7IRQFlags(CK_A7_INT flags)
{
    printk("    ck_dw_uart1_int:        %d\n", flags.bits.ck_dw_uart1_int);
    printk("    ck_dw_uart2_int:        %d\n", flags.bits.ck_dw_uart2_int);
    printk("    ck_dw_i2c1_int:         %d\n", flags.bits.ck_dw_i2c1_int);
    printk("    ck_dw_i2c2_int:         %d\n", flags.bits.ck_dw_i2c2_int);
    printk("    ck_dw_spi_int:          %d\n", flags.bits.ck_dw_spi_int);
    printk("    ck_count1_int:          %d\n", flags.bits.ck_count1_int);
    printk("    ck_eport1_int:          %d\n", flags.bits.ck_eport1_int);
    printk("    ck_dma_int:             %d\n", flags.bits.ck_dma_int);
    printk("    snpu_int:               %d\n", flags.bits.snpu_int);
    printk("    audio_int:              %d\n", flags.bits.audio_int);
    printk("    mtc_int:                %d\n", flags.bits.mtc_int);
    printk("    dsp_int:                %d\n", flags.bits.dsp_int);
    printk("    audio_play_int:         %d\n", flags.bits.audio_play_int);
    printk("    usb_slave_wuintreq:     %d\n", flags.bits.audio_int);
    printk("    usb_slave_int_req:      %d\n", flags.bits.mtc_int);
    printk("    usb_dma_int_req:        %d\n", flags.bits.dsp_int);
    printk("    vsp_flag:               %d\n", flags.bits.vsp_flag);
}

static int _VspDumpRegs(void *reg_base, int detail)
{
    int i;
    printk("==========================================================\n");

    // CPU_INT_REGS
    volatile MCU_INT_REGS *mcu_int_regs = (volatile MCU_INT_REGS *)(reg_base + REG_OFFSET_A7_CK_INT);
    printk("[%08X]A7_CK_INT:                              %08X\n", (uint32_t)&mcu_int_regs->a7_ck_int, mcu_int_regs->a7_ck_int.value);
    printk("[%08X]A7_CK_CLEAR:                            %08X\n", (uint32_t)&mcu_int_regs->a7_ck_clear, mcu_int_regs->a7_ck_clear.value);
    printk("[%08X]A7_CK_ENABLE:                           %08X\n", (uint32_t)&mcu_int_regs->a7_ck_enable, mcu_int_regs->a7_ck_enable.value);
    printk("----------------------------------------------------------\n");
    printk("[%08X]CK_A7_INT:                              %08X\n", (uint32_t)&mcu_int_regs->ck_a7_int, mcu_int_regs->ck_a7_int.value);
    if (detail) _VspDumpCKA7IRQFlags(mcu_int_regs->ck_a7_int);
    printk("[%08X]CK_A7_CLEAR:                            %08X\n", (uint32_t)&mcu_int_regs->ck_a7_clear, mcu_int_regs->ck_a7_clear.value);
    //if (detail) _VspDumpCKA7IRQFlags(cpu_int_regs->ck_a7_clear);
    printk("[%08X]CK_A7_ENABLE:                           %08X\n", (uint32_t)&mcu_int_regs->ck_a7_enable, mcu_int_regs->ck_a7_enable.value);
    if (detail) _VspDumpCKA7IRQFlags(mcu_int_regs->ck_a7_enable);

    printk("----------------------------------------------------------\n");
    volatile unsigned int *a7_ck_regs = (volatile unsigned int *)(reg_base + REG_OFFSET_A7_REG_DATA00);
    for (i = 0; i < 8; i++)
        printk("[%08X]A7_CK_REG%02d:                            %08X\n", (uint32_t)&a7_ck_regs[i], i, a7_ck_regs[i]);
    printk("----------------------------------------------------------\n");

    volatile unsigned int *ck_a7_regs = (volatile unsigned int *)(reg_base + REG_OFFSET_A7_REG_DATA08);
    for (i = 0; i < 8; i++)
        printk("[%08X]CK_A7_REG%02d:                            %08X\n", (uint32_t)&ck_a7_regs[i], i, ck_a7_regs[i]);

    printk("==========================================================\n");
    return 0;
}
#endif

//=================================================================================================
// Send a request to MCU and wait response from MCU
static int _VspSendMcuRequest(VSP_CORE *vsp_core, VSP_MSG_CPU_MCU *request, VSP_MSG_MCU_CPU *response)
{
    int i = 0;
    int result = -1;
    unsigned int *request_buffer = &request->header.value;

    mutex_lock(&vsp_core->request_mutex);

    request->header.magic = vsp_core->request_magic++;

    // Wait until the previous message will be processed
    while (vsp_core->mcu_int_regs->a7_ck_int.bits.vsp_flag) {
        mdelay(10);
        if (i++ > 3) {
            LogFormat(ERROR, "MCU may be dead!\n");
            mutex_unlock(&vsp_core->request_mutex);
            return -1;
        }
    }

    // Copy message data to register
    for (i = 0; i <= request->header.size; i++)
        vsp_core->a7_ck_regs[i] = request_buffer[i];

    // Setup the response buffer, reinit the completion and trigger the MCU
    vsp_core->response = response;
    init_completion(&vsp_core->request_completion);
    vsp_core->mcu_int_regs->a7_ck_int.bits.vsp_flag = 1;

    // wait for the completion is invoked
    if (wait_for_completion_timeout(&vsp_core->request_completion, vsp_core->request_timeout)) {
        // We get response
        if (response->header.magic == request->header.magic)
            result = 0;
    }

    vsp_core->response = NULL;
    mutex_unlock(&vsp_core->request_mutex);
    return result;
}

// Post a request to MCU
static int _VspPostMcuRequest(VSP_CORE *vsp_core, VSP_MSG_CPU_MCU *request)
{
    int i = 0;
    unsigned int *request_buffer = &request->header.value;

    mutex_lock(&vsp_core->request_mutex);

    request->header.magic = vsp_core->request_magic++;

    // Wait until the previous message will be processed
    while (vsp_core->mcu_int_regs->a7_ck_int.bits.vsp_flag) {
        mdelay(10);
        if (i++ > 3) {
            LogFormat(ERROR, "MCU may be dead!\n");
            mutex_unlock(&vsp_core->request_mutex);
            return -1;
        }
    }

    // Copy message data to register
    for (i = 0; i <= request->header.size; i++)
        vsp_core->a7_ck_regs[i] = request_buffer[i];

    // Invoke the interrupt to MCU;
    vsp_core->mcu_int_regs->a7_ck_int.bits.vsp_flag = 1;

    mutex_unlock(&vsp_core->request_mutex);
    return 0;
}

//-------------------------------------------------------------------------------------------------

static int _VspCoreCheckMCU(VSP_CORE *vsp_core)
{
    VSP_MSG_CPU_MCU request;
    VSP_MSG_MCU_CPU response;

    // Send HELLO to MCU
    request.header.type = VMT_CM_HELLO;
    request.header.param = 0;
    request.header.size = sizeof(VMB_CM_HELLO) / sizeof(unsigned int);
    request.hello.message_version = VSP_MESSAGE_VERSION_BTW_MCU_CPU;

    if (_VspSendMcuRequest(vsp_core, &request, &response)) {
        LogFormat(ERROR, "Request HELLO Failed!\n");
        return -1;
    }

    if (response.mcu_info.message_version != VSP_MESSAGE_VERSION_BTW_MCU_CPU) {
        LogFormat(ERROR, "The MCU's Message Version is %0X, but we use %X!\n",
                  response.mcu_info.message_version,
                  VSP_MESSAGE_VERSION_BTW_MCU_CPU);
        return -1;
    }

    return 0;
}

static int _VspCoreSwitchMode(VSP_CORE *vsp_core, VSP_MODE_TYPE type)
{
    VSP_MSG_CPU_MCU request;
    VSP_MSG_MCU_CPU response;

    if (vsp_core->current_mode == type)
        return 0;

    // Send SWITCH_MODE to MCU
    request.header.type = VMT_CM_SWITCH_MODE;
    request.header.param = type;
    request.header.size = 0;
    if(_VspSendMcuRequest(vsp_core, &request, &response)) {
        LogFormat(ERROR, "Request SWITCH_MODE Failed!\n");
        return -1;
    }

    vsp_core->current_mode = response.header.param;
    if (response.header.param != type) {
        LogFormat(ERROR, "MCU didn't switch to %d mode, it is in %d mode!\n",
                  type, response.header.param);
        return -1;
    }

    // Reset some staff
    vsp_core->context_index = -1;
    vsp_core->command_index = -1;

    return 0;
}

static int _VspCoreInitilizeBuffer(VSP_CORE *vsp_core)
{
    VSP_MSG_CPU_MCU request;
    VSP_MSG_MCU_CPU response;

    // Send HELLO to MCU
    request.header.type = VMT_CM_HELLO;
    request.header.param = 0;
    request.header.size = sizeof(VMB_CM_HELLO) / sizeof(unsigned int);
    request.hello.message_version = VSP_MESSAGE_VERSION_BTW_MCU_CPU;

    if (_VspSendMcuRequest(vsp_core, &request, &response)) {
        LogFormat(ERROR, "Request Hello Failed! %s %d\n", __FUNCTION__, __LINE__);
        return -1;
    }

    if (response.mcu_info.message_version != VSP_MESSAGE_VERSION_BTW_MCU_CPU) {
        LogFormat(ERROR, "The MCU firmware is not compatiable with us! %s %d\n", __FUNCTION__, __LINE__);
        return -1;
    }

    LogFormat(INFO, "==========================================================\n");
    LogFormat(INFO, "Input Sample Rate:     %d (Hz)\n", response.mcu_info.sample_rate);
    LogFormat(INFO, "MIC Channel Number:    %d\n", response.mcu_info.mic_num);
    LogFormat(INFO, "REF Channel Number:    %d\n", response.mcu_info.ref_num);
    LogFormat(INFO, "SPK Channel Number:    %d\n", response.mcu_info.spk_num);
    LogFormat(INFO, "Output Sample Rate:    %d (Hz)\n", response.mcu_info.sample_rate);
    LogFormat(INFO, "OUT Channel Number:    %d\n", response.mcu_info.out_num);
    LogFormat(INFO, "Audio Frame Length:    %d (ms)\n", response.mcu_info.frame_length);
    LogFormat(INFO, "Channel Frame Number:  %d\n", response.mcu_info.frame_num);
    LogFormat(INFO, "Context Frame Number:  %d\n", response.mcu_info.frame_num_per_context);
    LogFormat(INFO, "Context Size:          %d (Bytes)\n", response.mcu_info.context_size);
    LogFormat(INFO, "Context Number:        %d\n", response.mcu_info.context_num);
    LogFormat(INFO, "Log Buffer Size:       %d (Bytes)\n", response.mcu_info.log_buffer_size);
    LogFormat(INFO, "Temp Buffer Size:      %d (Bytes)\n", response.mcu_info.tmp_buffer_size * 4096);
    LogFormat(INFO, "----------------------------------------------------------\n");
    LogFormat(INFO, "LED Number:            %d\n", response.mcu_info.led_number);
    LogFormat(INFO, "LED Queue Length:      %d\n", response.mcu_info.led_queue_length);
    LogFormat(INFO, "----------------------------------------------------------\n");
    LogFormat(INFO, "CMD Number:            %d\n", response.mcu_info.cmd_num);
    LogFormat(INFO, "CMD Size:              %d (Bytes)\n", response.mcu_info.cmd_size);
    LogFormat(INFO, "CMD Data size:         %d (4KBytes)\n", response.mcu_info.cmd_data_size);
    LogFormat(INFO, "==========================================================\n");

    // Alloc continues pages
    vsp_core->mcu_info = response.mcu_info;
    vsp_core->frame_size = vsp_core->mcu_info.frame_length * vsp_core->mcu_info.sample_rate / 1000 * sizeof(short);
    vsp_core->channel_size = vsp_core->frame_size * vsp_core->mcu_info.frame_num;
    vsp_core->output_size = vsp_core->frame_size * vsp_core->mcu_info.frame_num_per_context;

    vsp_core->mic_buffer.size = vsp_core->channel_size * vsp_core->mcu_info.mic_num;
    vsp_core->ref_buffer.size = vsp_core->channel_size * vsp_core->mcu_info.ref_num;
    vsp_core->spk_buffer.size = vsp_core->channel_size * vsp_core->mcu_info.spk_num;
    vsp_core->ctx_buffer.size = vsp_core->mcu_info.context_size * vsp_core->mcu_info.context_num;
    vsp_core->log_buffer.size = vsp_core->mcu_info.log_buffer_size;
    vsp_core->tmp_buffer.size = vsp_core->mcu_info.tmp_buffer_size * 4 * 1024;
    vsp_core->ctx_header.size = sizeof(VSP_CONTEXT_HEADER);

    vsp_core->led_queue_buffer.size = sizeof(VSP_LED_QUEUE);
    vsp_core->led_frame_buffer.size = (vsp_core->mcu_info.led_number * sizeof(VSP_LED_PIXEL) + sizeof(VSP_LED_FRAME_HEADER)) * vsp_core->mcu_info.led_queue_length;

    vsp_core->cmd_buffer.size = vsp_core->mcu_info.cmd_num * vsp_core->mcu_info.cmd_size;
    vsp_core->cmd_header.size = sizeof(VSP_COMMAND_HEADER);

    vsp_core->all_buffer.size  = vsp_core->mic_buffer.size + vsp_core->ref_buffer.size + vsp_core->spk_buffer.size;
    vsp_core->all_buffer.size += vsp_core->ctx_buffer.size + vsp_core->log_buffer.size + vsp_core->ctx_header.size;
    vsp_core->all_buffer.size += vsp_core->tmp_buffer.size;
    vsp_core->all_buffer.size += vsp_core->led_queue_buffer.size + vsp_core->led_frame_buffer.size;
    vsp_core->all_buffer.size += vsp_core->cmd_buffer.size + vsp_core->cmd_header.size;

    if (vsp_core->all_buffer.size < 4096)
        vsp_core->all_buffer.size = 4096;
#ifdef CONFIG_CPU_DRV_CMA_BY_DMA_ALLOC_COHERENT
    vsp_core->all_buffer.virt_addr = dma_alloc_coherent(s_vsp_core.dev, vsp_core->all_buffer.size,
                                                        (dma_addr_t*)&vsp_core->all_buffer.phys_addr, GFP_KERNEL);
#else
    vsp_core->all_buffer.virt_addr = (void *)__get_free_pages(GFP_KERNEL | __GFP_REPEAT, get_order(vsp_core->all_buffer.size));
    vsp_core->all_buffer.phys_addr = virt_to_phys(vsp_core->all_buffer.virt_addr);
#endif
    if (!vsp_core->all_buffer.virt_addr) {
        LogFormat(ERROR, "Can't allocate %ld bytes for VSP!\n", vsp_core->all_buffer.size);
        return -1;
    }
    LogFormat(INFO, "Allocated %ld bytes for VSP.\n", vsp_core->all_buffer.size);

    // VSP Buffers
    vsp_core->mic_buffer.virt_addr = (void *)vsp_core->all_buffer.virt_addr;
    vsp_core->ref_buffer.virt_addr = vsp_core->mic_buffer.virt_addr + vsp_core->mic_buffer.size;
    vsp_core->spk_buffer.virt_addr = vsp_core->ref_buffer.virt_addr + vsp_core->ref_buffer.size;
    vsp_core->ctx_buffer.virt_addr = vsp_core->spk_buffer.virt_addr + vsp_core->spk_buffer.size;
    vsp_core->log_buffer.virt_addr = vsp_core->ctx_buffer.virt_addr + vsp_core->ctx_buffer.size;
    vsp_core->ctx_header.virt_addr = vsp_core->log_buffer.virt_addr + vsp_core->log_buffer.size;
    vsp_core->tmp_buffer.virt_addr = vsp_core->ctx_header.virt_addr + vsp_core->ctx_header.size;

    vsp_core->mic_buffer.phys_addr = vsp_core->all_buffer.phys_addr;
    vsp_core->ref_buffer.phys_addr = vsp_core->mic_buffer.phys_addr + vsp_core->mic_buffer.size;
    vsp_core->spk_buffer.phys_addr = vsp_core->ref_buffer.phys_addr + vsp_core->ref_buffer.size;
    vsp_core->ctx_buffer.phys_addr = vsp_core->spk_buffer.phys_addr + vsp_core->spk_buffer.size;
    vsp_core->log_buffer.phys_addr = vsp_core->ctx_buffer.phys_addr + vsp_core->ctx_buffer.size;
    vsp_core->ctx_header.phys_addr = vsp_core->log_buffer.phys_addr + vsp_core->log_buffer.size;
    vsp_core->tmp_buffer.phys_addr = vsp_core->ctx_header.phys_addr + vsp_core->ctx_header.size;    // end is tmp_buffer

    // Send SET_BUFFER to MCU
    request.header.type     = VMT_CM_SET_BUFFER;
    request.header.param    = VSP_BUFFER_VSP;
    request.header.size     = sizeof(VMB_CM_SET_BUFFER_VSP) / sizeof(unsigned int);
    request.set_buffer_vsp.mic_buffer = (void *)vsp_core->mic_buffer.phys_addr;
    request.set_buffer_vsp.ref_buffer = (void *)vsp_core->ref_buffer.phys_addr;
    request.set_buffer_vsp.spk_buffer = (void *)vsp_core->spk_buffer.phys_addr;
    request.set_buffer_vsp.ctx_buffer = (void *)vsp_core->ctx_buffer.phys_addr;
    request.set_buffer_vsp.log_buffer = (void *)vsp_core->log_buffer.phys_addr;
    request.set_buffer_vsp.ctx_header = (void *)vsp_core->ctx_header.phys_addr;
    request.set_buffer_vsp.tmp_buffer = (void *)vsp_core->tmp_buffer.phys_addr;

    request.set_buffer_vsp.total_size = (unsigned int)vsp_core->mic_buffer.size + vsp_core->ref_buffer.size + vsp_core->spk_buffer.size
                                        + vsp_core->ctx_buffer.size + vsp_core->log_buffer.size
                                        + vsp_core->ctx_header.size + vsp_core->tmp_buffer.size;

    if (_VspSendMcuRequest(vsp_core, &request, &response)) {
        LogFormat(ERROR, "Request SET_BUFFER Failed! \n");
        return -1;
    }

    // LED Buffers
    vsp_core->led_frame_buffer.virt_addr = vsp_core->tmp_buffer.virt_addr + vsp_core->tmp_buffer.size;
    vsp_core->led_queue_buffer.virt_addr = vsp_core->led_frame_buffer.virt_addr + vsp_core->led_frame_buffer.size;

    vsp_core->led_frame_buffer.phys_addr = vsp_core->tmp_buffer.phys_addr + vsp_core->tmp_buffer.size;
    vsp_core->led_queue_buffer.phys_addr = vsp_core->led_frame_buffer.phys_addr + vsp_core->led_frame_buffer.size;

    vsp_core->led_queue = vsp_core->led_queue_buffer.virt_addr;
    vsp_core->led_queue->version = VSP_LED_VERSION;
    vsp_core->led_queue->frame_num = vsp_core->mcu_info.led_queue_length;
    vsp_core->led_queue->pixel_num = vsp_core->mcu_info.led_number;
    vsp_core->led_queue->write = 0;
    vsp_core->led_queue->read = 0;
    gx_dcache_clean_range((unsigned int)vsp_core->led_queue, sizeof(VSP_LED_QUEUE));

    request.header.type = VMT_CM_SET_BUFFER;
    request.header.param = VSP_BUFFER_LED;
    request.header.size = sizeof(VMB_CM_SET_BUFFER_LED) / sizeof(unsigned int);
    request.set_buffer_led.queue_buffer = (void *)vsp_core->led_queue_buffer.phys_addr;
    request.set_buffer_led.frame_buffer = (void *)vsp_core->led_frame_buffer.phys_addr;
    if (_VspSendMcuRequest(vsp_core, &request, &response)) {
        LogFormat(ERROR, "Request SET_LED_QUEUE Failed! \n");
        return -1;
    }

    // CMD Buffers
    vsp_core->cmd_buffer.virt_addr = vsp_core->led_queue_buffer.virt_addr + vsp_core->led_queue_buffer.size;
    vsp_core->cmd_header.virt_addr = vsp_core->cmd_buffer.virt_addr + vsp_core->cmd_buffer.size;

    vsp_core->cmd_buffer.phys_addr = vsp_core->led_queue_buffer.phys_addr + vsp_core->led_queue_buffer.size;
    vsp_core->cmd_header.phys_addr = vsp_core->cmd_buffer.phys_addr + vsp_core->cmd_buffer.size;

    request.header.type = VMT_CM_SET_BUFFER;
    request.header.param = VSP_BUFFER_CMD;
    request.header.size = sizeof(VMB_CM_SET_BUFFER_CMD) / sizeof(unsigned int);
    request.set_buffer_cmd.cmd_buffer = (void *)vsp_core->cmd_buffer.phys_addr;
    request.set_buffer_cmd.cmd_header = (void *)vsp_core->cmd_header.phys_addr;
    request.set_buffer_cmd.total_size = vsp_core->cmd_buffer.size + vsp_core->cmd_header.size;
    if (_VspSendMcuRequest(vsp_core, &request, &response)) {
        LogFormat(ERROR, "Request SET_CMD_BUFFER Failed! \n");
        return -1;
    }

    return 0;
}

#ifdef CONFIG_CPU_DRV_LINK_DSP_FIRMWARE
static int _VspCoreLoadDsp(VSP_CORE *vsp_core, const VMB_CM_LOAD_DSP *dsp_firmware)
{
    VSP_CORE_BUFFER dsp_buffer;
    int             result = 0;

    // allocate a continues buffer for MCU to load DSP firmware
    dsp_buffer.size = dsp_firmware->ptcm_size + dsp_firmware->dtcm_size + dsp_firmware->sram_size + dsp_firmware->ddr_size;
    if (dsp_buffer.size < 4096)
        dsp_buffer.size = 4096;

#ifdef CONFIG_CPU_DRV_CMA_BY_DMA_ALLOC_COHERENT
    dsp_buffer.virt_addr = dma_alloc_coherent(vsp_core->dev, dsp_buffer.size,
                                              (dma_addr_t*)&dsp_buffer.phys_addr, GFP_KERNEL);
#else
    dsp_buffer.virt_addr = (void *)__get_free_pages(GFP_KERNEL | __GFP_REPEAT, get_order(dsp_buffer.size));
    dsp_buffer.phys_addr = virt_to_phys(dsp_buffer.virt_addr);
#endif
    if (!dsp_buffer.virt_addr) {
        LogFormat(ERROR, "Failed to allocate %ld bytes for LOAD_DSP!\n", dsp_buffer.size);
        return -1;
    }

    // Copy DSP Content to the buffer
    {
        void *dsp_ptcm_buffer = dsp_buffer.virt_addr;
        void *dsp_dtcm_buffer = dsp_ptcm_buffer + dsp_firmware->ptcm_size;
        void *dsp_sram_buffer = dsp_dtcm_buffer + dsp_firmware->dtcm_size;
#ifdef CONFIG_DSP_ENABLE_DDR
        void *dsp_ddr_buffer  = dsp_sram_buffer + dsp_firmware->sram_size;
#endif
        memcpy(dsp_ptcm_buffer, dsp_firmware->ptcm_addr, dsp_firmware->ptcm_size);
        memcpy(dsp_dtcm_buffer, dsp_firmware->dtcm_addr, dsp_firmware->dtcm_size);
        memcpy(dsp_sram_buffer, dsp_firmware->sram_addr, dsp_firmware->sram_size);
#ifdef CONFIG_DSP_ENABLE_DDR
        memcpy(dsp_ddr_buffer,  dsp_firmware->ddr_addr,  dsp_firmware->ddr_size);
#endif
        gx_dcache_clean_range((unsigned int)dsp_buffer.virt_addr, dsp_buffer.size);
    }

    // Set Request Data
    {
        VSP_MSG_CPU_MCU request;
        VSP_MSG_MCU_CPU response;

        request.header.type = VMT_CM_LOAD_DSP;
        request.header.param = 0;
        request.header.size = sizeof(VMB_CM_LOAD_DSP) / sizeof(unsigned int);
        request.load_dsp.ptcm_addr = (void *)dsp_buffer.phys_addr;
        request.load_dsp.dtcm_addr = request.load_dsp.ptcm_addr + dsp_firmware->ptcm_size;
        request.load_dsp.sram_addr = request.load_dsp.dtcm_addr + dsp_firmware->dtcm_size;
        request.load_dsp.ddr_addr  = request.load_dsp.sram_addr + dsp_firmware->sram_size;
        request.load_dsp.ptcm_size = dsp_firmware->ptcm_size;
        request.load_dsp.dtcm_size = dsp_firmware->dtcm_size;
        request.load_dsp.sram_size = dsp_firmware->sram_size;
        request.load_dsp.sram_base = dsp_firmware->sram_base;
        request.load_dsp.ddr_size  = dsp_firmware->ddr_size;
        request.load_dsp.ddr_base  = dsp_firmware->ddr_base;

        if (_VspSendMcuRequest(vsp_core, &request, &response)) {
            LogFormat(ERROR, "Request LOAD_DSP Failed! \n");
            result = -1;
        }
    }

#ifdef CONFIG_CPU_DRV_CMA_BY_DMA_ALLOC_COHERENT
    dma_free_coherent(vsp_core->dev, dsp_buffer.size, dsp_buffer.virt_addr,
                      (dma_addr_t)dsp_buffer.phys_addr);
#else
    free_pages((unsigned long)dsp_buffer.virt_addr, get_order(dsp_buffer.size));
#endif

    return result;
}

#endif

#ifdef CONFIG_CPU_DRV_LINK_MCU_FIRMWARE
static int _VspCoreLoadMcu(VSP_CORE *vsp_core, const VMB_CM_LOAD_MCU *mcu_firmware)
{
    VSP_CORE_BUFFER mcu_buffer;
    int             result = 0;

    // allocate a continues buffer for MCU to load DSP firmware
    mcu_buffer.size = mcu_firmware->main_size;
    if (mcu_buffer.size < 4096)
        mcu_buffer.size = 4096;
#ifdef CONFIG_CPU_DRV_CMA_BY_DMA_ALLOC_COHERENT
    mcu_buffer.virt_addr = dma_alloc_coherent(vsp_core->dev, mcu_buffer.size,
                                              (dma_addr_t*)&mcu_buffer.phys_addr, GFP_KERNEL);
#else
    mcu_buffer.virt_addr = (void *)__get_free_pages(GFP_KERNEL | __GFP_REPEAT, get_order(mcu_buffer.size));
    mcu_buffer.phys_addr = virt_to_phys(mcu_buffer.virt_addr);
#endif
    if (!mcu_buffer.virt_addr) {
        LogFormat(ERROR, "Failed to allocate %ld bytes for LOAD_MCU!\n", mcu_buffer.size);
        return -1;
    }

    // Copy DSP firmware to the buffer
    memcpy(mcu_buffer.virt_addr, mcu_firmware->main_addr, mcu_firmware->main_size);
    gx_dcache_clean_range((unsigned int)mcu_buffer.virt_addr, mcu_firmware->main_size);

    {
        // Set Request Data
        VSP_MSG_CPU_MCU request;
        VSP_MSG_MCU_CPU response;

        request.header.type = VMT_CM_LOAD_MCU;
        request.header.param = 0;
        request.header.size = sizeof(VMB_CM_LOAD_MCU) / sizeof(unsigned int);
        request.load_mcu.main_addr = (void *)mcu_buffer.phys_addr;
        request.load_mcu.main_size = mcu_firmware->main_size;

        if (_VspSendMcuRequest(vsp_core, &request, &response)) {
            LogFormat(ERROR, "Request LOAD_MCU Failed!\n");
            result = -1;
        }
    }

#ifdef CONFIG_CPU_DRV_CMA_BY_DMA_ALLOC_COHERENT
    dma_free_coherent(vsp_core->dev, mcu_buffer.size, mcu_buffer.virt_addr,
                      (dma_addr_t)mcu_buffer.phys_addr);
#else
    free_pages((unsigned long)mcu_buffer.virt_addr, get_order(mcu_buffer.size));
#endif

    return result;
}
#endif

//=================================================================================================
// LED Queue
static int _VspCoreLedQueueIsFull(VSP_CORE *vsp_core)
{
    gx_dcache_inv_range((unsigned int)vsp_core->led_queue, sizeof(VSP_LED_QUEUE));
    return (((vsp_core->led_queue->write + 1) % vsp_core->led_queue->frame_num) == vsp_core->led_queue->read);
}

static int _VspCoreLedQueuePutFrame(VSP_CORE *vsp_core, const void *frame_buffer, const int frame_size)
{
    void *led_tail_frame_addr = NULL;
    int led_frame_size = vsp_core->mcu_info.led_number * sizeof(VSP_LED_PIXEL) + sizeof(VSP_LED_FRAME_HEADER);

    if (_VspCoreLedQueueIsFull(vsp_core)) {
        wait_event_interruptible(s_vsp_core.led_queue_wait_queue, !_VspCoreLedQueueIsFull(vsp_core));
    }

    mutex_lock(&vsp_core->led_queue_mutex);

    // Copy frame data into
    led_tail_frame_addr = vsp_core->led_frame_buffer.virt_addr + vsp_core->led_queue->write * led_frame_size;
    memcpy(led_tail_frame_addr, frame_buffer, frame_size);

    vsp_core->led_queue->write = (vsp_core->led_queue->write + 1) % (vsp_core->led_queue->frame_num);

    gx_dcache_clean_range((unsigned int)led_tail_frame_addr, frame_size);
    gx_dcache_clean_range((unsigned int)vsp_core->led_queue, sizeof(VSP_LED_QUEUE));

    mutex_unlock(&vsp_core->led_queue_mutex);

    return frame_size;
}

static int _VspCoreLedQueueFlush(VSP_CORE *vsp_core)
{
    mutex_lock(&vsp_core->led_queue_mutex);

    vsp_core->led_queue->write = vsp_core->led_queue->read;
    gx_dcache_clean_range((unsigned int)vsp_core->led_queue, sizeof(VSP_LED_QUEUE));

    mutex_unlock(&vsp_core->led_queue_mutex);
    return 0;
}

//=================================================================================================

#if LINUX_VERSION_CODE >= KERNEL_VERSION(2,6,22)
static irqreturn_t _VspCoreISR(int irq, void *dev_t)
#else
static irqreturn_t _VspCoreISR(int irq, void *dev_t, struct pt_regs *regs)
#endif
{
    int i;

    if (s_vsp_core.mcu_int_regs && s_vsp_core.mcu_int_regs->ck_a7_int.bits.vsp_flag) {
        volatile VSP_MSG_MCU_CPU *response = (volatile VSP_MSG_MCU_CPU *)s_vsp_core.ck_a7_regs;
        switch (response->header.type)
        {
            case VMT_MC_PROCESS_DONE:
            {   // For Voice Signal
                unsigned int frame_index;
                VSP_CONTEXT *context = (VSP_CONTEXT *)gx_phys_to_virt((unsigned long)response->process_done.context_addr);
                VSP_CONTEXT_HEADER *context_header = (VSP_CONTEXT_HEADER *)s_vsp_core.ctx_header.virt_addr;
                gx_dcache_flush_range((unsigned int)context, response->process_done.context_size);

                frame_index = context->frame_index % s_vsp_core.mcu_info.frame_num;
                for (i = 0; i < s_vsp_core.mcu_info.mic_num; i++) {
                    void *mic_buffer = s_vsp_core.mic_buffer.virt_addr + i * s_vsp_core.channel_size + frame_index * s_vsp_core.frame_size;
                    gx_dcache_inv_range((unsigned int)mic_buffer, s_vsp_core.output_size);
                }
                for (i = 0; i < s_vsp_core.mcu_info.spk_num; i++) {
                    void *spk_buffer = s_vsp_core.spk_buffer.virt_addr + i * s_vsp_core.channel_size + frame_index * s_vsp_core.frame_size;
                    gx_dcache_inv_range((unsigned int)spk_buffer, s_vsp_core.output_size);
                }
                frame_index = (frame_index + s_vsp_core.mcu_info.frame_num + context_header->ref_offset_to_mic) % s_vsp_core.mcu_info.frame_num;
                for (i = 0; i < s_vsp_core.mcu_info.ref_num; i++) {
                    void *ref_buffer = s_vsp_core.ref_buffer.virt_addr + i * s_vsp_core.channel_size + frame_index * s_vsp_core.frame_size;
                    gx_dcache_inv_range((unsigned int)ref_buffer, s_vsp_core.output_size);
                }
                s_vsp_core.context_index = context->ctx_index;
                wake_up_interruptible_all(&s_vsp_core.vsp_wait_queue);

                for (i = 0; i < VSP_CORE_CALLBACK_NUM; i++) {
                    if (s_vsp_core.callbacks[i].callback)
                        s_vsp_core.callbacks[i].callback(s_vsp_core.callbacks[i].private_data);
                }

                break;
            }
            case VMT_MC_SYNC_LED_QUEUE:
            {   // For LED queue
                gx_dcache_inv_range((unsigned int)s_vsp_core.led_queue, sizeof(VSP_LED_QUEUE));
                wake_up_interruptible_all(&s_vsp_core.led_queue_wait_queue);
                //printk("LED_QUEUE_SYNC\n");
                break;
            }
            case VMT_MC_LOG:
            {   // For Log
                if (response->header.param == 'M')
                    printk("MCU: %s", response->log.log_buffer);
                else if (response->header.param == 'D')
                    printk("DSP: %s", response->log.log_buffer);
                else
                    printk("SBD: %s", response->log.log_buffer);
                break;
            }
            case VMT_MC_SEND_COMMAND:
            {
                VSP_COMMAND *command = (VSP_COMMAND *)gx_phys_to_virt((unsigned long)response->send_command.command_addr);
                gx_dcache_inv_range((unsigned int)command, response->send_command.command_size);
                s_vsp_core.command_index = command->cmd_index;
                wake_up_interruptible_all(&s_vsp_core.cmd_wait_queue);
                break;
            }
            default:
            {   // For Message Request
                if (s_vsp_core.response) {
                    unsigned int *response_buffer = &s_vsp_core.response->header.value;
                    for (i = 0; i <= response->header.size; i++)
                        response_buffer[i] = s_vsp_core.ck_a7_regs[i];
                    complete_all(&s_vsp_core.request_completion);
                }
                break;
            }
        }
        {   // Clear Interrupt;
            CK_A7_INT ck_a7_clear = {.value = 0};
            ck_a7_clear.bits.vsp_flag = 1;
            s_vsp_core.mcu_int_regs->ck_a7_clear.value = ck_a7_clear.value;
            s_vsp_core.mcu_int_regs->ck_a7_clear.value = 0;
        }
        return IRQ_HANDLED;
    }
    return IRQ_NONE;
}

//-------------------------------------------------------------------------------------------------

static int _VspCoreSetup(void)
{
    LogFormat(INFO, "Voice Signal Preprocess\n");
    LogFormat(INFO, "Copyright (C) 2001-2018 NationalChip Co., Ltd\n");
    LogFormat(INFO, "ALL RIGHTS RESERVED!\n");
    LogFormat(INFO, "Hello CPU! [Mcu<->Cpu MsgVer: %0X]\n", VSP_MESSAGE_VERSION_BTW_MCU_CPU);

    // Enable VSP Interrupt
    s_vsp_core.mcu_int_regs->ck_a7_enable.bits.vsp_flag = 1;

#ifdef CONFIG_CPU_DRV_LINK_MCU_FIRMWARE
    // Reload MCU
    if (_VspCoreLoadMcu(&s_vsp_core, &s_mcu_firmware)) {
        LogFormat(ERROR, "Failed to Load prelinked MCU Firmware!\n");
        return -1;
    }
#endif

    // Check the MCU status
    if (_VspCoreCheckMCU(&s_vsp_core)) {
        LogFormat(ERROR, "The MCU is not compatiable to us!\n");
        return -1;
    }

    // Switch Mode to IDLE
    if (_VspCoreSwitchMode(&s_vsp_core, VSP_MODE_IDLE)) {
        LogFormat(ERROR, "Failed to switch MCU to IDLE mode\n");
        return -1;
    }

    // Setup memory for MCU
    if (_VspCoreInitilizeBuffer(&s_vsp_core)) {
        LogFormat(ERROR, "Failed to Initilize VSP Buffer!\n");
        return -1;
    }

#ifdef CONFIG_CPU_DRV_LINK_DSP_FIRMWARE
    if (_VspCoreLoadDsp(&s_vsp_core, &s_dsp_firmware)) {
        LogFormat(ERROR, "Failed to Load prelinked DSP Firmware!\n");
        return -1;
    }
#endif

    return 0;
}

int VspCoreInit(struct platform_device *pdev)
{
    int result = -1;
    struct resource *resource;
    if (s_vsp_core.regs || s_vsp_core.irq > 0)
        VspCoreDone();

    memset(&s_vsp_core, 0, sizeof(s_vsp_core));

    /*  Initialize VSP core */
    resource = platform_get_resource(pdev, IORESOURCE_MEM, 0);
    s_vsp_core.regs = devm_ioremap(&pdev->dev, resource->start, resource_size(resource));
    if (IS_ERR(s_vsp_core.regs)) {
        LogFormat(ERROR, "Can't get IO Resource! [%s:%d]\n", __FILE__, __LINE__);
        return PTR_ERR(s_vsp_core.regs);
    }

    // Initialize the register table
    s_vsp_core.mcu_int_regs = (volatile MCU_INT_REGS *)(s_vsp_core.regs + REG_OFFSET_A7_CK_INT);
    s_vsp_core.a7_ck_regs = (volatile unsigned int *)(s_vsp_core.regs + VSP_A7_CK_REG_OFFSET);
    s_vsp_core.a7_ck_regs_size = 8;
    s_vsp_core.ck_a7_regs = (volatile unsigned int *)(s_vsp_core.regs + VSP_CK_A7_REG_OFFSET);
    s_vsp_core.ck_a7_regs_size = 8;

    //_VspDumpRegs(config_base, 0);

    // Check whether MCU is alive
    if (!s_vsp_core.mcu_int_regs->a7_ck_enable.bits.vsp_flag) {
        memset(&s_vsp_core, 0, sizeof(s_vsp_core));
        LogFormat(ERROR, "MCU doesn't listen on IRQ, so it should be dead!\n");
        return -1;
    }

    // Initialize the Request fields
    mutex_init(&s_vsp_core.request_mutex);
    init_completion(&s_vsp_core.request_completion);
    s_vsp_core.request_timeout = msecs_to_jiffies(2000);
    if (s_vsp_core.mcu_int_regs->ck_a7_int.bits.vsp_flag) {
        CK_A7_INT ck_a7_clear = {.value = 0};
        ck_a7_clear.bits.vsp_flag = 1;
        s_vsp_core.mcu_int_regs->ck_a7_clear.value = ck_a7_clear.value;
        s_vsp_core.mcu_int_regs->ck_a7_clear.value = 0;
    }

    init_waitqueue_head(&s_vsp_core.vsp_wait_queue);

    // Initialize the LED staff
    init_waitqueue_head(&s_vsp_core.led_queue_wait_queue);
    mutex_init(&s_vsp_core.led_queue_mutex);

    // Initialize the CMD staff
    init_waitqueue_head(&s_vsp_core.cmd_wait_queue);

    // Install IRQ
    s_vsp_core.irq = platform_get_irq(pdev, 0);
    if (s_vsp_core.irq < 0) {
        LogFormat(ERROR, "Failed to get IRQ setting!\n");
        return s_vsp_core.irq;
    }
    result = request_irq(s_vsp_core.irq, _VspCoreISR, IRQF_SHARED, VSP_IRQ_NAME, (void*)&s_vsp_core);
    if (result) {
        LogFormat(ERROR, "Failed to install IRQ %d!\n", s_vsp_core.irq);
        return -1;
    }

    s_vsp_core.dev = &pdev->dev;
    s_vsp_core.current_mode = VSP_MODE_BOOT;
    return _VspCoreSetup();
}

int VspCoreDone(void)
{
    // Disable VSP Interrupt
    s_vsp_core.mcu_int_regs->ck_a7_enable.bits.vsp_flag = 0;
    free_irq(s_vsp_core.irq, (void*)&s_vsp_core);

    // Release Audio In/Out, Contexts and LED buffer
    if (s_vsp_core.all_buffer.virt_addr) {
#ifdef CONFIG_CPU_DRV_CMA_BY_DMA_ALLOC_COHERENT
        dma_free_coherent(s_vsp_core.dev, s_vsp_core.all_buffer.size, s_vsp_core.all_buffer.virt_addr,
                          (dma_addr_t)s_vsp_core.all_buffer.phys_addr);
#else
        free_pages((unsigned long)s_vsp_core.all_buffer.virt_addr, get_order(s_vsp_core.all_buffer.size));
#endif
        s_vsp_core.all_buffer.virt_addr = 0;
        s_vsp_core.all_buffer.phys_addr = 0;
        s_vsp_core.all_buffer.size = 0;
    }

    complete_all(&s_vsp_core.request_completion);
    mutex_destroy(&s_vsp_core.request_mutex);
    memset(&s_vsp_core, 0, sizeof(s_vsp_core));

    LogFormat(INFO, "%s %d (finish)\n", __FUNCTION__, __LINE__);
    return 0;
}

//-------------------------------------------------------------------------------------------------

int VspCoreSuspend(void)
{
    if (s_vsp_core.current_mode == VSP_MODE_STANDBY)
        return 0;
    else if (s_vsp_core.current_mode == VSP_MODE_ACTIVE)
        return _VspCoreSwitchMode(&s_vsp_core, VSP_MODE_STANDBY);
    else
        return _VspCoreSwitchMode(&s_vsp_core, VSP_MODE_IDLE);
}

int VspCoreResume(void)
{
    if (s_vsp_core.current_mode == VSP_MODE_ACTIVE)
        return 0;
    else if (s_vsp_core.current_mode == VSP_MODE_STANDBY)
        return _VspCoreSwitchMode(&s_vsp_core, VSP_MODE_ACTIVE);
    else
        return _VspCoreSwitchMode(&s_vsp_core, VSP_MODE_IDLE);
}

int VspCoreShutdown(void)
{
    if (s_vsp_core.current_mode == VSP_MODE_IDLE)
        return 0;
    else
        return _VspCoreSwitchMode(&s_vsp_core, VSP_MODE_IDLE);
}

//-------------------------------------------------------------------------------------------------

int VspCoreRegisterCallback(VSP_CORE_CALLBACK callback, void *private_data)
{
    int i;
    for (i = 0; i < VSP_CORE_CALLBACK_NUM; i++) {
        if (s_vsp_core.callbacks[i].callback == NULL) {
            s_vsp_core.callbacks[i].private_data = private_data;
            s_vsp_core.callbacks[i].callback = callback;
            return 0;
        }
    }
    return -1;
}

int VspCoreUnregisterCallback(VSP_CORE_CALLBACK callback)
{
    int i;
    for (i = 0; i < VSP_CORE_CALLBACK_NUM; i++) {
        if (s_vsp_core.callbacks[i].callback == callback) {
            s_vsp_core.callbacks[i].callback = NULL;
            s_vsp_core.callbacks[i].private_data = NULL;
            return 0;
        }
    }
    return -1;
}

//=================================================================================================

static int _VspCoreCheckHandle(VSP_HANDLE *handle)
{
    if ((handle == NULL) || (handle->vsp_core == NULL)) {
        LogFormat(ERROR, "Wrong VSP handle!\n");
        return -1;
    }
    return 0;
}

VSP_HANDLE *VspCoreOpenHandle(void)
{
    VSP_HANDLE *handle = NULL;

    if (s_vsp_core.regs == NULL) {
        LogFormat(ERROR, "The Device is not initialized!\n", __FUNCTION__, __LINE__);
        return NULL;
    }

    handle = gx_mallocz(sizeof(VSP_HANDLE));
    if (handle == NULL) {
        LogFormat(ERROR, "Can't allocate new handle!\n");
        return NULL;
    }

    mutex_init(&handle->mutex);
    handle->vsp_core            = &s_vsp_core;
    handle->context_read_index  = handle->vsp_core->context_index < 0 ? 0 : handle->vsp_core->context_index;
    handle->context_write_index = 0;
    handle->command_read_index  = handle->vsp_core->command_index < 0 ? 0 : handle->vsp_core->command_index;
    handle->command_write_index = 0;
    handle->timeout             = msecs_to_jiffies(1000);
    s_vsp_core.open_count++;
    return handle;
}

int VspCoreCloseHandle(VSP_HANDLE *handle)
{
    if (_VspCoreCheckHandle(handle))
        return -1;

    s_vsp_core.open_count--;
    if (!s_vsp_core.open_count)
        _VspCoreSwitchMode(&s_vsp_core, VSP_MODE_IDLE);

    mutex_destroy(&handle->mutex);
    gx_free(handle);

    return 0;
}

//-------------------------------------------------------------------------------------------------

int VspCoreGetContext(VSP_HANDLE *handle, unsigned long arg)
{
    VSP_IOC_CONTEXT context;
    unsigned int context_tail_index;
    int result = -1;

    if (_VspCoreCheckHandle(handle))
        return -1;

    gx_copy_from_user(&context, (void *)arg, sizeof(VSP_IOC_CONTEXT));

    mutex_lock(&handle->mutex);

    // Check whether the device is reset
    if (handle->context_read_index > (handle->vsp_core->context_index + 1)) {
        LogFormat(INFO, "Device has been reset!\n");

        if (handle->vsp_core->context_index > (handle->vsp_core->mcu_info.context_num - CONFIG_VSP_CONTEXT_GAP)) {
            handle->context_read_index = (handle->vsp_core->context_index - (handle->vsp_core->mcu_info.context_num - CONFIG_VSP_CONTEXT_GAP));
        }
        else {
            handle->context_read_index = 0;
        }
    }
    // Check whether the user missed data
    context_tail_index = handle->vsp_core->context_index > (handle->vsp_core->mcu_info.context_num - CONFIG_VSP_CONTEXT_GAP)
        ? (handle->vsp_core->context_index - (handle->vsp_core->mcu_info.context_num - CONFIG_VSP_CONTEXT_GAP)) : 0;
    if (handle->context_read_index < context_tail_index) {
        LogFormat(ERROR, "You have missed %d contexts of data!\n", context_tail_index - handle->context_read_index);
        handle->context_read_index = context_tail_index;
    }

    // Read out data
    wait_event_interruptible_timeout(handle->vsp_core->vsp_wait_queue,
                                     (handle->context_read_index <= handle->vsp_core->context_index),
                                     handle->timeout);

    if (handle->context_read_index <= handle->vsp_core->context_index) {

        unsigned int context_index = handle->context_read_index % handle->vsp_core->mcu_info.context_num;
        VSP_CONTEXT *current_context = (VSP_CONTEXT *)(handle->vsp_core->ctx_buffer.virt_addr + context_index * handle->vsp_core->mcu_info.context_size);
        VSP_CONTEXT_HEADER *context_header = (VSP_CONTEXT_HEADER *)handle->vsp_core->ctx_header.virt_addr;

        // Validate the context
        if ((unsigned int)current_context->ctx_header == handle->vsp_core->ctx_header.phys_addr &&
            handle->context_read_index == current_context->ctx_index &&
            current_context->ctx_index * context_header->frame_num_per_context == current_context->frame_index) {

            unsigned int buffer_size = 0;
            /* For Mic/Ref/Spk Buffer */
            int mic_index = 0;
            int ref_index = 0;
            int spk_index = 0;
            unsigned int mic_frame_index = current_context->frame_index % context_header->frame_num_per_channel;
            unsigned int ref_frame_index = ((current_context->frame_index + context_header->ref_offset_to_mic * context_header->frame_num_per_context) + context_header->frame_num_per_channel) % context_header->frame_num_per_channel;
            unsigned int spk_frame_index = current_context->frame_index % context_header->frame_num_per_channel;
            unsigned int input_frame_size = context_header->frame_num_per_context * context_header->sample_rate * context_header->frame_length / 1000 * sizeof(short);

            // Fill data to context
            context.mic_mask    = current_context->mic_mask;
            context.ref_mask    = current_context->ref_mask;
            context.frame_index = current_context->frame_index;
            context.ctx_index   = current_context->ctx_index;
            context.vad         = current_context->vad;
            context.kws         = current_context->kws;
            context.direction   = current_context->direction;

            // features (inside context)
            buffer_size = context_header->frame_num_per_context * context_header->features_dim_per_frame * sizeof(float);
            if (context.features.addr && context.features.size >= buffer_size) {
                gx_copy_to_user(context.features.addr, gx_phys_to_virt((unsigned long)current_context->features), buffer_size);
                context.features.size = buffer_size;
            }

            // extra buffer (inside context)
            buffer_size = handle->vsp_core->mcu_info.ext_buffer_size * 1024;
            if (context.ext_buffer.addr && context.ext_buffer.size >= buffer_size) {
                gx_copy_to_user(context.ext_buffer.addr, gx_phys_to_virt((unsigned long)current_context->ext_buffer), buffer_size);
                context.ext_buffer.size = buffer_size;
            }

            // out buffer (inside context)
            buffer_size = context_header->out_buffer_size;
            if (context.out_buffer.addr && context.out_buffer.size >= buffer_size) {
                gx_copy_to_user(context.out_buffer.addr, gx_phys_to_virt((unsigned long)current_context->out_buffer), buffer_size);
                context.out_buffer.size = buffer_size;
            }

            // mic buffer (outside context)
            buffer_size = input_frame_size;
            for (mic_index = 0; mic_index < context_header->mic_num; mic_index++) {
                if (context.mic_buffer[mic_index].addr && context.mic_buffer[mic_index].size >= buffer_size) {
                    short *mic_buffer = handle->vsp_core->mic_buffer.virt_addr + mic_index * s_vsp_core.channel_size + mic_frame_index * s_vsp_core.frame_size;
                    // if mic is in sram, copy it from sram first
                    if ((unsigned int)context_header->mic_buffer != s_vsp_core.mic_buffer.phys_addr) {
                        unsigned int sram_channel_size = context_header->frame_num_per_channel * s_vsp_core.frame_size;
                        unsigned int sram_mic_buffer = (unsigned int)context_header->mic_buffer + mic_index * sram_channel_size + mic_frame_index * s_vsp_core.frame_size;
                        gx_dma_sram2dram(mic_buffer, sram_mic_buffer, buffer_size);
                        gx_dcache_inv_range((unsigned int)mic_buffer, buffer_size);
                    }
                    gx_copy_to_user(context.mic_buffer[mic_index].addr, mic_buffer, buffer_size);
                    context.mic_buffer[mic_index].size = buffer_size;
                }
            }

            // ref buffer (outside context)
            buffer_size = input_frame_size;
            for (ref_index = 0; ref_index < context_header->ref_num; ref_index++) {
                if (context.ref_buffer[ref_index].addr && context.ref_buffer[ref_index].size >= buffer_size) {
                    short *ref_buffer = handle->vsp_core->ref_buffer.virt_addr + ref_index * s_vsp_core.channel_size + ref_frame_index * s_vsp_core.frame_size;
                    // if ref is in sram, copy it from sram first
                    if ((unsigned int)context_header->ref_buffer != s_vsp_core.ref_buffer.phys_addr) {
                        unsigned int sram_channel_size = context_header->frame_num_per_channel * s_vsp_core.frame_size;
                        unsigned int sram_ref_buffer = (unsigned int)context_header->ref_buffer + ref_index * sram_channel_size + ref_frame_index * s_vsp_core.frame_size;
                        gx_dma_sram2dram(ref_buffer, sram_ref_buffer, buffer_size);
                        gx_dcache_inv_range((unsigned int)ref_buffer, buffer_size);
                    }
                    gx_copy_to_user(context.ref_buffer[ref_index].addr, ref_buffer, buffer_size);
                    context.ref_buffer[ref_index].size = buffer_size;
                }
            }

            // spk buffer (outside context)
            buffer_size = input_frame_size;
            for (spk_index = 0; spk_index < context_header->spk_num; spk_index++) {
                if (context.spk_buffer[spk_index].addr && context.spk_buffer[spk_index].size >= buffer_size) {
                    short *spk_buffer = handle->vsp_core->spk_buffer.virt_addr + spk_index * s_vsp_core.channel_size + spk_frame_index * s_vsp_core.frame_size;
                    // if spk is in sram, copy it from sram first
                    if ((unsigned int)context_header->spk_buffer != s_vsp_core.spk_buffer.phys_addr) {
                        unsigned int sram_channel_size = context_header->frame_num_per_channel * s_vsp_core.frame_size;
                        unsigned int sram_spk_buffer = (unsigned int)context_header->spk_buffer + spk_index * sram_channel_size + spk_frame_index * s_vsp_core.frame_size;
                        gx_dma_sram2dram(spk_buffer, sram_spk_buffer, buffer_size);
                        gx_dcache_inv_range((unsigned int)spk_buffer, buffer_size);
                    }
                    gx_copy_to_user(context.spk_buffer[spk_index].addr, spk_buffer, buffer_size);
                    context.spk_buffer[spk_index].size = buffer_size;
                }
            }
            gx_copy_to_user((void *)arg, &context, sizeof(context));
            result = 0;
        }
        else {
            result = -2;
        }
        handle->context_read_index ++;
    }
    else {
        result = -1;
    }

    mutex_unlock(&handle->mutex);
    return result;

}

int VspCorePutContext(VSP_HANDLE *handle, unsigned long arg)
{
    VSP_CORE       *vsp_core = handle->vsp_core;
    VSP_MSG_CPU_MCU request;
    VSP_IOC_CONTEXT context;
    unsigned int context_num;
    int result = 0;

    if (_VspCoreCheckHandle(handle))
        return -1;

    gx_copy_from_user(&context, (void *)arg, sizeof(VSP_IOC_CONTEXT));

    mutex_lock(&handle->mutex);

    context_num = handle->vsp_core->mcu_info.context_num < (handle->vsp_core->mcu_info.frame_num / handle->vsp_core->mcu_info.frame_num_per_context) ?      \
        handle->vsp_core->mcu_info.context_num :    \
        handle->vsp_core->mcu_info.frame_num / handle->vsp_core->mcu_info.frame_num_per_context;

    // Write data
    if (context.out_buffer.addr == NULL || (handle->vsp_core->context_index != -1 && handle->vsp_core->context_index >= context_num))
    {
        unsigned int context_index = handle->context_write_index % handle->vsp_core->mcu_info.context_num;
        unsigned int frame_index = (handle->context_write_index * handle->vsp_core->mcu_info.frame_num_per_context) % handle->vsp_core->mcu_info.frame_num;
        VSP_CONTEXT *current_context = (VSP_CONTEXT *)(handle->vsp_core->ctx_buffer.virt_addr + context_index * handle->vsp_core->mcu_info.context_size);
        VSP_CONTEXT_HEADER *context_header = (VSP_CONTEXT_HEADER *)handle->vsp_core->ctx_header.virt_addr;
        unsigned int buffer_size = 0;
        /* For Mic/Ref Buffer */
        int out_index = 0;
        int mic_index = 0;
        int ref_index = 0;
        int spk_index = 0;
        unsigned int input_frame_size = context_header->frame_num_per_context * context_header->sample_rate * context_header->frame_length / 1000 * sizeof(short);

        // Fill data to context
        current_context->mic_gain = context.mic_gain;
        current_context->ref_gain = context.ref_gain;

        // output buffer (out context)
        buffer_size = input_frame_size * context_header->out_num;
        if (handle->vsp_core->output_size > 0 && context.out_buffer.addr && context.out_buffer.size >= buffer_size) {
            short *out_buffer = gx_phys_to_virt((unsigned long)current_context->out_buffer);
            gx_copy_from_user(out_buffer, context.out_buffer.addr, buffer_size);
            gx_dcache_clean_range((unsigned int)out_buffer, buffer_size);
        }

        // mic buffer (out context)
        buffer_size = input_frame_size;
        for (mic_index = 0; mic_index < context_header->mic_num; mic_index++) {
            if (context.mic_buffer[mic_index].addr && context.mic_buffer[mic_index].size >= buffer_size) {
                short *mic_buffer = handle->vsp_core->mic_buffer.virt_addr + mic_index * s_vsp_core.channel_size + frame_index * s_vsp_core.frame_size;
                gx_copy_from_user(mic_buffer, context.mic_buffer[mic_index].addr, buffer_size);
                gx_dcache_flush_range((unsigned int)handle->vsp_core->mic_buffer.virt_addr, handle->vsp_core->mic_buffer.size);
            }
        }

        // ref buffer (out context)
        buffer_size = input_frame_size;
        for (ref_index = 0; ref_index < context_header->ref_num; ref_index++) {
            if (context.ref_buffer[ref_index].addr && context.ref_buffer[ref_index].size >= buffer_size) {
                short *ref_buffer = handle->vsp_core->ref_buffer.virt_addr + ref_index * s_vsp_core.channel_size + frame_index * s_vsp_core.frame_size;
                gx_copy_from_user(ref_buffer, context.ref_buffer[ref_index].addr, buffer_size);
                gx_dcache_flush_range((unsigned int)handle->vsp_core->ref_buffer.virt_addr, handle->vsp_core->mic_buffer.size);
            }
        }

        // spk buffer (out context)
        buffer_size = input_frame_size;
        for (spk_index = 0; spk_index < context_header->spk_num; spk_index++) {
            if (context.spk_buffer[spk_index].addr && context.spk_buffer[spk_index].size >= buffer_size) {
                short *spk_buffer = handle->vsp_core->spk_buffer.virt_addr + spk_index * s_vsp_core.channel_size + frame_index * s_vsp_core.frame_size;
                gx_copy_from_user(spk_buffer, context.spk_buffer[spk_index].addr, buffer_size);
                gx_dcache_flush_range((unsigned int)handle->vsp_core->spk_buffer.virt_addr, handle->vsp_core->mic_buffer.size);
            }
        }

        request.header.type  = VMT_CM_PROCESS;
        request.header.param = 0;
        request.header.size  = sizeof(VMB_CM_PROCESS) / sizeof(unsigned int);
        request.process.context_addr = (void *)(handle->vsp_core->ctx_buffer.phys_addr + context_index * handle->vsp_core->mcu_info.context_size);
        request.process.context_size = handle->context_write_index;
        if (_VspPostMcuRequest(vsp_core, &request)) {
            LogFormat(ERROR, "Faild to Request VMT_CM_PROCESS!\n");
            result = -1;
        }

        handle->context_write_index ++;
    } else {
        result = -2;
    }

    mutex_unlock(&handle->mutex);
    return result;
}

//-------------------------------------------------------------------------------------------------

#if 0
int VspCoreLoadMcu(VSP_HANDLE *handle, VSP_IOC_FIRMWARE *mcu_firmware)
{
//    LogFormat(INFO, "%s %d (start)\n", __FUNCTION__, __LINE__);
//
//    if ((handle == NULL) || (handle->vsp_core == NULL) || (loader == NULL)) {
//        LogFormat(ERROR, "%s %d\n", __FUNCTION__, __LINE__);
//        return -1;
//    }
//
//    handle->vsp_core->mcu.size      = loader->size;
//    handle->vsp_core->mcu.startAddr = (unsigned int)gx_page_malloc(loader->size);
//    handle->vsp_core->mcu.physAddr  = (unsigned int)gx_virt_to_phys((void*)handle->vsp_core->mcu.startAddr);
//    gx_copy_from_user((void*)handle->vsp_core->mcu.startAddr, (void*)loader->buffer, loader->size);
//
////    _vsp_load_mcu(handle->vsp_core);
//
//    gx_page_free((void*)handle->vsp_core->mcu.startAddr, handle->vsp_core->mcu.size);
//    handle->vsp_core->mcu.size      = 0;
//    handle->vsp_core->mcu.startAddr = 0;
//    handle->vsp_core->mcu.physAddr  = 0;
//
//    LogFormat(INFO, "%s %d (finish)\n", __FUNCTION__, __LINE__);
    return 0;
}
#endif

int VspCoreLoadDsp(VSP_HANDLE *handle, unsigned long firmware_arg)
{
    VSP_IOC_FIRMWARE    firmware;
    VSP_CORE_BUFFER     firmware_buffer;
    int                 result = 0;

    if (_VspCoreCheckHandle(handle))
        return -1;

    // Get DSP Firmware Information
    if (gx_copy_from_user((void *)&firmware, (void *)firmware_arg, sizeof(VSP_IOC_FIRMWARE))) {
        LogFormat(ERROR, "Failed to get DSP Firmware Info!\n");
        return -1;
    }

    // Allocate a continues buffer for MCU to load DSP firmware
    firmware_buffer.size = firmware.size < 4096 ? 4096 : firmware.size;
#ifdef CONFIG_CPU_DRV_CMA_BY_DMA_ALLOC_COHERENT
    firmware_buffer.virt_addr = dma_alloc_coherent(handle->vsp_core->dev, firmware.size,
                                                   (dma_addr_t*)&firmware_buffer.phys_addr, GFP_KERNEL);
#else
    firmware_buffer.virt_addr = (void *)__get_free_pages(GFP_KERNEL | __GFP_REPEAT, get_order(firmware.size));
    firmware_buffer.phys_addr = virt_to_phys(firmware_buffer.virt_addr);
#endif
    if (!firmware_buffer.virt_addr) {
        LogFormat(ERROR, "Failed to allocate %ld bytes for LOAD_DSP!\n", firmware.size);
        return -1;
    }

    // Copy DSP Firmware from user space and send LOAD_DSP request
    if (!gx_copy_from_user(firmware_buffer.virt_addr, (void *)firmware.buffer, firmware.size)) {
        VSP_MSG_CPU_MCU             request;
        VSP_MSG_MCU_CPU             response;
        VSP_FIRMWARE_DSP_HEADER    *firmware_header = (VSP_FIRMWARE_DSP_HEADER *)firmware_buffer.virt_addr;

        gx_dcache_clean_range((unsigned int)firmware_buffer.virt_addr, firmware_buffer.size);

        request.header.type = VMT_CM_LOAD_DSP;
        request.header.param = 0;
        request.header.size = sizeof(VMB_CM_LOAD_DSP) / sizeof(unsigned int);
        request.load_dsp.ptcm_addr = (void *)(firmware_buffer.phys_addr + sizeof(VSP_FIRMWARE_DSP_HEADER));
        request.load_dsp.dtcm_addr = request.load_dsp.ptcm_addr + firmware_header->ptcm_size;
        request.load_dsp.sram_addr = request.load_dsp.dtcm_addr + firmware_header->dtcm_size;
        request.load_dsp.ptcm_size = firmware_header->ptcm_size;
        request.load_dsp.dtcm_size = firmware_header->dtcm_size;
        request.load_dsp.sram_size = firmware_header->sram_size;
        request.load_dsp.sram_base = (void *)firmware_header->sram_base;

        if (_VspSendMcuRequest(&s_vsp_core, &request, &response)) {
            LogFormat(ERROR, "Failed to request LOAD_DSP!\n");
            result = -1;
        }
    }
    else {
        LogFormat(ERROR, "Failed to get DSP Firmware Content!\n");
        result = -1;
    }

#ifdef CONFIG_CPU_DRV_CMA_BY_DMA_ALLOC_COHERENT
    dma_free_coherent(handle->vsp_core->dev, firmware_buffer.size, firmware_buffer.virt_addr,
                      (dma_addr_t)firmware_buffer.phys_addr);
#else
    free_pages((unsigned long)firmware_buffer.virt_addr, get_order(firmware_buffer.size));
#endif

    return result;
}

int VspCoreEnterUpgrade(VSP_HANDLE *handle, unsigned long info_arg)
{

    VSP_CORE             *vsp_core = handle->vsp_core;
    VSP_MSG_CPU_MCU       request;
    VSP_MSG_MCU_CPU       response;

    if (_VspCoreCheckHandle(handle))
        return -1;

    // Switch Mode to IDLE
    if (_VspCoreSwitchMode(&s_vsp_core, VSP_MODE_IDLE)) {
        LogFormat(ERROR, "Failed to switch MCU to IDLE mode\n");
        return -1;
    }

    request.header.type  = VMT_CM_ENTER_UPGRADE;
    request.header.param = 0;
    request.header.size  = 0;
    if (_VspSendMcuRequest(vsp_core, &request, &response)) {
        LogFormat(ERROR, "Request VMT_CM_ENTER_UPGRADE Failed! \n");
        return -1;
    }

    return 0;
}

int VspCoreSwitchMode(VSP_HANDLE *handle, VSP_IOC_MODE_TYPE type)
{
    if (_VspCoreCheckHandle(handle))
        return -1;

    switch (type)
    {
        case VSP_IOC_MODE_IDLE:
            return _VspCoreSwitchMode(handle->vsp_core, VSP_MODE_IDLE);
        case VSP_IOC_MODE_BOOT:
            return _VspCoreSwitchMode(handle->vsp_core, VSP_MODE_BOOT);
        case VSP_IOC_MODE_STANDBY:
            return _VspCoreSwitchMode(handle->vsp_core, VSP_MODE_STANDBY);
        case VSP_IOC_MODE_ACTIVE:
            return _VspCoreSwitchMode(handle->vsp_core, VSP_MODE_ACTIVE);
        case VSP_IOC_MODE_MODEM:
            return _VspCoreSwitchMode(handle->vsp_core, VSP_MODE_MODEM);
        case VSP_IOC_MODE_BYPASS:
            return _VspCoreSwitchMode(handle->vsp_core, VSP_MODE_BYPASS);
        case VSP_IOC_MODE_TEST:
            return _VspCoreSwitchMode(handle->vsp_core, VSP_MODE_TEST);
        case VSP_IOC_MODE_UAC:
            return _VspCoreSwitchMode(handle->vsp_core, VSP_MODE_UAC);
        case VSP_IOC_MODE_FACTORY:
            return _VspCoreSwitchMode(handle->vsp_core, VSP_MODE_FACTORY);
        default:
            LogFormat(ERROR, "Unsupport Work Mode!\n");
            return -1;
    }
}

int VspCoreGetInfo(VSP_HANDLE *handle, unsigned long info_arg)
{
    VSP_IOC_INFO info;
    VSP_CORE *vsp_core = handle->vsp_core;

    if (_VspCoreCheckHandle(handle))
        return -1;

    /* Version related */
    info.msg_version = vsp_core->mcu_info.message_version;
    info.ioc_version = VSP_IOC_VERSION;
    /* Audio related */
    info.sample_rate    = vsp_core->mcu_info.sample_rate;
    info.mic_num        = vsp_core->mcu_info.mic_num;
    info.ref_num        = vsp_core->mcu_info.ref_num;
    info.spk_num        = vsp_core->mcu_info.spk_num;
    info.out_num        = vsp_core->mcu_info.out_num;
    info.out_interlaced = vsp_core->mcu_info.out_interlaced;
    info.frame_length   = vsp_core->mcu_info.frame_length;
    info.frame_num      = vsp_core->mcu_info.frame_num_per_context;
    /* Result related */
    info.features_dim       = vsp_core->mcu_info.features_dim;
    info.ext_buffer_size    = vsp_core->mcu_info.ext_buffer_size * 1024;
    info.led_num            = vsp_core->mcu_info.led_number;
    /* Command related */
    info.cmd_num            = vsp_core->mcu_info.cmd_num;
    info.cmd_size           = vsp_core->mcu_info.cmd_size;
    info.cmd_data_size      = vsp_core->mcu_info.cmd_data_size;

    gx_copy_to_user((void *)info_arg, &info, sizeof(info));
    return 0;
}

int VspCoreGetBatteryVoltage(VSP_HANDLE *handle, unsigned long info_arg)
{
    VSP_MSG_CPU_MCU request;
    VSP_MSG_MCU_CPU response;

    VSP_CORE *vsp_core = handle->vsp_core;
    if (_VspCoreCheckHandle(handle))
        return -1;

    // Send GET_BATTERY_VOLTAGE to MCU
    request.header.type = VMT_CM_GET_BATTERY_INFO;
    request.header.param = 0;
    request.header.size = 0;

    if (_VspSendMcuRequest(vsp_core, &request, &response)) {
        LogFormat(ERROR, "Request BATTERY_VOLTAGE Failed!\n");
        return -1;
    }

    gx_copy_to_user((void *)info_arg, &response.get_battery_info_done.voltage, sizeof(unsigned int));

    return 0;
}

int VspCoreGetMcuCommand(VSP_HANDLE *handle, unsigned long arg)
{
    VSP_IOC_COMMAND command;
    int command_tail_index;
    int result = -1;

    if (_VspCoreCheckHandle(handle))
        return -1;

    gx_copy_from_user(&command, (void *)arg, sizeof(VSP_IOC_COMMAND));

    mutex_lock(&handle->mutex);

    // Check whether the device is reset
    if (handle->command_read_index > (handle->vsp_core->command_index + 1)) {
        LogFormat(INFO, "Command has been reset!\n");

        if (handle->vsp_core->command_index > (handle->vsp_core->mcu_info.cmd_num - CONFIG_VSP_COMMAND_GAP)) {
            handle->command_read_index = (handle->vsp_core->command_index - (handle->vsp_core->mcu_info.cmd_num - CONFIG_VSP_COMMAND_GAP));
        }
        else {
            handle->command_read_index = 0;
        }
    }

    // Check whether the user missed data
    command_tail_index = handle->vsp_core->command_index > (handle->vsp_core->mcu_info.cmd_num - CONFIG_VSP_COMMAND_GAP)
        ? (handle->vsp_core->command_index - (handle->vsp_core->mcu_info.cmd_num - CONFIG_VSP_COMMAND_GAP)) : 0;
    if (handle->command_read_index < command_tail_index) {
        handle->command_read_index = command_tail_index;
    }

    // Read command data
    wait_event_interruptible_timeout(handle->vsp_core->cmd_wait_queue,
                                     (handle->command_read_index <= handle->vsp_core->command_index),
                                     handle->timeout);

    if (handle->command_read_index <= handle->vsp_core->command_index) {

        unsigned int buffer_size = 0;
        unsigned int command_index = handle->command_read_index % handle->vsp_core->mcu_info.cmd_num;
        VSP_COMMAND *current_command = (VSP_COMMAND *)((char *)handle->vsp_core->cmd_buffer.virt_addr + command_index * handle->vsp_core->mcu_info.cmd_size);
//        VSP_COMMAND_HEADER *cmd_header = (VSP_COMMAND_HEADER *)handle->vsp_core->cmd_header.virt_addr;

        if ((unsigned int)current_command->cmd_header == handle->vsp_core->cmd_header.phys_addr &&
            handle->command_read_index == current_command->cmd_index) {

            command.cmd_index = current_command->cmd_index;
            command.cmd_id = current_command->cmd_id;

            // command data
            buffer_size = handle->vsp_core->mcu_info.cmd_data_size * 4 * 1024;
            if (command.cmd_data.addr && command.cmd_data.size >= buffer_size) {
                gx_copy_to_user(command.cmd_data.addr, gx_phys_to_virt((unsigned long)current_command->cmd_data), buffer_size);
                command.cmd_data.size = buffer_size;
            }

            gx_copy_to_user((void *)arg, &command, sizeof(command));

            handle->command_read_index ++;
            result = 0;
        } else {
            result = -2;
        }
    } else {
        result = -1;
    }

    mutex_unlock(&handle->mutex);
    return result;
}

int VspCoreReadTmpBuffer(VSP_HANDLE *handle, unsigned long arg)
{
    VSP_IOC_UAC_INFO tmp_buf_info;
    int result = -1;

    if (_VspCoreCheckHandle(handle)) {
        return result;
    }

    gx_copy_from_user(&tmp_buf_info, (void *)arg, sizeof(VSP_IOC_UAC_INFO));
    mutex_lock(&handle->mutex);

    tmp_buf_info.total_size = handle->vsp_core->tmp_buffer.size;
    tmp_buf_info.status = TMP_BUF_OK;
    if (tmp_buf_info.read_offset > tmp_buf_info.total_size) {
        tmp_buf_info.status = TMP_BUF_READ_OFFSET_TOO_LARGE;
    } else if (tmp_buf_info.read_offset + tmp_buf_info.read_size > tmp_buf_info.total_size) {
        tmp_buf_info.status = TMP_BUF_READ_SIZE_TOO_LARGE;
    } else if (tmp_buf_info.read_size > 0 && tmp_buf_info.data.addr && tmp_buf_info.data.size >= tmp_buf_info.read_size) {
        gx_dcache_inv_range((unsigned int)((char *)handle->vsp_core->tmp_buffer.virt_addr + tmp_buf_info.read_offset), tmp_buf_info.read_size);
        gx_copy_to_user(tmp_buf_info.data.addr,
            (const void*)((char *)handle->vsp_core->tmp_buffer.virt_addr + tmp_buf_info.read_offset),
            tmp_buf_info.read_size);
        result = 0;
    }

    mutex_unlock(&handle->mutex);
    return result;
}

int VspCorePutLedFrame(VSP_HANDLE *handle, unsigned long info_arg)
{
    VSP_CORE *vsp_core = handle->vsp_core;
    VSP_IOC_LED_FRAME led_frame_info;
    VSP_LED_FRAME_HEADER *led_frame_data = NULL;
    int led_frame_size = 0;
    int result = 0;

    if (_VspCoreCheckHandle(handle))
        return -1;

    // copy vsp_ioc_led_frame
    if (copy_from_user((void *)&led_frame_info, (void *)info_arg, sizeof(VSP_IOC_LED_FRAME))) {
        LogFormat(ERROR, "Can't get LED frame header!\n");
        return -1;
    }

    led_frame_size = sizeof(VSP_LED_PIXEL) * vsp_core->mcu_info.led_number + sizeof(VSP_LED_FRAME_HEADER);
    led_frame_data = kzalloc(led_frame_size, GFP_KERNEL);
    if (led_frame_data == NULL) {
        LogFormat(ERROR, "Can't allocate %ld bytes for VSP_IOC_PIXEL!\n", led_frame_info.pixels.size);
        return -1;
    }

    led_frame_data->bits.hold = led_frame_info.duration;
    led_frame_data->bits.setup = led_frame_info.transition;

    // Copy Frame Data into the buffer
    while (1) {
        int copy_size = led_frame_info.pixels.size < led_frame_size ? led_frame_info.pixels.size : led_frame_size;
        if (copy_from_user((void *)led_frame_data + sizeof(VSP_LED_FRAME_HEADER), led_frame_info.pixels.addr, copy_size)) {
            LogFormat(ERROR, "Failed to copy frame data!\n");
            result = -1;
            break;
        }

        _VspCoreLedQueuePutFrame(vsp_core, led_frame_data, led_frame_size);

        break;
    }
    kfree(led_frame_data);

    return result;
}

int VspCoreFlushLedQueue(VSP_HANDLE *handle)
{
    VSP_CORE *vsp_core = handle->vsp_core;

    if (_VspCoreCheckHandle(handle))
        return -1;

    return _VspCoreLedQueueFlush(vsp_core);
}

int VspCoreGetWakeupReason(VSP_HANDLE *handle, unsigned long info_arg)
{
    if (_VspCoreCheckHandle(handle) || !info_arg)
        return -1;

    return copy_to_user((void *)info_arg,
                        handle->vsp_core->regs + VSP_CK_A7_WAKEUP_REASON,
                        sizeof(VSP_CPU_WAKE_UP_REASON));
}

int VspCoreSetParam(VSP_HANDLE *handle, unsigned long info_arg)
{
    VSP_CORE             *vsp_core = handle->vsp_core;
    VSP_MSG_CPU_MCU       request;
    VSP_MSG_MCU_CPU       response;
    VSP_IOC_PARAM         param;
    VSP_CORE_BUFFER       param_buffer;

    if (_VspCoreCheckHandle(handle))
        return -1;

    if (gx_copy_from_user(&param, (void *)info_arg, sizeof(VSP_IOC_PARAM))) {
        LogFormat(ERROR, "Can't copy param info!\n");
        return -1;
    }

    if (!param.addr || !param.size) {
        LogFormat(ERROR, "Parameter Info Error!\n");
        return -1;
    }

    param_buffer.size       = param.size;
    param_buffer.virt_addr  = gx_malloc(param_buffer.size);
    if (!param_buffer.virt_addr) {
        LogFormat(ERROR, "Can't allocate param buffer (size = %d)!\n", param_buffer.size);
        return -1;
    }

    param_buffer.phys_addr  = (unsigned int)gx_virt_to_phys(param_buffer.virt_addr);
    if (gx_copy_from_user(param_buffer.virt_addr, param.addr, param_buffer.size)) {
        LogFormat(ERROR, "Can't put opt buffer!\n");
        return -1;
    }
    gx_dcache_clean_range((unsigned int)param_buffer.virt_addr, param_buffer.size);

    VSP_PARAM *vsp_param = (VSP_PARAM *)param_buffer.virt_addr;
    switch (vsp_param->type) {
        case VSP_PARAM_TYPE_OTP_KEY:
            break;
        case VSP_PARAM_TYPE_KWS_CONFIG:
            if (!vsp_param->param.kws_config.buff_addr) break;

            unsigned int param_data_size = vsp_param->param.kws_config.buff_size;
            static void *param_data_buffer_virt_addr = NULL;
            if (param_data_buffer_virt_addr)
                gx_free(param_data_buffer_virt_addr);
            param_data_buffer_virt_addr = gx_malloc(param_data_size);

            if (!param_data_buffer_virt_addr) {
                LogFormat(ERROR, "Can't allocate param data buffer (size = %d)!\n", param_data_size);
                return -1;
            }

            gx_copy_from_user(param_data_buffer_virt_addr, vsp_param->param.kws_config.buff_addr, param_data_size);
            gx_dcache_clean_range((unsigned int)param_data_buffer_virt_addr, param_data_size);
            vsp_param->param.kws_config.buff_addr = (unsigned int)gx_virt_to_phys(param_data_buffer_virt_addr);
            gx_dcache_clean_range((unsigned int)param_buffer.virt_addr, param_buffer.size);
            break;
        default:
            break;
    }

    request.header.type  = VMT_CM_SET_PARAM;
    request.header.param = 0;
    request.header.size  = sizeof(VMB_CM_SET_PARAM) / sizeof(unsigned int);
    request.set_param.param_addr = (void *)param_buffer.phys_addr;
    request.set_param.param_size = param_buffer.size;
    if (_VspSendMcuRequest(vsp_core, &request, &response)) {
        LogFormat(ERROR, "Request VMT_CM_SET_PARAM Failed! \n");
        return -1;
    }

    gx_free(param_buffer.virt_addr);
    return response.header.param;
}
//=================================================================================================

int VspCoreGetRawContext(VSP_HANDLE *handle, VSP_CONTEXT *context)
{
    unsigned int context_tail_index;
    if (_VspCoreCheckHandle(handle) || !context)
        return -1;

    // Check whether the device is reset
    if (handle->context_read_index > (handle->vsp_core->context_index + 1)) {
        LogFormat(INFO, "Device has been reset!\n");
        handle->context_read_index = handle->vsp_core->context_index;
    }
    // Check whether the user missed data
    context_tail_index = handle->vsp_core->context_index > (handle->vsp_core->mcu_info.context_num - CONFIG_VSP_CONTEXT_GAP) ? (handle->vsp_core->context_index - (handle->vsp_core->mcu_info.context_num - CONFIG_VSP_CONTEXT_GAP)) : 0;
    if (handle->context_read_index < context_tail_index) {
        LogFormat(ERROR, "You have missed %d contexts of data!\n", context_tail_index - handle->context_read_index);
        handle->context_read_index = context_tail_index;
    }

    if (handle->context_read_index <= handle->vsp_core->context_index) {
        unsigned int context_index = handle->context_read_index % handle->vsp_core->mcu_info.context_num;
        VSP_CONTEXT *current_context = (VSP_CONTEXT *)(handle->vsp_core->ctx_buffer.virt_addr + context_index * handle->vsp_core->mcu_info.context_size);
        //VSP_CONTEXT_HEADER *context_header = (VSP_CONTEXT_HEADER *)handle->vsp_core->ctx_header.virt_addr;
        //unsigned int buffer_size = 0;
        /* For Mic/Ref Buffer */
        //int mic_index = 0;
        //int ref_index = 0;
        //unsigned int frame_index = current_context->frame_index % context_header->frame_num_per_channel;

        // Fill data to context
        memcpy(context, current_context, sizeof(VSP_CONTEXT));
        handle->context_read_index ++;
        return 0;
    }
    else {
        return -1;
    }
}

unsigned long VspCoreGetCurrentPosition(VSP_HANDLE *handle)
{
    if (_VspCoreCheckHandle(handle))
        return -1;

    return handle->vsp_core->context_index;
}

int VspCoreGetRawInfo(VSP_HANDLE *handle, VMB_MC_MCU_INFO *info)
{
    VSP_CORE *vsp_core = handle->vsp_core;

    if (_VspCoreCheckHandle(handle))
        return -1;

    /* Version related */
    memcpy(info, &vsp_core->mcu_info, sizeof(VMB_MC_MCU_INFO));

    return 0;
}

short *VspCoreGetMicBuffer(VSP_CONTEXT *context, int mic_index)
{
    if (context && mic_index < s_vsp_core.mcu_info.mic_num) {
        unsigned int frame_index = context->frame_index % s_vsp_core.mcu_info.frame_num;
        short *mic_buffer = s_vsp_core.mic_buffer.virt_addr + mic_index * s_vsp_core.channel_size + frame_index * s_vsp_core.frame_size;
        return mic_buffer;
    }
    return NULL;
}

short *VspCoreGetOutBuffer(VSP_CONTEXT *context)
{

    return NULL;
}
