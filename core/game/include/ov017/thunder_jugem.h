#pragma once

#include "autoload_2/sine_table.h"
#include "types.h"
#include "ov017/common.h"

class Process;

struct ProcessKindRecord;

void RequestEdgeZoom(s32 requestedX);

extern ProcessKindRecord gThunderJugemRecord;

extern const s32 gSwoopKind2TargetVelocityX[2];

extern const s32 gSwoopKind0TargetVelocityX[2];

extern const s32 gSwoopKind1TargetVelocityX[2];

extern const s32 gOutsideViewVelocityXBySide[2];

extern const s32 gThrowEndTargetVelocityX[2];

extern const s32 gCircleCenterOffsetXBySide[2];

extern const s32 gTargetVelocityXByFacing[2];

extern const s32 gOutsideViewBoxHalfWidthByIndex[3];

extern const u8 gAttackKindByTableIndex[12];

extern ThunderJugemFn gIntroLightningFuncEntry;

extern ThunderJugemFn gIntroGrowFuncEntry;

extern ThunderJugemFn gIntroEndFuncEntry;

extern ThunderJugemFn gFlyAndCreateLightningFuncEntry;

extern ThunderJugemFn gCreateAndThrowFuncEntry;

extern ThunderJugemFn gFlyThenThrowFuncEntry;

extern ThunderJugemFn gFlipFacingFuncEntry;


extern s32 gCurrentSlot;

extern const s32 gEmitterOffsetXBySignBit[2];

extern const s32 gOwnVelocityXByFlippedSignBit[2];

extern const s32 gKnockBackVelocityXBySignBit[2];

extern const s32 gScoreIndexByDamageLevel[3];

extern ThunderJugemFn gKnockBackSpinFuncEntry;

extern ThunderJugemFn gSquashFuncEntry;

extern ThunderJugemFn gHurtAfterStompFuncEntry;

Process *CreateThunderJugem(void);

BOOL LoadThunderJugemFiles(void);
