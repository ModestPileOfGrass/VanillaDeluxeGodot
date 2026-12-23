#pragma once

#include "types.h"
#include "ov010/tile_follower.h"
#include "main/line_rider.h"
#include "ov097/height_bump_surface.h"

struct ProcessKindRecord;

struct NNSG3dRS;

class Process;

BOOL LoadWNegiNsbmdAndWBouNsbtx(void);

Process *CreatePendulumPlatform(void);

void WriteWNegiNodeRotation(NNSG3dRS *sbcContext);

extern ProcessKindRecord gPendulumPlatformRecord;

class PendulumPlatform;

typedef BOOL (PendulumPlatform::*PendulumPlatformFn)(s32);

extern const s16 gPendulumPlatformNodeAnglePerCall[2];
extern const s32 gPendulumPlatformFollowerSpeed[2];

class PendulumPlatform : public ReactiveObject {
public:
    virtual ~PendulumPlatform() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    void UpdateAmplitude(s32 inputValue, s32 otherInputCount);
    void UpdateAngleFromPhase();
    s32 ComputeRiderInputs(s32 *direction, s32 *directionInputCount, s32 *otherInputCount);
    void AdvanceCurrentFunc(s32 funcArgument);
    BOOL SetCurrentFunc(PendulumPlatformFn newFunc, s32 funcArgument);
    void SetRenderObjectCallback(NNSG3dSbcCallBackFunc sbcCallback);
    void SetRenderObjectUser(void *userPtr);
    BOOL AdvanceRiderDriven(s32 funcArgument);

    /* 3f4 */ ModelRender mWNegiNsbmd;
// mWBouDrawer: locates the texture file W_bou.nsbtx, which LoadWBouNsbtx requests.
    /* 484 */ WBouDrawer mWBouDrawer;
    /* 4a8 */ StraightLine mLine;
    /* 504 */ TileFollower mTileFollower;
    /* 578 */ Rotation mNodeRotation;
    /* 584 */ PendulumPlatformFn mCurrentFunc;
    /* 58c */ s32 mUnk_58c;
    /* 590 */ s16 mPhase;
    /* 592 */ s16 mPhasePerCall;
    /* 594 */ s16 mUnk_594;
    /* 596 */ s16 mAmplitude;
    /* 598 */ s16 mPushGain;
    /* 59a */ s16 mOpposedPushGain;
    /* 59c */ s16 mDecayGain;
    /* 59e */ s16 mNodeAnglePerCall;
    /* 5a0 */ s8 mCurrentFuncStep;
    /* 5a1 */ u8 mRiderCount;
    /* 5a2 */ u8 mUseTileFollower;
    /* 5a3 */ u8 mTimer;
};
