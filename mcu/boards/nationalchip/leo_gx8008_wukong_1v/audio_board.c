/* Voice Signal Preprocess
 * Copyright (C) 2001-2023 NationalChip Co., Ltd
 * All Rights Reserved!
 *
 * audio_board.c: Audio Driver for BOARD_GX8008_WUKONG_1V board
 *
 */

#include <autoconf.h>

#include <driver/audio_mic.h>
#include <driver/audio_out.h>
#include <driver/irq.h>
#include <driver/delay.h>
#include <driver/gpio.h>

#include "include/board_config.h"
#include <base_addr.h>
#include <audio_in_regs.h>
#include <audio_out_regs.h>
#include <misc_regs.h>

//=================================================================================================

const AUDIO_IN_SOURCE_CTRL _source_ctrl = {
    .bits = {
#ifdef CONFIG_BOARD_GX8008_WUKONG_HAS_AMIC
        .source_sel = AUDIO_IN_INPUT_SOURCE_AMIC,
        .filter_mag_en = AUDIO_IN_INPUT_FILTER_AMIC,
#elif defined CONFIG_BOARD_GX8008_WUKONG_HAS_DMIC
        .source_sel = AUDIO_IN_INPUT_SOURCE_DMIC,
        .filter_mag_en = AUDIO_IN_INPUT_FILTER_DMIC,
#else
        .source_sel = AUDIO_IN_INPUT_SOURCE_I2S,
        .filter_mag_en = AUDIO_IN_INPUT_FILTER_I2S,
#endif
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
#if (defined CONFIG_BOARD_GX8008_WUKONG_HAS_DMIC) || (defined CONFIG_BOARD_GX8008_WUKONG_HAS_DMIC_REF)
        .dmic_soft_rstn = 0,
#else
        .dmic_soft_rstn = 1,
#endif
        .i2s_soft_rstn = 1
    }
};

#ifdef CONFIG_BOARD_GX8008_WUKONG_HAS_AMIC
# define _AMIC_BIOS 1
#else
# define _AMIC_BIOS 0
#endif

const AUDIO_IN_CHANNEL_SEL _channel_sel = {
    .bits = {
#if CONFIG_MIC_ARRAY_MIC_NUM == 1
        .channel_0_sel = 0xf,
        .channel_1_sel = 0xf,
        .channel_2_sel = 0xf,
        .channel_3_sel = 0xf,
        .channel_4_sel = 0xf,
        .channel_5_sel = 0xf,
        .channel_6_sel = 0xf,
        .channel_7_sel = CONFIG_BOARD_AIN_CHANNEL_7 + _AMIC_BIOS,
#endif
#if CONFIG_MIC_ARRAY_MIC_NUM == 2
        .channel_0_sel = 0xf,
        .channel_1_sel = 0xf,
        .channel_2_sel = 0xf,
        .channel_3_sel = 0xf,
        .channel_4_sel = 0xf,
        .channel_5_sel = 0xf,
        .channel_6_sel = CONFIG_BOARD_AIN_CHANNEL_6 + _AMIC_BIOS,
        .channel_7_sel = CONFIG_BOARD_AIN_CHANNEL_7 + _AMIC_BIOS,
#endif
#if CONFIG_MIC_ARRAY_MIC_NUM == 3
        .channel_0_sel = 0xf,
        .channel_1_sel = 0xf,
        .channel_2_sel = 0xf,
        .channel_3_sel = 0xf,
        .channel_4_sel = 0xf,
        .channel_5_sel = CONFIG_BOARD_AIN_CHANNEL_5 + _AMIC_BIOS,
        .channel_6_sel = CONFIG_BOARD_AIN_CHANNEL_6 + _AMIC_BIOS,
        .channel_7_sel = CONFIG_BOARD_AIN_CHANNEL_7 + _AMIC_BIOS,
#endif
#if CONFIG_MIC_ARRAY_MIC_NUM == 4
        .channel_0_sel = 0xf,
        .channel_1_sel = 0xf,
        .channel_2_sel = 0xf,
        .channel_3_sel = 0xf,
        .channel_4_sel = CONFIG_BOARD_AIN_CHANNEL_4 + _AMIC_BIOS,
        .channel_5_sel = CONFIG_BOARD_AIN_CHANNEL_5 + _AMIC_BIOS,
        .channel_6_sel = CONFIG_BOARD_AIN_CHANNEL_6 + _AMIC_BIOS,
        .channel_7_sel = CONFIG_BOARD_AIN_CHANNEL_7 + _AMIC_BIOS,
#endif
#if CONFIG_MIC_ARRAY_MIC_NUM == 5
        .channel_0_sel = 0xf,
        .channel_1_sel = 0xf,
        .channel_2_sel = 0xf,
        .channel_3_sel = CONFIG_BOARD_AIN_CHANNEL_3 + _AMIC_BIOS,
        .channel_4_sel = CONFIG_BOARD_AIN_CHANNEL_4 + _AMIC_BIOS,
        .channel_5_sel = CONFIG_BOARD_AIN_CHANNEL_5 + _AMIC_BIOS,
        .channel_6_sel = CONFIG_BOARD_AIN_CHANNEL_6 + _AMIC_BIOS,
        .channel_7_sel = CONFIG_BOARD_AIN_CHANNEL_7 + _AMIC_BIOS,
#endif
#if CONFIG_MIC_ARRAY_MIC_NUM == 6
        .channel_0_sel = 0xf,
        .channel_1_sel = 0xf,
        .channel_2_sel = CONFIG_BOARD_AIN_CHANNEL_2 + _AMIC_BIOS,
        .channel_3_sel = CONFIG_BOARD_AIN_CHANNEL_3 + _AMIC_BIOS,
        .channel_4_sel = CONFIG_BOARD_AIN_CHANNEL_4 + _AMIC_BIOS,
        .channel_5_sel = CONFIG_BOARD_AIN_CHANNEL_5 + _AMIC_BIOS,
        .channel_6_sel = CONFIG_BOARD_AIN_CHANNEL_6 + _AMIC_BIOS,
        .channel_7_sel = CONFIG_BOARD_AIN_CHANNEL_7 + _AMIC_BIOS,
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
#ifdef CONFIG_BOARD_ANALOG_VAD
        .echo_avad_mode = AIN_AVAD_ECHO_AVAD_MODE_EXTERNAL,
        .avad_mode = AIN_AVAD_AVAD_MODE_EXTERNAL,
#else
        .echo_avad_mode = AIN_AVAD_ECHO_AVAD_MODE_INTERNAL,
        .avad_mode = AIN_AVAD_AVAD_MODE_INTERNAL,
#endif
        .avad_bypass = 0,
        .amic_avad_rstn_inv_en = 0,
        .avad_soft_rstn = 1,
    }
};

#ifdef CONFIG_BOARD_GX8008_WUKONG_HAS_AMIC_REF
#define _AMIC_REF_BIOS 1
#endif

int AudioInBoardInit()
{
    volatile AUDIO_IN_REGS *regs = (volatile AUDIO_IN_REGS *)(MCU_REG_BASE_AIN);

    regs->source_ctrl.value = _source_ctrl.value;
    regs->channel_sel.value = _channel_sel.value;
    regs->avad_ctrl.value = _avad_ctrl.value;
    regs->i2s_adcinfo.bits.second_sdata_en = 0;

#if (defined CONFIG_BOARD_GX8008_WUKONG_HAS_AMIC_REF || defined CONFIG_BOARD_GX8008_WUKONG_HAS_AMIC)
    regs->adc_ldo_pd.value              = 0x00000000;
    regs->adc_ldo_set.bits.bandgap_pd   = 0x0;
    regs->adc_ldo_set.bits.ldo_voltage  = 0x4;
    regs->adc_clk_inv.value             = 0x00000000;
    mdelay(60);
#endif

#ifdef CONFIG_BOARD_ANALOG_VAD
    AudioInSetAnalogVadParamUsing(AUDIO_IN_AVAD_THRESHOLD_VOLTAGE_11, AUDIO_IN_AVAD_PREAMP_INVALID);
#else
    AudioInSetDigitalVadParamUsing(AUDIO_IN_READ_ITPARAM_ITL, 0x15000);
    AudioInSetDigitalVadParamUsing(AUDIO_IN_READ_ITPARAM_ITU, 0x15000);
#endif

#ifdef CONFIG_BOARD_MIC_SET_DC_ENABLE
    AudioInSetMicDcEnable(AUDIO_IN_MIC_PRE_DC_FILTER_ENABLE | AUDIO_IN_MIC_POST_DC_FILTER_ENABLE);
#else
    AudioInSetMicDcEnable(AUDIO_IN_MIC_PRE_DC_FILTER_DISABLE | AUDIO_IN_MIC_POST_DC_FILTER_DISABLE);
#endif

#ifdef CONFIG_BOARD_REF_SET_DC_ENABLE
    AudioInSetRefDcEnable(AUDIO_IN_REF_PRE_DC_FILTER_ENABLE | AUDIO_IN_REF_POST_DC_FILTER_ENABLE);
#else
    AudioInSetRefDcEnable(AUDIO_IN_REF_POST_DC_FILTER_DISABLE | AUDIO_IN_REF_PRE_DC_FILTER_DISABLE);
#endif

    AudioInSetMicEnable(0xff);
#ifdef CONFIG_BOARD_GX8008_WUKONG_HAS_AMIC
    AudioInSetMicGain(CONFIG_BOARD_AMIC_GAIN);
#elif defined CONFIG_BOARD_GX8008_WUKONG_HAS_DMIC
    AudioInSetMicGain(CONFIG_BOARD_DMIC_GAIN);
#endif

    //  Set Audio REF (Internal Loop)
#ifdef CONFIG_BOARD_GX8008_WUKONG_HAS_INTERNAL_REF
    AudioInSetRefSource(AUDIO_IN_REF_SOURCE_INTERNAL_LOOP, CONFIG_BOARD_REF_CHANNEL_0, CONFIG_BOARD_REF_CHANNEL_1);
#elif defined CONFIG_BOARD_GX8008_WUKONG_HAS_AMIC_REF
    AudioInSetRefSource(AUDIO_IN_REF_SOURCE_AMIC, CONFIG_BOARD_REF_CHANNEL_0 + _AMIC_REF_BIOS, CONFIG_BOARD_REF_CHANNEL_1 + _AMIC_REF_BIOS);
#elif defined CONFIG_BOARD_GX8008_WUKONG_HAS_DMIC_REF
    AudioInSetRefSource(AUDIO_IN_REF_SOURCE_DMIC, CONFIG_BOARD_REF_CHANNEL_0, CONFIG_BOARD_REF_CHANNEL_1);
#elif defined CONFIG_BOARD_GX8008_WUKONG_HAS_I2S_S_REF
    AudioInSetRefSource(AUDIO_IN_REF_SOURCE_I2S_SLAVE, CONFIG_BOARD_REF_CHANNEL_0, CONFIG_BOARD_REF_CHANNEL_1);
#elif defined CONFIG_BOARD_GX8008_WUKONG_HAS_I2S_M_REF
    AudioInSetRefSource(AUDIO_IN_REF_SOURCE_I2S_MASTER, CONFIG_BOARD_REF_CHANNEL_0, CONFIG_BOARD_REF_CHANNEL_1);
#endif
    AudioInSetRefEnable(0xff);
#ifdef CONFIG_BOARD_GX8008_WUKONG_HAS_AMIC_REF
    AudioInSetRefGain(CONFIG_BOARD_AMIC_REF_GAIN);
#else
    AudioInSetRefGain(CONFIG_BOARD_OTHER_REF_GAIN);
#endif

    return 0;
}

//=================================================================================================
int AudioOutBoardInit()
{

    // 需确保 CONFIG_BOARD_GPIO_MUTE_SPK 复用为 普通gpio
    GpioSetDirection(CONFIG_BOARD_GPIO_MUTE_SPK, GPIO_DIRECTION_OUTPUT);
    GpioSetLevel(CONFIG_BOARD_GPIO_MUTE_SPK, CONFIG_BOARD_GPIO_MUTE_SPK_LEVEL);
    mdelay(20); // Turn on the mute circuit to prevent popping

    AudioOutSetupDAC();

    GpioSetDirection(CONFIG_BOARD_GPIO_MUTE_SPK, GPIO_DIRECTION_OUTPUT);
    GpioSetLevel(CONFIG_BOARD_GPIO_MUTE_SPK, !CONFIG_BOARD_GPIO_MUTE_SPK_LEVEL);
    mdelay(20); // Turn off the mute circuit

    return 0;
}

int AudioOutExternCodecInit(void)
{
    return 0;
}
