/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_uac_core.h: vsp uac core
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
void uac_core_init(void *aout_buff);
void uac_core_task (void);
void uac_core_callback (unsigned int recv_size);

#endif
