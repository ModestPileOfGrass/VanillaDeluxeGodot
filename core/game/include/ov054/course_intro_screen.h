#pragma once

#include "types.h"
#include "ov054/common.h"
#include "ov010/model_object.h"
#include "main/second_startup_screen.h"

struct OamSourceEntry;
class Process;

struct ProcessKind;
struct ProcessKindRecord;

class CourseIntroScreen : public ScreenTransitionProcess {
public:
    CourseIntroScreen();
    virtual ~CourseIntroScreen();
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    void LoadCourseFiles();

    /* 64 */ u64 mStartTick;
    /* 6c */ void *mLayoutFileCopy;
};

class ObjE3Ring;
typedef BOOL (ObjE3Ring::*ObjE3RingFn)(s32);

class ObjE3Ring : public ReactiveObject {
public:
    virtual ~ObjE3Ring() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    void RefreshPlayerOffset(s32 slot);
    BOOL IsPlayerInside(s32 slot);
    BOOL AdvanceShrinkAndRemove(s32 funcArgument);
    void ApproachTargetValuePerCall(s16 *valuePtr, s16 target, s32 amount);
    BOOL AdvanceUntilPlayerInside(s32 funcArgument);
    BOOL AdvanceAngleThenCurrentFunc(s32 funcArgument);
    BOOL SetCurrentFunc(ObjE3RingFn newFunc, s32 funcArgument);

    /* 3f4 */ ModelRender mObjE3RingNsbmd;
    /* 484 */ AnimationHolderPadded mTexturePatternAnimation;
    /* 4a4 */ ObjE3RingFn mCurrentFunc;
    /* 4ac */ ObjE3RingFn mPrevFunc;
    /* 4b4 */ PlaneVector mPlayerOffsets[2];
    /* 4cc */ PlaneVector mPrevPlayerOffsets[2];
    /* 4e4 */ u8 pad_4e4[4];
    /* 4e8 */ s16 mSpinAnglePerCall;
    /* 4ea */ s8 mSpeedHoldTimer;
    /* 4eb */ s8 mCurrentFuncStep;
};

class RedCoin;
typedef BOOL (RedCoin::*RedCoinFn)();

class RedCoin : public ModelObject {
public:
    RedCoin() {}
    virtual ~RedCoin() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual BOOL AdvanceNormalState();
    BOOL AdvanceJumpAndPulse();
    BOOL AdvanceCollectUntilFlagClear();
    BOOL AdvanceUntilFlagSet();
    void CreateContentByPower();
    BOOL TryCollectOnContact();
    void AdvanceCurrentFuncOrDefault();
    BOOL SetCurrentFunc(RedCoinFn *newFuncEntry);

    /* 4a0 */ RedCoinFn *mCurrentFuncEntry;
    /* 4a4 */ Bounds mBounds;
    /* 510 */ PlaneVector mDrawScale;
    /* 51c */ u32 mCounterIndex;
    /* 520 */ u32 mParameter;
    /* 524 */ u16 mStep;
    /* 526 */ u16 mTimer;
    /* 528 */ u16 mIsEnabled;
    /* 52a */ u16 mCollectedCount;
    /* 52c */ u16 mSequenceTimer;
    /* 52e */ u16 mSequenceIndex;
    /* 530 */ u16 mImageIndex;
    /* 532 */ u8 mIsShrinking;
    /* 533 */ u8 mPulseCount;
    /* 534 */ s8 mCurrentFuncStep;
    /* 535 */ u8 pad_535[3];
};

extern OamSourceEntry *gDigitEntries[];
extern OamSourceEntry *gCourseIntroEntriesByNodeKind[];
#define gCourseIntroEntriesByWorld (gCourseIntroEntriesByNodeKind + 1)  // PORT: was a symbol inside that table
extern BoundsRecord gRedCoinBoundsRecord;
extern u16 gCourseIntroSubBgPalette[];
extern u16 gCourseIntroMainBgPalette[];
extern RedCoinFn gRedCoinUntilFlagSetFuncEntry;
extern RedCoinFn gRedCoinJumpAndPulseFuncEntry;
extern RedCoinFn gRedCoinDefaultFuncEntry;

BOOL LoadObjE3RingFiles(void);
Process *CreateObjE3Ring(void);
void RunCourseLoadThread(CourseIntroScreen *courseIntroScreen);
Process *CreateCourseIntroScreen(void);

void ReleaseOverlaysAndSlotFilesBothSets(void);
Process *CreateRedCoin(void);
void SetupCourseEntries(u32 packedValue);

extern const u16 gRedCoinImageSequence[4];
extern const u32 gRedCoinContentKinds[3];

extern ProcessKind gCourseIntroScreenKind;
extern ProcessKindRecord gObjE3RingRecord;
extern ProcessKindRecord gRedCoinRecord;
