#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

void SND_StartPreparedSeq(int playerNo);
void SND_PrepareSeq(int playerNo, const void *base, u32 offset, const void *bank);
void SND_StopSeq(int playerNo);

#ifdef __cplusplus
}
#endif
