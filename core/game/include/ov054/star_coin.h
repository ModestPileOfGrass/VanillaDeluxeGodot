#pragma once

#include "types.h"
#include "ov010/model_object.h"

struct ProcessKindRecord;

struct ColliderParams;

extern const u8 gStarCoinBitByIndex[4];

extern const ColliderParams gStarCoinColliderParams;

extern const ColliderParams gStarCoinRaisedColliderParams;

extern ProcessKindRecord gStarCoinRecord;

BOOL LoadStarCoinFiles(void);

class Process;

class StarCoin;

typedef BOOL (StarCoin::*StarCoinFn)();

struct OutsideViewBounds {
    /* 00 */ s32 mExtentOffsetX;
    /* 04 */ s32 mExtentOffsetY;
    /* 08 */ s32 mExtentSizeX;
    /* 0c */ s32 mExtentSizeY;
};

class StarCoin : public ModelObject {
public:
    StarCoin() {}
    virtual ~StarCoin() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual s32 ReactToHazard();
    virtual void ReactToEnemyContact();
    BOOL AdvanceRiseHoldAndFall();
    BOOL AdvanceSpinUntilCollected();
    BOOL IsVerticallyOutsideView(Vector *objectPos, OutsideViewBounds *bounds, s32 slotIndex);
    BOOL TryCollectOnContact();
    void Collect();
    void AdvanceCurrentFuncOrDefault();
    BOOL SetCurrentFunc(StarCoinFn *newFuncEntry);

    /* 4a0 */ TargetPath mUnk_4a0;
    /* 4cc */ StarCoinFn *mCurrentFuncEntry;
    /* 4d0 */ Vector mUnk_4d0;
    /* 4e0 */ Vector mHomePos;
    /* 4f0 */ Vector mPointValuePos;
    /* 500 */ u8 pad_500[4];
    /* 504 */ s32 mUnk_504;
    /* 508 */ s32 mIsAlreadyCollected;
    /* 50c */ s32 mCoinIndex;
    /* 510 */ s32 mDepthKind;
    /* 514 */ u16 mHoldTimer;
    /* 516 */ u16 mFlagHandle;
    /* 518 */ u16 mIsNewlyCollected;
    /* 51a */ u16 mStep;
    /* 51c */ u8 mFallsUpward;
    /* 51d */ u8 mDurationTens;
    /* 51e */ s8 mCurrentFuncStep;
    /* 51f */ u8 pad_51f[1];
};

class JumpStep;

typedef BOOL (JumpStep::*JumpStepFn)();

extern StarCoinFn gStarCoinDefaultFuncEntry;

extern StarCoinFn gRiseHoldAndFallFuncEntry;

Process *CreateStarCoin(void);
