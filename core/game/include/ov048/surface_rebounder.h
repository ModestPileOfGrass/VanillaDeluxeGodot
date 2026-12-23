#pragma once

#include "types.h"
#include "ov000/reactive_object.h"

struct ProcessKindRecord;

extern ProcessKindRecord gSurfaceRebounderRecord;

class Process;

BOOL LoadFileTableToObjVramOnceWrapper(void);

Process *CreateSurfaceRebounder(void);

class Collider;

class SurfaceRebounder;

typedef BOOL (SurfaceRebounder::*SurfaceRebounderFn)();

extern const u16 gSurfaceRebounderOamFlagsByAtEndPos[2];
extern const u16 gSurfaceRebounderImageIndices[16];
extern const s32 gSurfaceRebounderLaunchValues[25];
extern const ColliderParams gSurfaceRebounderColliderParams;
extern SurfaceRebounderFn gSurfaceRebounderDefaultFuncEntry;

class SurfaceRebounder : public ReactiveObject {
public:
    SurfaceRebounder() {}
    virtual ~SurfaceRebounder() {}
    virtual s32 TryInitOnCreate();
    virtual s32 DrawObject();
    virtual BOOL AdvanceNormalState();
    virtual BOOL AdvanceDefeatedFlightState();
    virtual BOOL AdvanceSoundStartedFlightState();
    virtual void ReactToBlueShellSlide();
    virtual void ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject);
    BOOL AdvanceReboundState();
    void AddRippleAndEmitterOnCrossing();
    BOOL IsEndPosAtOffset(s32 yOffset);
    void UpdateTrail();
    void AddTrailEntry();
    void AdvanceCurrentFuncOrDefault();
    BOOL SetCurrentFunc(SurfaceRebounderFn *newFuncEntry);

    /* 3f4 */ SurfaceRebounderFn *mCurrentFuncEntry;
    /* 3f8 */ Vector mTrailPositions[8];
    /* 478 */ s32 mHomeY;
    /* 47c */ u8 pad_47c[0xc];
    /* 488 */ u16 mTrailIsActive[8];
    /* 498 */ u8 pad_498[0x10];
    /* 4a8 */ u16 mTrailFrames[8];
    /* 4b8 */ u16 mTrailImageIndices[8];
    /* 4c8 */ u16 mIsHidden;
    /* 4ca */ u16 mHiddenTimer;
    /* 4cc */ u16 mTrailAddTimer;
    /* 4ce */ u16 mVelocityHoldTimer;
    /* 4d0 */ u16 mImageSequenceIndex;
    /* 4d2 */ u16 mImageIndex;
    /* 4d4 */ u8 pad_4d4[2];
    /* 4d6 */ u16 mOamFlags;
    /* 4d8 */ s8 mCurrentFuncStep;
    /* 4d9 */ u8 pad_4d9[3];
};
