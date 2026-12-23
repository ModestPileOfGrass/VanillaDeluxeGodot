#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

s32 SND_CountReservedCommand(void);
s32 SND_CountFreeCommand(void);
u32 SND_IsFinishedCommandTag(u32 tag);
s32 SND_GetCurrentCommandTag(void);

#ifdef __cplusplus
}
#endif
