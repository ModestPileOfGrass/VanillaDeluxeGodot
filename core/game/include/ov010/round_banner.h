#pragma once

#include "types.h"
#include "ov010/slot_zoom.h"
#include "main/slot_players.h"
#include "main/smoothed_value.h"

struct OamSourceEntry;

struct ProcessKindRecord;

extern ProcessKindRecord gRoundBannerRecord;
extern u8 gRoundBannerDrawArgumentsByVariant1[12];
extern u8 gRoundBannerDrawArgumentsByVariant0[12];

class Process;

extern s32 gOvershootScales[];
extern s32 gPulseScales[];

u32 ComputeCreateArgument(u32 state, u32 variantFlag, u32 highFlag);

Process *CreateRoundBanner(void);

class RoundBanner : public ExecuteGatedObject {
public:
    virtual ~RoundBanner() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    BOOL AdvanceScaleTable(s32 *table, u8 *drawArguments);
    void AdvanceHoldThenDrop();
    void AdvanceHoldThenSlide();
    void InitDropInWithHold();
    void InitSlideInWithHold();
    void AdvanceScaleInThenCompare();
    void DrawAtCenterX();
    void InitRecordAndY();
    void AdvanceScaleOrRequestEnd();
    void DrawAtScreenCenter();
    void InitScaleIn();
    void AdvanceDropInAndOut();
    void DrawWithStretch();
    void InitDropIn();
    void AdvanceSlideInAndOut();
    void DrawAtPosition();
    void InitSlideIn();
    void DrawSlotValues();
    void AdvanceStart();
    void NopDraw();
    void InitStart();
    static RoundBannerFn InitScaleInOnCreate();
    static RoundBannerFn InitSlideInOnCreate();

    /* 121 */ u8 pad_121[3];
    /* 124 */ s32 mState;
    /* 128 */ s32 mInitialState;
    /* 12c */ s32 mStep;
    /* 130 */ s32 mScaleTableIndex;
    /* 134 */ s32 mTimer;
    /* 138 */ s32 mUnk_138;
    /* 13c */ s32 mVariant;
    /* 140 */ s32 mTargetPosY;
    /* 144 */ OamSourceEntry *mOamSourceEntry;
    /* 148 */ SmoothedValue mScaleSpring;
    /* 168 */ u8 mDrawArgument;
    /* 169 */ u8 mValuesVisible;
};
