#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

void SND_SetPlayerLocalVariable(int playerNo, int varNo, int var);
void SND_SetPlayerChannelPriority(int playerNo, int prio);
void SND_SetPlayerVolume(int playerNo, int volume);
void SND_SetPlayerTempoRatio(int playerNo, int ratio);

#ifdef __cplusplus
}
#endif
