/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * All Rights Reserved!
 *
 * audio_board.c: Audio Driver for SSD "Green Board"
 *                HW Engineer didn't print version on board. NOT PROFESSIONAL!!!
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
#ifdef CONFIG_BOARD_NRE_SSD_1V_DMIC_6_LED_12_BUTTON_4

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
        .channel_7_sel = 4,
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

int AudioInBoardInit()
{
    volatile AUDIO_IN_REGS *regs = (volatile AUDIO_IN_REGS *)(MCU_REG_BASE_AIN);

    regs->source_ctrl.value = _source_ctrl.value;
    regs->channel_sel.value = _channel_sel.value;
    regs->avad_ctrl.value = _avad_ctrl.value;

    // TODO: Experience Value, need tuning
    regs->itl_reg.value = 0x5000;
    regs->itu_reg.value = 0x5000;

    AudioInSetMicGain(30);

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

#ifdef CONFIG_BOARD_NRE_SSD_1V_AMIC_6_LED_12_BUTTON_4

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
        .channel_7_sel = 4,
#else
        .channel_0_sel = 0xf,
        .channel_1_sel = 0xf,
        .channel_2_sel = 3,
        .channel_3_sel = 2,
        .channel_4_sel = 7,
        .channel_5_sel = 6,
        .channel_6_sel = 5,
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

    regs->adc_ldo_pd.value      = 0x00000000;
    regs->adc_ldo_set.bits.ldo_voltage = 0x4;

    regs->adc_clk_inv.value     = 0x00000001;
    regs->adc_vad_sh.value      = 0x00000000;

    AudioInSetMicEnable(0xff);

    AudioInSetMicGain(24);

    // Set Audio REF (Internal Loop)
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

#ifdef CONFIG_BOARD_NRE_SSD_1V_AMIC_4_LINEAR_BOARD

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
        .channel_6_sel = 3,
        .channel_7_sel = 4,
#else
        .channel_0_sel = 0xf,
        .channel_1_sel = 0xf,
        .channel_2_sel = 0xf,
        .channel_3_sel = 0xf,
        .channel_4_sel = 0,
        .channel_5_sel = 2,
        .channel_6_sel = 3,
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

    regs->adc_ldo_pd.value      = 0x00000000;
    regs->adc_ldo_set.bits.ldo_voltage = 0x4;

    regs->adc_clk_inv.value     = 0x00000001;
    regs->adc_vad_sh.value      = 0x00000000;

    AudioInSetMicEnable(0xff);

    AudioInSetMicGain(24);

    // Set Audio REF (Internal Loop)
    regs->echo_source_ctrl.bits.echo_source_sel = AIN_ECHO_SOURCE_SEL_I2S;
    regs->echo_source_ctrl.bits.echo_filter_mag_en = AIN_ECHO_FILTER_I2S;
    regs->echo_source_ctrl.bits.echo_magnif_sel = 0;
    regs->echo_source_ctrl.bits.echo_channel_0_sel = 5;
    regs->echo_source_ctrl.bits.echo_channel_1_sel = 6;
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

    mdelay(1000);

    // Turn on external amplifier
    GpioSetDirection(19, GPIO_DIRECTION_OUTPUT);
    GpioSetLevel(19, GPIO_LEVEL_LOW);

    return 0;
}

