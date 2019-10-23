/* Voice Signal Preprocess
 * Copyright (C) 2001-2019 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_voice_player.h: vsp voice player, data from flash
 *
 */

#ifndef __VSP_VOICE_PLAYER_H__
#define __VSP_VOICE_PLAYER_H__

int VspVoicePlayerInit(void *priv);

int VspVoicePlayerPlay(int offset, unsigned int size); // offset: input data's address in flash

int VspVoicePlayerTick(void *priv);

#endif /* __VSP_VOICE_PLAYER_H__ */
