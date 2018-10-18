/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * uac2_core.h: vsp uac2 core
 *
 */

#ifndef _VSP_UAC_CORE_H_
#define _VSP_UAC_CORE_H_

// uac buff manage
unsigned int get_r_ptr(void);
unsigned int get_w_ptr(void);
unsigned int set_w_ptr(unsigned int addr);
unsigned int get_wr_distance(void);
unsigned int get_next_buff(void);

// uac core

/*
 * uac_core_init - Init basic uac core data structure
 */
void uac_core_init(void *aout_buff,
        bool playback_enable, unsigned int playback_sample_rate, unsigned int playback_channel_num, unsigned int
        playback_bitwidth,
        bool capture_enable, unsigned int capture_sample_rate, unsigned int capture_channel_num, unsigned int
        capture_bitwidth);

void uac_core_task (void);
void uac_core_playback_callback (unsigned int recv_size);
void uac_core_capture_callback  (unsigned int send_size);

#endif
