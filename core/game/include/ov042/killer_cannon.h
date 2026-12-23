#pragma once

#include "types.h"
#include "main/model_render.h"
#include "ov000/reactive_object.h"

struct ProcessKindRecord;

extern ProcessKindRecord gKillerCannonRecord;

extern ProcessKindRecord gMagnumBatteryRecord;

class SlotPlayer;

class KillerCannon;

typedef BOOL (KillerCannon::*KillerCannonFn)();

// KillerCannon: houdai is Japanese for a gun battery or gun emplacement.
class KillerCannon : public ReactiveObject {
public:
    KillerCannon();
    virtual ~KillerCannon();
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceDefeatedFlightState();
    BOOL AdvanceCreateOrBreakApart();
    BOOL TryCreateWhenTimerEnds();
    void AdvancePulseScale();
    void AdvanceCurrentFuncOrDefault();
    BOOL SetCurrentFunc(KillerCannonFn *newFuncEntry);

    /* 3f4 */ ModelRender mIKillerHoudaiNsbmd;
    /* 484 */ ModelRender mIKillerAshibaNsbmd;
    /* 514 */ ModelRender mBodyNsbmd;
    /* 5a4 */ ModelRenderAnimation mMagnumBatteryNsbmdAndNsbca;
    /* 64c */ BoundsRecord mBoundsRecord;
    /* 668 */ Bounds mBounds;
    /* 6d4 */ Vector mBoundsScale;
    /* 6e4 */ Vector mTopPartPos;
    /* 6f4 */ Vector mMiddlePartPos;
    /* 704 */ Vector mSegmentPos[16];
    /* 804 */ Vector mTopPartVelocity;
    /* 814 */ Vector mMiddlePartVelocity;
    /* 824 */ Vector mSegmentVelocity[16];
    /* 924 */ Rotation mTopPartAngle;
    /* 930 */ Rotation mMiddlePartAngle;
    /* 93c */ Rotation mSegmentAngle[16];
    /* 9fc */ KillerCannonFn *mCurrentFuncEntry;
    /* a00 */ Vector mPulseScale;
    /* a10 */ s32 mMinScale;
    /* a14 */ s32 mMaxScale;
    /* a18 */ s32 mScalePerCall;
    /* a1c */ s32 mVelocityXPerCall;
    /* a20 */ s32 mUnk_a20;
    /* a24 */ s32 mKind;
    /* a28 */ s32 mTimer;
    /* a2c */ u32 mSegmentCount;
    /* a30 */ s32 mDirectionKind;
    /* a34 */ u16 mIsAnimationRunning;
    /* a36 */ u16 mEndTimer;
    /* a38 */ u8 mIsStruck;
    /* a39 */ u8 mIsBrokenApart;
    /* a3a */ u8 mFlickerCount;
    /* a3b */ u8 mPulseState;
    /* a3c */ u8 mPulseToggle;
    /* a3d */ u8 mUnk_a3d;
    /* a3e */ u8 mIsRightOfPlayer;
    /* a3f */ s8 mStruckSlots[2];
    /* a41 */ s8 mCurrentFuncStep;
    /* a42 */ u8 pad_a42[2];
};

extern const s32 gHeapSizeByKind[2];

extern const s32 gVelocityXPerCallBySide[2];

extern const s32 gPartVelocityYTable[4];

extern const s32 gPartVelocityXPairs[8];

extern KillerCannonFn gDefeatedFlightFuncEntry;

extern KillerCannonFn gAdvanceCreateOrBreakApartFunc;

extern const s32 gCreateVerticalOffsetByKind[2];

BOOL LoadMagnumBatteryFiles(void);

BOOL LoadKillerCannonFiles(void);

void FlagStrikeUnlessBlockedOrResetTimer(KillerCannon *cannon, SlotPlayer *other);

void FlagStrikeOrResetTimerUnlessBlocked(KillerCannon *cannon, SlotPlayer *other);

Process *CreateMagnumBattery();

Process *CreateKillerCannon();
