/* Voice Signal Preprocess
 * Copyright (C) 1991-2017 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_alsa_pcm.h: VSP ALSA PCM interface
 *
 */

#ifndef __VSP_ALSA_PCM_H__
#define __VSP_ALSA_PCM_H__

#include <sound/core.h>

int VspAlsaPcmInit(struct snd_card *card);
int VspAlsaPcmDone(void);

int VspAlsaPcmSuspend(void);
int VspAlsaPcmResume(void);

#endif  /* __VSP_ALSA_PCM_H__ */
