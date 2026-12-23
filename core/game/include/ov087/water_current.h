#pragma once

#include "types.h"
#include "ov000/reactive_object.h"

struct ProcessKindRecord;

extern ProcessKindRecord gFirstWaterCurrentRecord;
extern ProcessKindRecord gSecondWaterCurrentRecord;
extern ProcessKindRecord gThirdWaterCurrentRecord;
extern ProcessKindRecord gFourthWaterCurrentRecord;

class CurrentParticle {
public:
    CurrentParticle();
    ~CurrentParticle();
    void Draw();
    void Advance();
    BOOL TryStart(s32 posX, s32 posY, s32 directionIndex, u8 startTimer);

    /* 00 */ PlaneVector mPos;
    /* 0c */ PlaneVector mVelocity;
    /* 18 */ u8 mDirectionIndex;
    /* 19 */ u8 mTimer;
    /* 1a */ u8 mDriftFrames;
    /* 1b */ u8 mIsDrifting;
    /* 1c */ u8 mIsActive;
    /* 1d */ u8 pad_1d[3];
};

class WaterCurrent : public ReactiveObject {
public:
    WaterCurrent() {}
    virtual ~WaterCurrent() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL AdvanceNormalState();
    BOOL TryPushPlayer();
    void StartParticle();

    /* 3f4 */ CurrentParticle mParticles[3];
    /* 454 */ u8 pad_454[8];
    /* 45c */ ColliderParams mColliderParams;
    /* 478 */ PlaneVector mWatchedTilePos;
    /* 484 */ u16 mParticleFrames;
    /* 486 */ u8 mDirectionIndex;
    /* 487 */ u8 pad_487;
    /* 488 */ u8 mHasWatchedTile;
    /* 489 */ u8 pad_489[3];
};

extern const s8 gParticleSwayOffsets[4];
extern const s32 gParticleStartSpeedsVertical[4];
extern const s16 gPushByDistance[8];
extern const s32 gScanOffsetsHorizontal[4];
extern const s32 gScanOffsetsVertical[4];
extern const s32 gParticleStartSpeedsHorizontal[4];
extern const s32 gParticleStartOffsets[4][2];
extern const ColliderParams gWaterCurrentColliderParams[4];
