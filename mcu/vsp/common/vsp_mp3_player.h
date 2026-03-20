#ifndef VSP_MP3_PLAYER_H
#define VSP_MP3_PLAYER_H

#include "vsp_voice_player.h"

int VspVoicePlayerInitMp3(PLAYER_HANDLE *player_handle);
int VspVoicePlayerProcMp3(int mp3_offset, unsigned int mp3_size);
int VspVoicePlayerPlayMp3ByFrame(void);
void VspVoicePlayerStopMp3(void);

#endif /* VSP_MP3_PLAYER_H */
