#pragma once

#include "types.h"
#include "ov000/reactive_object.h"
#include "main/model_render.h"

struct TileBoundsRecord;

struct ProcessKindRecord;

class Process;

BOOL LoadIronBallNsbmd(void);

Process *CreateIronBall(void);

BOOL LoadBigIronBallNsbmd(void);

Process *CreateBigIronBall(void);

extern ProcessKindRecord gIronBallRecord;

class IronBall;

typedef BOOL (IronBall::*IronBallFn)();

class IronBall : public ReactiveObject {
public:
    virtual ~IronBall() {}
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
    BOOL SetCurrentFunc(IronBallFn newFunc);

    /* 3f4 */ ModelRender mIronBallNsbmd;
    /* 484 */ IronBallFn mCurrentFunc;
    /* 48c */ s32 mColliderX;
    /* 490 */ s32 mColliderY;
    /* 494 */ s32 mColliderExtentX;
    /* 498 */ s32 mColliderExtentY;
    /* 49c */ s32 mPrevBits;
    /* 4a0 */ u32 mEmitter201Handle;
    /* 4a4 */ s8 mIsDecayingVelocity;
    /* 4a5 */ s8 mCurrentFuncStep;
    /* 4a6 */ u16 mDrawOffsetY;
    /* 4a8 */ u8 mGroupId;
    /* 4a9 */ u8 mStartRequested;
    /* 4aa */ u8 pad_4aa[2];
};

extern const s32 gIronBallSpeedPerCallTable[5];
extern const s16 gVelocityXByIndexAndSide[4][2];
extern const TileBoundsRecord gIronBallUndersideBounds;
extern const TileBoundsRecord gIronBallTopBounds;
extern const TileBoundsRecord gIronBallSideBounds;
extern const ColliderParams gIronBallColliderParams;

BOOL ResolveIronBallContact(Collider *selfCollider, Collider *otherCollider);
