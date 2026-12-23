#pragma once

#include "types.h"
#include "ov000/reactive_object.h"
#include "main/model_render.h"

struct TileBoundsRecord;

struct ProcessKindRecord;

extern ProcessKindRecord gBigIronBallRecord;

class BigIronBall;

typedef BOOL (BigIronBall::*BigIronBallFn)();

class BigIronBall : public ReactiveObject {
public:
    virtual ~BigIronBall() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual s32 ReactToHazard();
    BOOL AdvanceMoveAlongSlope();
    void RefreshSpeedFromSlope();
    void AdvanceCurrentFunc();
    BOOL SetCurrentFunc(BigIronBallFn newFunc);

    /* 3f4 */ ModelRender mBigIronBallNsbmd;
    /* 484 */ BigIronBallFn mCurrentFunc;
    /* 48c */ s32 mColliderX;
    /* 490 */ s32 mColliderY;
    /* 494 */ s32 mColliderExtentX;
    /* 498 */ s32 mColliderExtentY;
    /* 49c */ u32 mEmitter131Handle;
    /* 4a0 */ s32 mPrevBits;
    /* 4a4 */ s8 mIsDecayingVelocity;
    /* 4a5 */ s8 mCurrentFuncStep;
    /* 4a6 */ u8 pad_4a6[2];
};

extern const s32 gBigIronBallSpeedPerCallTable[5];
extern const s16 gBigIronBallVelocityXByRow[4][2];
extern const TileBoundsRecord gBigIronBallUndersideBounds;
extern const TileBoundsRecord gBigIronBallTopBounds;
extern const TileBoundsRecord gBigIronBallSideBounds;
extern const ColliderParams gBigIronBallColliderParams;

BOOL ResolveBigIronBallContact(Collider *selfCollider, Collider *otherCollider);
