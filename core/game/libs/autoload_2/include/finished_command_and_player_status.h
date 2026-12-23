#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

u32 SNDi_GetFinishedCommandTag(void);
s32 SND_GetPlayerLocalVariable(s32 playerNo, s32 varNo);
u32 SND_GetPlayerStatus(void);
u16 SND_CalcChannelVolume(s32 dB);

#ifdef __cplusplus
}
#endif
