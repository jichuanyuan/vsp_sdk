/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * uac2_core.h: vsp uac2 core
 *
 */

#ifndef __UAC2_CORE_H__
#define __UAC2_CORE_H__

// uac buff manage
unsigned int get_r_ptr(void);
unsigned int get_w_ptr(void);
unsigned int set_w_ptr(unsigned int addr);
unsigned int get_wr_distance(void);
unsigned int get_next_buff(void);

// uac core

enum uac_clock_sync_policy {
    UAC_CLOCK_SYNC_THROUGH_NONE,
    UAC_CLOCK_SYNC_THROUGH_PLAYBACK,
    UAC_CLOCK_SYNC_THROUGH_CAPTURE,
    UAC_CLOCK_SYNC_THROUGH_SOF,
};

typedef struct uac_core_config {
    enum uac_clock_sync_policy policy;

    int           playback_enable;
    void         *aout_buff;
    unsigned int  playback_sample_rate;
    unsigned int  playback_channel_num;
    unsigned int  playback_bitwidth;

    int           capture_enable;
    unsigned int  capture_sample_rate;
    unsigned int  capture_channel_num;
    unsigned int  capture_bitwidth;
} uac_core_config_t;

/*
 * uac_core_init - Init basic uac core data structure
 */
void uac_core_init(uac_core_config_t *config);

void uac_core_task (void);
void uac_core_playback_callback (unsigned int recv_size);
void uac_core_capture_callback  (unsigned int send_size);
void uac_core_put_data          (unsigned int data_size); // like uac_core_playback_callback

#endif
