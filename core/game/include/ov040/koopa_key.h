#pragma once

#include "types.h"
#include "ov010/model_object.h"

struct ProcessKindRecord;

// Values of mCarriedState in AdvanceCarriedState. The steps that count mStepTimer down (CLEAR_TILE_COLUMN,
// SET_END_FLAG, ADVANCE_PEACH, SET_FLAG_COUNT_DOWN, SET_END_FLAG_THEN_DONE, SET_PLACEMENT, ZOOM,
// SET_FLAG_BEFORE_ZOOM) name what they do when it reaches 0.
#define KOOPA_KEY_CARRIED_BRANCH_ON_END_FLAG 0
#define KOOPA_KEY_CARRIED_CLEAR_TILE_COLUMN 2
#define KOOPA_KEY_CARRIED_SET_END_FLAG 3
#define KOOPA_KEY_CARRIED_UNTIL_VIEW_NEAR_TARGET 4
#define KOOPA_KEY_CARRIED_UNTIL_VIEW_CLOSER 5
#define KOOPA_KEY_CARRIED_STORE_SCROLL_LIMITS 6
#define KOOPA_KEY_CARRIED_UNTIL_END_FLAG_SET 7
#define KOOPA_KEY_CARRIED_ADVANCE_PEACH 10
#define KOOPA_KEY_CARRIED_SET_FLAG_COUNT_DOWN 11
#define KOOPA_KEY_CARRIED_SET_END_FLAG_THEN_DONE 12
#define KOOPA_KEY_CARRIED_DONE 20
#define KOOPA_KEY_CARRIED_UNTIL_END_FLAG_CLEARED 30
#define KOOPA_KEY_CARRIED_SET_PLACEMENT 31
#define KOOPA_KEY_CARRIED_ZOOM 40
#define KOOPA_KEY_CARRIED_SET_FLAG_BEFORE_ZOOM 41

class KoopaKey;

typedef BOOL (KoopaKey::*KoopaKeyFn)();

class KoopaKey : public ModelObject {
public:
    KoopaKey() {}
    virtual ~KoopaKey() {}
    virtual s32 TryInitOnCreate();
    virtual s32 DrawObject();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual void StartBeingThrown();
    virtual void StopBeingThrown();
    virtual s32 ReactToHazard();
    void UpdateCarriedPlacement();
    BOOL AdvanceFirstStepOnly();
    BOOL AdvanceCarriedState();
    BOOL AdvanceBreakTilesDownUntilCount(u32 countLimit);
    BOOL AdvancePathToMarkerThenDrop();
    void CreateTrackedEmitter();
    void CreateTrackedEmitterPair();
    BOOL EnterCarriedStateOnContact();
    void AdvanceCurrentFuncOrDefault();
    BOOL SetCurrentFunc(KoopaKeyFn *newFuncEntry);

    /* 4a0 */ KoopaKeyFn *mCurrentFuncEntry;
    /* 4a4 */ s32 mParamObjectId;
    /* 4a8 */ Vector mUnk_4a8;
    /* 4b8 */ Vector mBreakPos;
    /* 4c8 */ Vector mPathTargetPos;
    /* 4d8 */ TargetPath mPath;
    /* 504 */ s32 mStepTimer;
    /* 508 */ u8 pad_508[4];
    /* 50c */ s32 mScrollTargetX;
    /* 510 */ u32 mParamObjectParam;
    /* 514 */ s32 mUnk_514;
    /* 518 */ s32 mParamIndex;
    /* 51c */ s32 mUnk_51c;
    /* 520 */ u32 mPairEmitterFirst;
    /* 524 */ u32 mPairEmitterSecond;
    /* 528 */ u32 mSingleEmitter;
    /* 52c */ u8 pad_52c[4];
    /* 530 */ u16 mCarriedState;
    /* 532 */ u16 mBreakCount;
    /* 534 */ u8 pad_534;
    /* 535 */ s8 mCurrentFuncStep;
    /* 536 */ u8 mVisible;
    /* 537 */ u8 pad_537;
};

extern KoopaKeyFn gKoopaKeyDefaultFuncEntry;
extern KoopaKeyFn gKoopaKeyCarriedFuncEntry;
extern KoopaKeyFn gKoopaKeyFirstStepFuncEntry;

extern const TileBoundsRecord gKoopaKeySideBounds;
extern const TileBoundsRecord gKoopaKeyTopBounds;
extern const ColliderParams gKoopaKeyColliderParams;

extern const s32 gNoMarkerPositionsByIndex[8][3];

BOOL LoadKoopaKeyNsbmd(void);
Process *CreateKoopaKey(void);

extern ProcessKindRecord gKoopaKeyRecord;
