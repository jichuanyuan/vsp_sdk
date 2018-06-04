/* Voice Signal Preprocess
 * Copyright (C) 1991-2017 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_alsa.h: VSP ALSA Device
 *
 */

#ifndef __VSP_ALSA_H__
#define __VSP_ALSA_H__

int VspAlsaInit();
int VspAlsaDone();

int VspAlsaSuspend();
int VspAlsaResume();

#endif /* __VSP_ALSA_H__ */
