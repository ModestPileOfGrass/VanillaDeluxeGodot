#pragma once

#include "types.h"
#include "ov000/reactive_object.h"
#include "main/second_startup_screen.h"
#include "main/model_render.h"

class SlotPlayer;
struct BoundsRecord;

struct ProcessKindRecord;

class Process;

BOOL LoadWCannonFiles(void);

Process *CreateWCannon(void);

extern ProcessKindRecord gWCannonRecord;

struct WCannonCreationBits {
    u32 mUnk_00 : 4;
    u32 mUnk_04 : 24;
    u32 mUnk_28 : 4;
};

union WCannonCreationView {
    u32 mWord;
    WCannonCreationBits mFields;
};

class WCannon;

typedef BOOL (WCannon::*WCannonFn)();

class WCannon : public ReactiveObject {
public:
    static WCannonFn AdvanceNodeTranslateStateFunc();
    static WCannonFn HandlerFor(s32 use);
    WCannon() {}
    virtual ~WCannon() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual void AdvanceVisualsAfterMove();
    void SetupLinesAndAddToList();
    void SetRenderObjectCallback(NNSG3dSbcCallBackFunc renderCallback);
    BOOL AdvanceAfterLaunchState();
    BOOL AdvanceLaunchPlayerState();
    BOOL AdvanceNodeAngleToLimitState();
    BOOL AdvanceRotateNodesState();
    BOOL AdvanceNodeTranslateState();
    BOOL AdvanceUntilPlayerCarried();
    void AdvanceCurrentFuncOrDefault();
    BOOL SetCurrentFunc(WCannonFn *newFuncEntry);
    void SetRenderObjectUser(WCannon *cannon);

    /* 3f4 */ AnimationHolder mWCannonNsbtp;
    /* 420 */ Bounds mBounds;
    /* 48c */ ModelRenderAnimation mWCannonNsbmdAndNsbca;
    /* 534 */ Vector mCarryPos;
    /* 544 */ Vector mLaunchNodePos;
    /* 554 */ Vector mBoundsScale;
    /* 564 */ TwoPointLine mMiddleLine;
    /* 5d4 */ TwoPointLine mLeftLine;
    /* 644 */ TwoPointLine mRightLine;
    /* 6b4 */ WCannonFn *mCurrentFuncEntry;
    /* 6b8 */ Vec3 mNodeTranslation;
    /* 6c4 */ u8 pad_6c4[4];
    /* 6c8 */ s32 mUnk_6c8;
    /* 6cc */ u8 pad_6cc[0x6d8 - 0x6cc];
    /* 6d8 */ s32 mIsPlayerCarried;
    /* 6dc */ u32 mRotatedAngle;
    /* 6e0 */ s16 mNodeAngleX;
    /* 6e2 */ s16 mFinalNodeAngleX;
    /* 6e4 */ s16 mNodeAngleZ;
    /* 6e6 */ u8 pad_6e6[2];
    /* 6e8 */ u16 mClaimStep;
    /* 6ea */ u16 mTimer;
    /* 6ec */ u16 mTexturePatternIndex;
    /* 6ee */ u16 mIsTiltEndSoundStarted;
    /* 6f0 */ u8 pad_6f0[2];
    /* 6f2 */ u8 mHasNearbyPlayer;
    /* 6f3 */ u8 mCarriedSlot;
    /* 6f4 */ u8 mNearbySlot;
    /* 6f5 */ s8 mCurrentFuncStep;
    /* 6f6 */ u8 pad_6f6[2];
};

extern BoundsRecord gWCannonBoundsRecord;
extern const s16 gWCannonFinalNodeAngleXTable[2];
extern const ColliderParams gWCannonColliderParams;
extern WCannonFn gWCannonNodeAngleToLimitFuncEntry;
extern WCannonFn gWCannonDefaultFuncEntry;
extern WCannonFn gWCannonLaunchPlayerFuncEntry;
extern WCannonFn gWCannonNodeTranslateFuncEntry;
extern WCannonFn gWCannonAfterLaunchFuncEntry;
extern WCannonFn gWCannonRotateNodesFuncEntry;

void WriteNodeTransform(NNSG3dRS *renderState);
void RecordWCannonNearbyPlayer(WCannon *cannon, SlotPlayer *player);
