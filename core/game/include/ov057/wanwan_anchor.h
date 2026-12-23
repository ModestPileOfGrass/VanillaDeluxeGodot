#pragma once

#include "types.h"
#include "ov000/reactive_object.h"
#include "ov057/w_pile_quad.h"

struct ProcessKindRecord;

extern ProcessKindRecord gWanwanAnchorRecord;

class WanwanAnchor;

typedef BOOL (WanwanAnchor::*WanwanAnchorFn)(s32);

class WanwanAnchor : public ReactiveObject {
public:
    virtual ~WanwanAnchor() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    BOOL AdvanceSinkToTarget(s32 argument);
    BOOL AdvanceUntilGroundPounded(s32 argument);
    void RefreshBoundsFromHeight();
    s32 ComputeGroundPoundLevel();
    void StartWanwansMovingAway();
    void RequestEndWanwans();
    void CreateWanwans(s32 count);
    void AdvanceCurrentFunc(s32 argument);
    BOOL SetCurrentFunc(WanwanAnchorFn newFunc, s32 argument);

    /* 3f4 */ Bounds mBounds;
    /* 460 */ WPileQuad mQuad;
    /* 470 */ s32 mWanwanId;
    /* 474 */ s32 mWanwanCount;
    /* 478 */ WanwanAnchorFn mCurrentFunc;
    /* 480 */ s32 mHeight;
    /* 484 */ s32 mTargetHeight;
    /* 488 */ s8 mCurrentFuncStep;
    /* 489 */ u8 mSinkCount;
    /* 48a */ u8 mReleaseKind;
    /* 48b */ u8 mIsGiantGroundPound;
};

extern const s32 gChainLinkScale;
extern const s32 gChainTrailOffsetY;
