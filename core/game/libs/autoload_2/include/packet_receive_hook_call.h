#pragma once

#include "types.h"

typedef struct Unk02072498 Unk02072498;

#ifdef __cplusplus
extern "C" {
#endif

s32 WBT_CallPacketRecvHook(Unk02072498 *transfer, s32 entryIndex, u8 *cursor, s32 packetSize);

#ifdef __cplusplus
}
#endif
