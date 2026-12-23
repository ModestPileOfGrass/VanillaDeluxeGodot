#pragma once

#include "types.h"
#include "ov000/reactive_object.h"
#include "main/model_render.h"

struct ProcessKindRecord;

class Process;

BOOL LoadITestKuiNsbmd(void);

BOOL IsSoundStartedFlagClear(void);

void SetSoundStartedFlag(void);
void ClearSoundStartedFlag(void);

Process *CreateITestKui(void);

Process *CreateITestKuiKind222(void);

Process *CreateITestKuiKind221(void);

Process *CreateITestKuiKind220(void);

Process *CreateITestKuiKind219(void);

Process *CreateITestKuiKind218(void);

Process *CreateITestKuiKind217(void);

Process *CreateITestKuiKind216(void);

extern ProcessKindRecord gKindRecord216;
extern ProcessKindRecord gKindRecord217;
extern ProcessKindRecord gKindRecord218;
extern ProcessKindRecord gKindRecord219;
extern ProcessKindRecord gKindRecord220;
extern ProcessKindRecord gKindRecord221;
extern ProcessKindRecord gKindRecord222;
extern ProcessKindRecord gKindRecord223;

class Collider;

class ITestKui;

typedef s32 (ITestKui::*ITestKuiFn)(s32);

s32 GetTotalMemberCount(void);

BOOL AdvanceGroups(s32 funcArgument);

class ITestKuiGroup {
public:
    ITestKuiGroup();
    ~ITestKuiGroup();
    BOOL RemoveMember(ITestKui *member);
    BOOL AddMember(ITestKui *member);
    void StartIfAnyMemberInView();
    void AdvanceMembers();

    /* 00 */ u8 mIsStarted;
    /* 01 */ u8 mMemberCount;
    /* 02 */ u8 pad_02[2];
    /* 04 */ s32 mStartStamp;
    /* 08 */ ITestKui *mMembers[12];
};

class ITestKui : public ReactiveObject {
public:
    ITestKui() {}
    virtual ~ITestKui() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual BOOL TryClaimContactFromPlayer(Collider *ownCollider, Collider *otherCollider);
    void InitCycleFrames();
    void InitColliders();
    void InitCurves();
    s32 ComputeCycleStage(s32 *outFrame, u8 *outHoldStart, u32 cycleFrame);
    void StartShakeAndSoundOncePerUpdate();
    s32 ComputeLinearDecrease2(s32 frame);
    s32 LookupShortEaseReversed(s32 frame);
    s32 ComputeLinearDecrease(s32 frame);
    s32 LookupLongEase(s32 frame);
    s32 LookupShortEase(s32 frame);
    s32 LookupMediumEase(s32 frame);
    void AdvanceMotion();
    BOOL IsInsideNearestSlotView();

    /* 3f4 */ s8 mKind;
    /* 3f5 */ u8 pad_3f5[3];
    /* 3f8 */ ModelRender mITestKuiNsbmd;
    /* 488 */ Collider mFirstCollider;
    /* 538 */ Collider mSecondCollider;
    /* 5e8 */ u8 pad_5e8[0xa];
    /* 5f2 */ s8 mAtOrBelowLimit;
    /* 5f3 */ u8 mGroupIndex;
    /* 5f4 */ s32 mHomeCoord;
    /* 5f8 */ ITestKuiFn mRisingCurveFunc;
    /* 600 */ ITestKuiFn mFallingCurveFunc;
    /* 608 */ u32 mCycleOffset;
    /* 60c */ u32 mCycleFrameIndex;
    /* 610 */ s32 mFallingFrameCount;
    /* 614 */ s32 mDelayFrameCount;
    /* 618 */ s32 mRisingFrameCount;
    /* 61c */ s32 mHoldFrameCount;
};

struct ITestKuiCurve {
    /* 00 */ s32 mFrameCount;
    /* 04 */ ITestKuiFn mCurveFunc;
};

extern ITestKuiGroup gGroups[3];
extern u8 gIsSoundStarted;
extern s32 gLastUpdateStamp;
extern const ColliderParams gITestKuiCase0SecondColliderParams;
extern const ColliderParams gITestKuiCase1FirstColliderParams;
extern const ColliderParams gITestKuiCase1SecondColliderParams;
extern const ColliderParams gITestKuiCase2FirstColliderParams;
extern const ColliderParams gITestKuiCase2SecondColliderParams;
extern const ColliderParams gITestKuiCase0FirstColliderParams;
extern const ColliderParams gITestKuiCase3FirstColliderParams;
extern const ColliderParams gITestKuiCase3SecondColliderParams;
extern const s16 gShortEaseTable[28];
extern const s16 gMediumEaseTable[48];
extern const s16 gLongEaseTable[112];
