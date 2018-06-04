/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * audio_in.c: MCU AudioIn Driver Common
 *
 */

#include <autoconf.h>

#include <stdio.h>

#include <base_addr.h>
#include <audio_in_regs.h>
#include <misc_regs.h>

#include <driver/audio_mic.h>
#include <driver/irq.h>
#include <driver/delay.h>
#include <driver/clock.h>

#define AUDIO_IN_DEBUG(fmt, args...) \
    do { \
        printf("\n[AIN][%s():%d]: ", __func__, __LINE__); \
        printf(fmt, ##args); \
    } while(0)

typedef struct {
    unsigned int frame_size;
    unsigned int channel_size;
    AUDIO_IN_RECORDER_CB record_callback;
    AUDIO_IN_AVAD_CB avad_callback;
    void *priv;
    unsigned int frame_index;
    unsigned int last_index;
} AUDIO_IN_STATE;

static AUDIO_IN_STATE s_audio_in_state;

//=================================================================================================

static void _AudioInReset(void) {
    volatile AUDIO_IN_REGS *regs = (volatile AUDIO_IN_REGS *)(MCU_REG_BASE_AIN);

    regs->int_en.bits.avad_done_int = 0;
    regs->int_en.bits.pcm_done_int = 0;
    //    regs->int_state.bits.avad_done_int = 1;
    //    regs->int_state.bits.pcm_done_int = 1;

    // Reset PCM Record
    regs->int_state.bits.cpu_stop_ain_req = 1;
    //while(!regs->int_state.bits.axi_idle_int)
    //    udelay(1);

    // Reset Audio Module
    regs->source_ctrl.bits.else_sys_gate_enable = 1;
    regs->source_ctrl.bits.i2sin_sys_gate_enable = 1;
    regs->source_ctrl.bits.dmic_sys_gate_enable = 1;
    regs->source_ctrl.bits.i2s_soft_rstn = 1;
    regs->source_ctrl.bits.dmic_soft_rstn = 1;
    regs->source_ctrl.bits.i2sout_soft_rstn = 1;
    regs->source_ctrl.bits.i2sout_sys_gate_enable = 0;
    regs->source_ctrl.bits.else_rst_auto_enable   = 0;
    regs->source_ctrl.bits.else_gate_auto_enable  = 1;

    // Reset AGC
    // regs->agc_ctrl.bits.agc_sys_gate_rst_auto = 1;
    // regs->agc_ctrl.bits.agc_sys_gate_enable = 1;
    // regs->agc_ctrl.bits.agc_soft_rstn = 1;

    regs->w_pcm_ctrl.bits.write_soft_rstn = 1;
    regs->avad_ctrl.bits.avad_soft_rstn = 1;
}

//-------------------------------------------------------------------------------------------------

static int _AudioInISR(int irq, void *pdata)
{
    if (irq != MCU_IRQ_AUDIO_IN) {
        AUDIO_IN_DEBUG("AudioIn IRQ number is wrong!\n");
        return -1;
    }

    volatile AUDIO_IN_REGS *regs = (volatile AUDIO_IN_REGS *)(MCU_REG_BASE_AIN);

    // Only consider loop back mode
    if (regs->int_state.bits.pcm_done_int){
        if (regs->int_en.bits.pcm_done_int && s_audio_in_state.record_callback) {
            int index = regs->pcm_sdc_addr.value / s_audio_in_state.frame_size;
            if (index != s_audio_in_state.last_index) {
                s_audio_in_state.last_index = index;
                s_audio_in_state.record_callback(s_audio_in_state.frame_index, s_audio_in_state.priv);
                s_audio_in_state.frame_index ++;
            }
        }
        regs->int_state.bits.pcm_done_int = 1;  // clear
    }

    if (regs->int_state.bits.avad_done_int){
        if (regs->int_en.bits.avad_done_int && s_audio_in_state.avad_callback)
            s_audio_in_state.avad_callback(regs->read_state.bits.avad_state, s_audio_in_state.priv);

        regs->int_state.bits.avad_done_int = 1; // clear
    }

    return 0;
}

//=================================================================================================

static int _AudioInConfigDc(void)
{
    volatile AUDIO_IN_REGS *regs = (volatile AUDIO_IN_REGS *)(MCU_REG_BASE_AIN);

    regs->dc_ctrl.bits.dc_filter_sel          = AIN_DC_FILTER_SEL_INTERNAL;
    regs->dc_ctrl.bits.echo_dc_filter_sel     = AIN_DC_ECHO_FILTER_SEL_INTERNAL;
    regs->dc_ctrl.bits.set_dc_offset_sel      = AIN_DC_SET_OFFSET_SEL_ALL;
    regs->dc_ctrl.bits.post_dc_filter_en      = 1;
    regs->dc_ctrl.bits.echo_post_dc_filter_en = 1;

    if ((regs->dc_ctrl.bits.dc_filter_sel == AIN_DC_FILTER_SEL_SOFT)
            || (regs->dc_ctrl.bits.echo_dc_filter_sel == AIN_DC_ECHO_FILTER_SEL_SOFT))
        regs->dc_offset.value = 0x10000;

    return 0;
}

//-------------------------------------------------------------------------------------------------

static int _AudioInConfigAgc(void)
{
    volatile AUDIO_IN_REGS *regs = (volatile AUDIO_IN_REGS *)(MCU_REG_BASE_AIN);

    int para_a, para_n;
    regs->agc_ctrl.bits.agc_ch_sel            = AIN_AGC_CH_0;
    regs->agc_ctrl.bits.agc_updata_mode       = AIN_AGC_HARD;
    regs->agc_sample_num.bits.agc_sample_num  = 30;
    if (regs->source_ctrl.bits.source_sel == AUDIO_IN_INPUT_SOURCE_AMIC) {
        regs->agc_ctrl.bits.min_agc           = 2;
        regs->agc_ctrl.bits.max_agc           = 46;
        regs->agc_ctrl.bits.amic_agc_step     = AIN_AGC_AMIC_AGC_STEP_6DB;
        regs->agc_update_ctrl.bits.agc_updata_amic_en = 0; // close agc
    } else {
        regs->agc_ctrl.bits.min_agc           = 0;
        regs->agc_ctrl.bits.max_agc           = 54;
        regs->agc_update_ctrl.bits.agc_updata_group_en = 0; // close agc
    }

    float a = 0.6, n = 6; //recommend value
    para_a = (int)(((n - 1) * 1.0 / (n + 1)) * (1 << 16) + 0.5);
    regs->agc_filter_para.bits.agc_para_a     = para_a;
    para_n = (int)(a * (1 << 16) + 0.5);
    regs->agc_filter_para.bits.agc_para_n     = para_n;

    regs->agc_eng_low.bits.agc_eng_low        = 0x300;
    regs->agc_eng_high.bits.agc_eng_high      = 0x10000;

    return 0;

}

//-------------------------------------------------------------------------------------------------
// Initialize and Done

int AudioInInit(const AUDIO_IN_CONFIG *config, int enable_avad)
{
    ClockEnable(CLOCK_AUDIO_IN);
    _AudioInReset();

    // Set Source AVAD and Pin Mux
    AudioInBoardInit();

    // Set Frame Index
    s_audio_in_state.frame_index = 0;
    s_audio_in_state.last_index = 0;

    volatile AUDIO_IN_REGS *regs = (volatile AUDIO_IN_REGS *)(MCU_REG_BASE_AIN);

    // Setup PCM Capture
    regs->w_pcm_ctrl.bits.pcm_endian = AIN_PCM_ENDIAN_LITTLE;
    regs->w_pcm_ctrl.bits.write_mode = AIN_PCM_WRITE_MODE_LOOP;

    // PCM Num
    s_audio_in_state.frame_size = config->frame_size;
    regs->pcm_num.value = config->frame_size / 128 * 32;

    regs->w_pcm_ctrl.bits.w_echo_channel_max_sel = config->ref_channel_num;
    regs->w_pcm_ctrl.bits.write_channel_max_sel  = 7;

    if (config->sample_rate == 8000)
        regs->w_pcm_ctrl.bits.pcm_fs_sel = AIN_PCM_SAMPLE_RATE_08KHZ;
    else if (config->sample_rate == 16000)
        regs->w_pcm_ctrl.bits.pcm_fs_sel = AIN_PCM_SAMPLE_RATE_16KHZ;
    else if (config->sample_rate == 48000)
        regs->w_pcm_ctrl.bits.pcm_fs_sel = AIN_PCM_SAMPLE_RATE_48KHZ;
    else
        return -1;

    // Set Buffer Size
    regs->pcm_buffer_saddr.value = (uint32_t)(config->buffer_addr - (config->channel_size / sizeof(short)) * (8 - config->mic_channel_num));
    regs->pcm_buffer_size.value = config->channel_size;
    s_audio_in_state.channel_size = config->channel_size;

    // Set Audio Reference Channel
    regs->echo_source_ctrl.bits.echo_work_en = (1 << config->ref_channel_num) - 1;
    regs->source_ctrl.bits.i2s_channel_sel = config->ref_channel_num ? config->ref_channel_num - 1 : 0;

    // Refresh Audio In Device
    regs->int_state.bits.reg_info_fresh = 1;

    regs->avad_ctrl.bits.avad_bypass = (!enable_avad) ? 1 : 0;

    // _AudioInConfigDc();
    // _AudioInConfigAgc();

    // Setup ISR
    s_audio_in_state.record_callback = config->record_callback;
    s_audio_in_state.avad_callback = config->avad_callback;
    gx_request_irq(MCU_IRQ_AUDIO_IN, _AudioInISR, NULL);
    regs->int_en.bits.pcm_done_int = 1;
    regs->int_en.bits.avad_done_int = 1;

    // Run it
    regs->source_ctrl.bits.i2s_soft_rstn = 0;
    regs->avad_ctrl.bits.avad_soft_rstn = 0;
    regs->agc_ctrl.bits.agc_soft_rstn  = 0;
    regs->w_pcm_ctrl.bits.write_soft_rstn = 0;
    regs->int_state.bits.cpu_rerun_ain_req = 1;

    return 0;
}

//-------------------------------------------------------------------------------------------------

void AudioInDone(void)
{
    volatile AUDIO_IN_REGS *regs = (volatile AUDIO_IN_REGS *)(MCU_REG_BASE_AIN);

    // Turn Off Interrupt
    regs->int_en.bits.avad_done_int = 0;
    regs->int_en.bits.pcm_done_int = 0;

    // Disable Audio PCM Capture
    _AudioInReset();
    ClockDisable(CLOCK_AUDIO_IN);
}

//=================================================================================================
// Other Information Query

unsigned char AudioInGetMicGain(void)
{
    volatile AUDIO_IN_REGS *ain_regs = (volatile AUDIO_IN_REGS *)(MCU_REG_BASE_AIN);

    if (ain_regs->source_ctrl.bits.source_sel == AUDIO_IN_INPUT_SOURCE_AMIC) {
        unsigned char mic_gain = ain_regs->adc_pga_gain.bits.adc_pga_gain & 0xf;
        mic_gain = mic_gain < 6 ? 6 : mic_gain;
        return (mic_gain - 5) * 2;
    } else {
        return ain_regs->source_ctrl.bits.magnif_sel * 6;
    }
}

int AudioInSetMicGain(unsigned char mic_gain)
{
    volatile AUDIO_IN_REGS *ain_regs = (volatile AUDIO_IN_REGS *)(MCU_REG_BASE_AIN);

    if (ain_regs->source_ctrl.bits.source_sel == AUDIO_IN_INPUT_SOURCE_AMIC)
    {
        if (mic_gain == 0)
        {
            AUDIO_IN_ADC_BIAS_GAIN _adc_bias_gain = ain_regs->adc_bias_gain;
            _adc_bias_gain.bits.adc_boost_gain_pd = 0xff;
            _adc_bias_gain.bits.adc_boost_gain_bypass = 0xff;
            ain_regs->adc_bias_gain.value = _adc_bias_gain.value;

            AUDIO_IN_ADC_PGA_PD _adc_pga_pd = ain_regs->adc_pga_pd;
            _adc_pga_pd.bits.adc_pga_pd = 0xff;
            _adc_pga_pd.bits.adc_pga_all_bypass = 0xff;
            ain_regs->adc_pga_pd.value = _adc_pga_pd.value;

            ain_regs->adc_ldo_set.value = 0x00000004; // close chopper
            return 0;
        }

        unsigned int channel_boost_gain = 0;
        unsigned int channel_pga_gain   = 0;
        unsigned int audio_in_gain      = 0;
        unsigned int chopper_enable     = 0;

        if (mic_gain <= 16) {
            channel_boost_gain = 0x00;
            channel_pga_gain   = 6 + (mic_gain - 1) / 2;
            chopper_enable = 0;
            audio_in_gain = 1;

        } else if (mic_gain <= 30) {
            mic_gain -= 16;
            channel_boost_gain = 0x00;
            channel_pga_gain   = 6 + (mic_gain - 1) / 2;
            chopper_enable = 1;
            audio_in_gain = 1;

        } else if (mic_gain <= 50) {
            mic_gain -= 30;
            channel_boost_gain = 0x03;
            channel_pga_gain   = 6 + (mic_gain - 1) / 2;
            chopper_enable = 1;
            audio_in_gain = 1;

        } else {
            mic_gain -= 50;
            channel_boost_gain = 0x03;
            channel_pga_gain   = 0x0f;
            chopper_enable = 1;

            audio_in_gain = (mic_gain + 3) / 6 + 1;
            if (audio_in_gain > 9)
                audio_in_gain = 9;
        }

        unsigned int channel_sel = ain_regs->channel_sel.value;
        unsigned int adc_boost_gain = 0;
        unsigned int adc_pga_gain = 0;

        for (int i = 0; i < 8; ++i) {
            // check each actived mic in channel_sel, and tune their gains.
            unsigned char channel_index = (channel_sel >> (i * 4)) & 0xf;
            if (channel_index < 0x8) {
                adc_boost_gain |= (channel_boost_gain << (channel_index * 2));
                adc_pga_gain   |= (channel_pga_gain   << (channel_index * 4));
            }
        }

        ain_regs->adc_boost_gain.value = adc_boost_gain;
        ain_regs->adc_pga_gain.value = adc_pga_gain;
        ain_regs->source_ctrl.bits.magnif_sel = audio_in_gain;
        if (chopper_enable) {
            ain_regs->adc_ldo_set.value = channel_boost_gain ? 0x00000074 : 0x00000064;
        } else {
            ain_regs->adc_ldo_set.value = 0x00000004;
            AUDIO_IN_ADC_BIAS_GAIN _adc_bias_gain = ain_regs->adc_bias_gain;
            _adc_bias_gain.bits.adc_boost_gain_pd = 0xff;
            _adc_bias_gain.bits.adc_boost_gain_bypass = 0xff;
            ain_regs->adc_bias_gain.value = _adc_bias_gain.value;
        }

    } else {
        mic_gain = (mic_gain + 3) / 6;
        if (mic_gain > 9)
            mic_gain = 9;

        ain_regs->source_ctrl.bits.magnif_sel = mic_gain;
    }

    return 0;
}

uint32_t AudioInGetAvadParamUsing(AUDIO_IN_READ_ITPARAM_SEL sel, AUDIO_IN_READ_ITPARAM_TYPE type)
{
    volatile AUDIO_IN_REGS *regs = (volatile AUDIO_IN_REGS *)(MCU_REG_BASE_AIN);
    regs->avad_ctrl.bits.read_itpara_sel = (AIN_AVAD_READ_ITPARAM_SEL)sel;
    return AUDIO_IN_READ_ITPARAM_ITL == type ? regs->itl_using.value : regs->itu_using.value;
}

uint8_t AudioInGetAvadState(void)
{
    volatile AUDIO_IN_REGS *regs = (volatile AUDIO_IN_REGS *)(MCU_REG_BASE_AIN);
    return regs->read_state.bits.avad_state;
}

int AudioInSetMicEnable(unsigned int mask)
{
    volatile AUDIO_IN_REGS *regs = (volatile AUDIO_IN_REGS *)(MCU_REG_BASE_AIN);

    if (regs->source_ctrl.bits.source_sel == AUDIO_IN_INPUT_SOURCE_AMIC)
    {
        unsigned int channel_sel = regs->channel_sel.value;
        unsigned int channel_work_en = mask << (8 - CONFIG_MIC_ARRAY_MIC_NUM);
        unsigned int adc_on = 0;

        for (int i = 0; i < 8; ++i) {
            // check each actived mic in channel_sel, and enable their adc.
            if ((channel_work_en >> i) & 1) {
                unsigned char channel_index = (channel_sel >> (i * 4)) & 0xf;
                unsigned char channel_adc_on = 1 << channel_index;
                for (int j = 0; j < 4; ++j)
                    adc_on |= channel_adc_on << (j * 8);
            }
        }

        unsigned int adc_pd = ~adc_on;
        regs->adc_bias_gain.value = adc_pd;
        regs->adc_ana_bias_pd.bits.ana_bias_pd = adc_pd & 0xff;
        AUDIO_IN_ADC_PGA_PD _adc_pga_pd = regs->adc_pga_pd;
        _adc_pga_pd.value = adc_pd;
        _adc_pga_pd.bits.adc_vad_pd = 0xff;
        regs->adc_pga_pd.value = _adc_pga_pd.value;

    }

    regs->source_ctrl.bits.channel_work_en = mask << (8 - CONFIG_MIC_ARRAY_MIC_NUM);
    return 0;
}

unsigned int AudioInGetMicEnable(void)
{
    volatile AUDIO_IN_REGS *regs = (volatile AUDIO_IN_REGS *)(MCU_REG_BASE_AIN);
    return regs->source_ctrl.bits.channel_work_en >> (8 - CONFIG_MIC_ARRAY_MIC_NUM);
}

int AudioInGetMicOverflow(void)
{
    volatile AUDIO_IN_REGS *regs = (volatile AUDIO_IN_REGS *)(MCU_REG_BASE_AIN);
    return regs->agc_state.bits.filter_overflow;
}
