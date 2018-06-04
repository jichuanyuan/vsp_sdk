/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * All Rights Reserved!
 *
 * audio_board.c: Audio Driver for GX8008_EVB_V1.0 board
 *
 */

#include <autoconf.h>

#include <driver/audio_mic.h>
#include <driver/audio_out.h>
#include <driver/irq.h>
#include <driver/delay.h>
#include <driver/gpio.h>

#include <base_addr.h>
#include <audio_in_regs.h>
#include <misc_regs.h>

//=================================================================================================

#ifdef CONFIG_BOARD_NRE_EVB_1V_DMIC_6_LED_12_BUTTON_4

const AUDIO_IN_SOURCE_CTRL _source_ctrl = {
    .bits = {
        .source_sel = AUDIO_IN_INPUT_SOURCE_DMIC,
        .filter_mag_en = AUDIO_IN_INPUT_FILTER_DMIC,
        .magnif_sel = AUDIO_IN_INPUT_GAIN_32,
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
#if CONFIG_MIC_ARRAY_MIC_NUM == 2
        .channel_0_sel = 0xf,
        .channel_1_sel = 0xf,
        .channel_2_sel = 0xf,
        .channel_3_sel = 0xf,
        .channel_4_sel = 0xf,
        .channel_5_sel = 0xf,
        .channel_6_sel = 5,
        .channel_7_sel = 2,
#else
        .channel_0_sel = 0xf,
        .channel_1_sel = 0xf,
        .channel_2_sel = 1,
        .channel_3_sel = 0,
        .channel_4_sel = 3,
        .channel_5_sel = 2,
        .channel_6_sel = 5,
        .channel_7_sel = 4,
#endif
    }
};

const AUDIO_IN_ADC_BIAS_GAIN _adc_bias_gain = {
    .bits = {
#if CONFIG_MIC_ARRAY_MIC_NUM == 2
        .adc_cm_bias_pd = 0x00,
        .adc_micbias_pd = 0x00,
        .adc_boost_gain_pd = 0x00,
        .adc_boost_gain_bypass = 0x00
#else
        .adc_cm_bias_pd = 0x00,
        .adc_micbias_pd = 0x00,
        .adc_boost_gain_pd = 0x00,
        .adc_boost_gain_bypass = 0x00
#endif
    }
};

const AUDIO_IN_ADC_PGA_PD _adc_pga_pd = {
    .bits = {
#if CONFIG_MIC_ARRAY_MIC_NUM == 2
        .adc_pga_pd = 0x00,
        .adc_pga_all_bypass = 0x00,
        .adc_pd = 0x00,
        .adc_vad_pd = 0xff
#else
        .adc_pga_pd = 0x00,
        .adc_pga_all_bypass = 0x00,
        .adc_pd = 0x00,
        .adc_vad_pd = 0xff
#endif
    }
};

const AUDIO_IN_GXADC_CTRL _gxadc_ctrl = {
    .bits = {
        .gxadc_mic_en_after_avad = 0xff,
        .pga_gain_after_avad = 8,
        .boost_gain_after_avad = 1,
        .gxadc_open_auto = 1
    }
};

int AudioInBoardInit()
{
    volatile AUDIO_IN_REGS *regs = (volatile AUDIO_IN_REGS *)(MCU_REG_BASE_AIN);

    regs->source_ctrl.value = _source_ctrl.value;
    regs->channel_sel.value = _channel_sel.value;
    regs->avad_ctrl.value = _avad_ctrl.value;

    // TODO: Experience Value, need tuning
    regs->itl_reg.value = 0x5000;
    regs->itu_reg.value = 0x5000;

    regs->adc_bias_gain.value   = _adc_bias_gain.value;
    regs->adc_pga_pd.value      = _adc_pga_pd.value;
    regs->adc_vad_restore.value = 0x00000000; // reset avad
    regs->adc_boost_gain.value  = 0x00000000;
    regs->adc_pga_gain.value    = 0x99999999;

    regs->adc_clk_inv.value     = 0x00000001;
    regs->adc_vad_sh.value      = 0x0000ffff;
    regs->adc_ldo_pd.value      = 0x00000000;
    regs->adc_ldo_set.value     = 0x00000004;
#if CONFIG_MIC_ARRAY_MIC_NUM == 2
    regs->adc_ana_bias_pd.value = 0x00000000;
#else
    regs->adc_ana_bias_pd.value = 0x00000000;
#endif
    regs->adc_vad_restore.value = 0x000000ff;

    AudioInSetMicGain(30);

    // Set Audio Reference
    regs->echo_source_ctrl.bits.echo_source_sel = AIN_ECHO_SOURCE_SEL_AMIC;
    regs->echo_source_ctrl.bits.echo_filter_mag_en = AIN_ECHO_FILTER_AMIC;
    regs->echo_source_ctrl.bits.echo_magnif_sel = 0;
    regs->echo_source_ctrl.bits.echo_channel_0_sel = 4;
    regs->echo_source_ctrl.bits.echo_channel_1_sel = 1;
    regs->i2s_genclk.bits.adc_clk_mode     = AIN_I2S_ADC_CLK_MODE_MASTER;
    regs->i2s_adcinfo.bits.data_format     = AIN_I2S_DATA_FORMAT_I2S;
    regs->i2s_adcinfo.bits.pcm_length      = AIN_I2S_PCM_LENGTH_24BIT;
    regs->i2s_adcinfo.bits.i2s_source_sel  = AIN_I2S_SOURCE_SEL_AUDIO_PLAY;
    regs->i2s_adcinfo.bits.second_sdata_en = 0;

    return 0;
}

#endif

#ifdef CONFIG_BOARD_NRE_EVB_1V_AMIC_6_LED_12_BUTTON_4

const AUDIO_IN_SOURCE_CTRL _source_ctrl = {
    .bits = {
        .source_sel = AUDIO_IN_INPUT_SOURCE_AMIC,
        .filter_mag_en = AUDIO_IN_INPUT_FILTER_AMIC,
        .magnif_sel = AUDIO_IN_INPUT_GAIN_2,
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

const AUDIO_IN_CHANNEL_SEL _channel_sel = {
    .bits = {
#if CONFIG_MIC_ARRAY_MIC_NUM == 2
        .channel_0_sel = 0xf,
        .channel_1_sel = 0xf,
        .channel_2_sel = 0xf,
        .channel_3_sel = 0xf,
        .channel_4_sel = 0xf,
        .channel_5_sel = 0xf,
        .channel_6_sel = 5,
        .channel_7_sel = 2,
#else
        .channel_0_sel = 0xf,
        .channel_1_sel = 0xf,
        .channel_2_sel = 1,
        .channel_3_sel = 2,
        .channel_4_sel = 7,
        .channel_5_sel = 5,
        .channel_6_sel = 6,
        .channel_7_sel = 4,
#endif
    }
};

const AUDIO_IN_AVAD_CTRL _avad_ctrl = {
    .bits = {
        .frame_mode = AIN_AVAD_FRAME_LENGTH_5MS,
        .it_param_sel = AIN_AVAD_ITV_USER,
        .zcr_bypass = 1,
        .read_itpara_sel = 0,
        .set_itpara_sel = 0,
        .ch_avad_en = 0x80,
        .echo_ch_avad_en = 0,
        .echo_avad_mode = AIN_AVAD_ECHO_AVAD_MODE_INTERNAL,
        .avad_mode = AIN_AVAD_AVAD_MODE_INTERNAL,
        .avad_bypass = 0,
        .amic_avad_rstn_inv_en = 0,
        .avad_soft_rstn = 1,
    }
};

const AUDIO_IN_ADC_BIAS_GAIN _adc_bias_gain = {
    .bits = {
#if CONFIG_MIC_ARRAY_MIC_NUM == 2
        .adc_cm_bias_pd = 0x00,
        .adc_micbias_pd = 0x00,
        .adc_boost_gain_pd = 0x00,
        .adc_boost_gain_bypass = 0x00
#else
        .adc_cm_bias_pd = 0x00,
        .adc_micbias_pd = 0x00,
        .adc_boost_gain_pd = 0x00,
        .adc_boost_gain_bypass = 0x00
#endif
    }
};

const AUDIO_IN_ADC_PGA_PD _adc_pga_pd = {
    .bits = {
#if CONFIG_MIC_ARRAY_MIC_NUM == 2
        .adc_pga_pd = 0x00,
        .adc_pga_all_bypass = 0x00,
        .adc_pd = 0x00,
        .adc_vad_pd = 0xff
#else
        .adc_pga_pd = 0x00,
        .adc_pga_all_bypass = 0x00,
        .adc_pd = 0x00,
        .adc_vad_pd = 0xff
#endif
    }
};

const AUDIO_IN_GXADC_CTRL _gxadc_ctrl = {
    .bits = {
        .gxadc_mic_en_after_avad = 0xff,
        .pga_gain_after_avad = 8,
        .boost_gain_after_avad = 1,
        .gxadc_open_auto = 1
    }
};

int AudioInBoardInit()
{
    volatile AUDIO_IN_REGS *regs = (volatile AUDIO_IN_REGS *)(MCU_REG_BASE_AIN);

    regs->source_ctrl.value = _source_ctrl.value;
    regs->channel_sel.value = _channel_sel.value;
    regs->avad_ctrl.value = _avad_ctrl.value;

    // TODO: Experience Value, need tuning
    regs->itl_reg.value = 0x5000;
    regs->itu_reg.value = 0x5000;

    regs->adc_bias_gain.value   = _adc_bias_gain.value;
    regs->adc_pga_pd.value      = _adc_pga_pd.value;
    regs->adc_vad_restore.value = 0x00000000; // reset avad

    regs->adc_clk_inv.value     = 0x00000001;
    regs->adc_vad_sh.value      = 0x0000ffff;
    regs->adc_ldo_pd.value      = 0x00000000;
#if CONFIG_MIC_ARRAY_MIC_NUM == 2
    regs->adc_ana_bias_pd.value = 0x00000000;
#else
    regs->adc_ana_bias_pd.value = 0x00000000;
#endif
    regs->adc_vad_restore.value = 0x000000ff;

    AudioInSetMicGain(24);

    // Set Audio Reference
    regs->echo_source_ctrl.bits.echo_source_sel = AIN_ECHO_SOURCE_SEL_AMIC;
    regs->echo_source_ctrl.bits.echo_filter_mag_en = AIN_ECHO_FILTER_AMIC;
    regs->echo_source_ctrl.bits.echo_magnif_sel = 0;
    regs->echo_source_ctrl.bits.echo_channel_0_sel = 4;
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

int AudioOutBoardInit()
{
    // Enable DAC Out
    AudioOutSetupDAC();

    return 0;
}

