/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * All rights reserved!
 *
 * audio_board.c: Audio Driver for ROKID_AI_DEV_BOARD_V1.0 board
 *
 */

#include <autoconf.h>

#include <driver/audio_mic.h>
#include <driver/audio_ref.h>
#include <driver/audio_out.h>
#include <driver/irq.h>
#include <driver/delay.h>
#include <driver/gpio.h>

#include <base_addr.h>
#include <audio_in_regs.h>
#include <misc_regs.h>

//=================================================================================================

#ifdef CONFIG_BOARD_GX8010_NRE_RKD_V2_0

const AUDIO_IN_SOURCE_CTRL _source_ctrl = {
    .bits = {
        .source_sel = AUDIO_IN_INPUT_SOURCE_DMIC,
        .filter_mag_en = AUDIO_IN_INPUT_FILTER_DMIC,
        .magnif_sel = AUDIO_IN_INPUT_GAIN_16,
        .i2s_channel_sel = 0,
        .channel_work_en = (0xff << (8 - CONFIG_MIC_ARRAY_MIC_NUM)) & 0xff,
        .i2sout_sys_gate_enable = 0,
        .else_rst_auto_enable = 0,
        .else_gate_auto_enable = 1,
        .cic_clk_inv_en = 0,
        .mclk_out_sel = 0, // 256*fs 即 12.288M
        .else_sys_gate_enable = 1,
        .i2sin_sys_gate_enable = 1,
        .dmic_sys_gate_enable = 1,
        .i2sout_test_mode = 0,
        .i2sout_soft_rstn = 0,
        .dmic_soft_rstn = 0,
        .i2s_soft_rstn = 1
    }
};

const AUDIO_IN_AVAD_CTRL _avad_ctrl = {
    .bits = {
        .frame_mode = AIN_AVAD_FRAME_LENGTH_5MS,
        .it_param_sel = AIN_AVAD_ITV_USER,
        .zcr_bypass = 0,
        .read_itpara_sel = 0,
        .set_itpara_sel = 0,
        .ch_avad_en = 0xFF,
        .echo_ch_avad_en = 0,
        .echo_avad_mode = AIN_AVAD_ECHO_AVAD_MODE_INTERNAL,
        .avad_mode = AIN_AVAD_AVAD_MODE_INTERNAL,
        .avad_bypass = 0,
        .amic_avad_rstn_inv_en = 0,
        .avad_soft_rstn = 1,
    }
};

const AUDIO_IN_CHANNEL_SEL _channel_sel = {
    .bits = {
        .channel_0_sel = 0xf,
        .channel_1_sel = 0xf,
        .channel_2_sel = 0xf,
        .channel_3_sel = 0xf,
        .channel_4_sel = 0x1,
        .channel_5_sel = 0x0,
        .channel_6_sel = 0x3,
        .channel_7_sel = 0x2,
    }
};

int AudioInBoardInit()
{
    volatile AUDIO_IN_REGS *regs = (volatile AUDIO_IN_REGS *)(MCU_REG_BASE_AIN);

    regs->source_ctrl.value = _source_ctrl.value;
    regs->channel_sel.value = _channel_sel.value;
    regs->avad_ctrl.value = _avad_ctrl.value;

    // TODO: Experience Value, need tuning
    regs->itl_reg.value = 0x15000;
    regs->itu_reg.value = 0x15000;

    AudioInSetMicGain(24);

    // Set Audio Reference
    regs->echo_source_ctrl.bits.echo_source_sel = AIN_ECHO_SOURCE_SEL_I2S;
    regs->echo_source_ctrl.bits.echo_filter_mag_en = AIN_ECHO_FILTER_I2S;
    regs->echo_source_ctrl.bits.echo_magnif_sel = 0;
    regs->echo_source_ctrl.bits.echo_channel_0_sel = 0;
    regs->echo_source_ctrl.bits.echo_channel_1_sel = 1;
    regs->i2s_genclk.bits.adc_clk_mode     = AIN_I2S_ADC_CLK_MODE_MASTER;
    regs->i2s_adcinfo.bits.data_format     = AIN_I2S_DATA_FORMAT_I2S;
    regs->i2s_adcinfo.bits.pcm_length      = AIN_I2S_PCM_LENGTH_24BIT;
    regs->i2s_adcinfo.bits.i2s_source_sel  = AIN_I2S_SOURCE_SEL_AUDIO_PLAY;
    regs->i2s_adcinfo.bits.second_sdata_en = 0;

    return 0;
}

#endif

//=================================================================================================

int AudioInSetPowerMode(AUDIO_IN_POWER_MODE power_mode)
{
#if 0 // Need Rewrite
    //volatile AUDIO_IN_REGS *regs = (volatile AUDIO_IN_REGS *)(MCU_REG_BASE_AIN);
    volatile AUDIO_ADC_REGS *amic_regs = (volatile AUDIO_ADC_REGS *)(MISC_REG_AUDIO_ADC);

    static const AUDIO_BIAS_GAIN _bias_gain_on = {
        .bits = {
            .audio_cm_bias_pd = 0x00,
            .audio_micbias_pd = 0x00,
            .audio_boost_gain_pd = 0x00,
            .audio_boost_gain_bypass = 0x00
        }
    };

    static const AUDIO_ADC_PGA_PD _adc_pga_pd_on = {
        .bits = {
            .audio_pga_pd = 0x00,
            .audio_pga_all_bypass = 0x00,
            .audio_adc_pd = 0x00,
            .audio_vad_pd = 0xfd
        }
    };

    static const AUDIO_BIAS_GAIN _bias_gain_off = {
        .bits = {
            .audio_cm_bias_pd = 0xff,
            .audio_micbias_pd = 0xff,
            .audio_boost_gain_pd = 0xff,
            .audio_boost_gain_bypass = 0xff
        }
    };

    static const AUDIO_ADC_PGA_PD _adc_pga_pd_off = {
        .bits = {
            .audio_pga_pd = 0xff,
            .audio_pga_all_bypass = 0xff,
            .audio_adc_pd = 0xff,
            .audio_vad_pd = 0xff
        }
    };

    static const AUDIO_BIAS_GAIN _bias_gain_avad = {
        .bits = {
            .audio_cm_bias_pd = 0xfc,
            .audio_micbias_pd = 0xfd,
            .audio_boost_gain_pd = 0xff,
            .audio_boost_gain_bypass = 0xff
        }
    };

    static const AUDIO_ADC_PGA_PD _adc_pga_pd_avad = {
        .bits = {
            .audio_pga_pd = 0xfe,
            .audio_pga_all_bypass = 0xfe,
            .audio_adc_pd = 0xfe,
            .audio_vad_pd = 0xfd
        }
    };

    switch (power_mode) {
        case AUDIO_IN_POWER_MODE_ACTIVE:
            amic_regs->bias_gain.value = _bias_gain_on.value;
            amic_regs->adc_pga_pd.value = _adc_pga_pd_on.value;
            break;
        case AUDIO_IN_POWER_MODE_STANDBY:
            amic_regs->bias_gain.value = _bias_gain_off.value;
            amic_regs->adc_pga_pd.value = _adc_pga_pd_off.value;
            break;
        case AUDIO_IN_POWER_MODE_AVAD:
            amic_regs->bias_gain.value = _bias_gain_avad.value;
            amic_regs->adc_pga_pd.value = _adc_pga_pd_avad.value;
            break;
        default:
            break;
    }

    //printf("amic_regs->bias_gain.value = %x\n", amic_regs->bias_gain.value);
    //printf("amic_regs->adc_pga_pd.value = %x\n", amic_regs->adc_pga_pd.value);
#endif
    return 0;
}

//=================================================================================================

int AudioOutBoardInit()
{
    // Enable DAC Out
    AudioOutSetupDAC();

    mdelay(1000);

    //取消静音
    GpioSetDirection(19, GPIO_DIRECTION_OUTPUT);
    GpioSetLevel(19, GPIO_LEVEL_HIGH);

    return 0;
}
