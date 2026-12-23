#pragma once

#include "types.h"
#include "ov000/reactive_object.h"
#include "ov010/path_progress_tracker.h"
#include "main/second_startup_screen.h"
#include "main/model_render.h"

class PointLine;
struct AngleLineRecord;

struct ProcessKindRecord;

BOOL LoadDossyFiles(void);

extern ProcessKindRecord gDossyRecord;

class Process;

Process *CreateDossy(void);

class Dossy;

typedef void (Dossy::*DossyFn)();

struct DossyCreationWord {
    u32 mStartIndex : 8;
    u32 pad_08 : 12;
    u32 mSizeIndexBits : 4;
    u32 mFacingBits : 4;
    u32 mPathId : 4;
};

// DossyCreationWord.mStartIndex value that skips the start restriction test.
#define DOSSY_START_INDEX_UNRESTRICTED 0xff

// Mask that keeps DossyCreationWord.mSizeIndexBits inside the four entries of gDossyScaleBySize.
#define DOSSY_SIZE_INDEX_MASK 3

union DossyCreationView {
    u32 mWord;
    DossyCreationWord mFields;
};

// SpeedScaledPathFollower: the PathFollower whose speed update scales the target speed by the factor it is given.
class SpeedScaledPathFollower : public PathFollower {
public:
    virtual void UpdateSpeedAndVelocity(s32 *argument);
};

class Dossy : public ReactiveObject {
public:
    Dossy() {}
    virtual ~Dossy() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    void UpdatePointLinesFromAngleLines();
    void UpdateAngleLineFromNode();
    void AdvanceFollowPath();
    void AdvanceUntilRiderOn();
    void AdvanceRotateThenAddLines();
    void AdvanceUntilFlagMaskSet();

    /* 3f4 */ ModelRenderAnimationBlend mDossyNsbmdAndNsbca;
    /* 4b8 */ AngleLine mAngleLines[2];
    /* 598 */ TwoPointLine mTwoPointLines[2];
    /* 678 */ PointLine *mAllLines[4];
    /* 688 */ SpeedScaledPathFollower mPathFollower;
    /* 6b8 */ Vector mAngleLineNodePos;
    /* 6c8 */ Vector mUnk_6c8;
    /* 6d8 */ Vector mUnk_6d8;
    /* 6e8 */ Vector mPathPos;
    /* 6f8 */ Vector mBobOffset;
    /* 708 */ s32 mState;
    /* 70c */ s32 mSizeIndex;
    /* 710 */ s32 mUnk_710;
    /* 714 */ s32 mSpeedScale;
    /* 718 */ s32 mEmitterMinY;
    /* 71c */ s32 mEmitterHandle;
    /* 720 */ u16 mBobAngle;
    /* 722 */ u16 mUnk_722;
    /* 724 */ u16 mSwayAngle;
    /* 726 */ u16 mSpeedScaleTimer;
    /* 728 */ u8 mAnimationState;
    /* 729 */ u8 mUnk_729;
    /* 72a */ u8 mAnimationRequestBits;
    /* 72b */ u8 mUnk_72b;
};

extern DossyFn gDossyStateAdvanceFuncs[];
extern s16 gDossyAngleYByFacing[2];
extern s32 gDossyEmitterKindBySize[4];
extern s32 gDossyScaleBySize[4];
extern AngleLineRecord gDossyAngleLineByFacing[2];
