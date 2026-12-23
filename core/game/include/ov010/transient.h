#pragma once

#include "types.h"
#include "ov010/common.h"

extern "C" const s32 gThrottledPartRowsPlainSecond[40];

void DrawTransientPool(void);

struct OamSourceEntry;

class Vector;

void RemoveLiveThrottledParts(void);

void AddLiveThrottledParts(void);

void RemoveTransientFromPool(s32 poolIndex);

extern const s32 gFirstPartVelocityXs[4];

extern const s32 gScatterPartVelocityXs[4];

extern const s32 gScatterPartOffsets[8];

extern const s32 gFirstPartVelocityYRows[4][4];

extern const s32 *gThrottledPartTables[4];

extern OamSourceEntry *(*gScatteredPartEntryTables[][2])[3];

extern const s32 gFallInWorldVelocityXs[2];

extern const s32 gCountPositionXs[8];

extern const u8 gSequenceStepFrameCounts[8];

extern const u8 gSequenceStepCounts[8];

extern const u8 gSequenceFrameIndices[40];

extern const u16 gDrawParamCycle[4];

extern OamSourceEntry *gHandleOrKindEntries[];

typedef struct TransientKindFuncs {
    /* 00 */ TransientFn mSetupFunc;
    /* 08 */ TransientFn mDrawFunc;
    /* 10 */ TransientFn mInitialFunc;
} TransientKindFuncs;

void UpdateTransientPool(void);

void AddTransientToPool(u32 kind, Vector *pos, u32 unreadValue, s16 direction, s8 slotIndex, u32 initValue);

BOOL AddTransientForSlotToPool(s8 kind, Vector *pos, s8 slotIndex);

BOOL ForwardToTransientPoolNop(void);
