#pragma once

#include "types.h"
#include "ov054/common.h"

class SlotPlayer;

struct TileBoundsRecord;

struct ProcessKindRecord;

void ResolveFlyingRandomSideContact(FlyingRandomBlock *flyingRandomBlock, SlotPlayer *slotPlayer);

void ResolveFlyingRandomTopContact(FlyingRandomBlock *flyingRandomBlock, SlotPlayer *slotPlayer);

void ResolveFlyingRandomBottomContact(FlyingRandomBlock *flyingRandomBlock, SlotPlayer *slotPlayer);

extern const s32 gFlyingRandomHoldTimerStartValues[3];

extern const Vec3 gFlyingRandomWallSideBounds;

extern const TileBoundsRecord gFlyingRandomSideBounds;

extern const TileBoundsRecord gFlyingRandomUndersideBounds;

extern const TileBoundsRecord gFlyingRandomTopBounds;

extern const s8 gFlyingRandomContentIndices[2][10];

extern const u8 gFlyingRandomContentKinds[8];

extern ProcessKindRecord gFlyingRandomBlockRecord;

class Process;

BOOL LoadFlyingRandomBlockFiles(void);

Process *CreateFlyingRandomBlock(void);
