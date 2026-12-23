#pragma once

#include "types.h"
#include "ov010/hanging_strip.h"
#include "ov010/model_object.h"

class ContentObject;

struct BoundsRecord;

struct ProcessKindRecord;

class Process;

BOOL LoadHangingStripBlockFiles(void);

Process *CreateHangingStripBlock(void);

extern ProcessKindRecord gStripRecord;

class HangingStripBlock;

typedef BOOL (HangingStripBlock::*HangingStripBlockFn)();

class HangingStripBlock : public ModelObject {
public:
    HangingStripBlock() {}
    virtual ~HangingStripBlock() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    void UpdateStripScaleThenEnd();
    void UpdateStripScaleState();
    BOOL AdvanceBroken();
    BOOL AdvanceStripOffsetThenDefault();
    BOOL AdvanceResolveStrikeBreakAndSide();
    BOOL ResolveStrikeBreakAndSide();
    void KnockBackContactSlots();
    void KnockBackSlot(s32 slot);
    void UpdateContentOffsetAndPos();
    void CreateContentAndSetPointValue();
    BOOL AdvanceCurrentFuncOrDefault();
    BOOL SetCurrentFunc(HangingStripBlockFn *newFuncEntry);

    /* 4a0 */ HangingStrip mStrip;
    /* 92c */ ModelRender mIHatenaBlockNsbmd;
    /* 9bc */ HangingStripBlockFn *mCurrentFuncEntry;
    /* 9c0 */ s32 mContentObjectId;
    /* 9c4 */ Bounds mBounds;
    /* a30 */ ContentObject *mContentObject;
    /* a34 */ Vector mBoundsScale;
    /* a44 */ PlaneVector mTilePos;
    /* a50 */ PlaneVector mStartPos;
    /* a5c */ s32 mUnk_a5c;
    /* a60 */ s32 mContentOffsetY;
    /* a64 */ u8 pad_a64[4];
    /* a68 */ s32 mUnk_a68;
    /* a6c */ s32 mContentKind;
    /* a70 */ s32 mUnk_a70;
    /* a74 */ s32 mStripScale;
    /* a78 */ s32 mStripScaleTarget;
    /* a7c */ u16 mUnk_a7c;
    /* a7e */ u16 mSideKind;
    /* a80 */ u16 mUnk_a80;
    /* a82 */ u16 mStripOffsetTimer;
    /* a84 */ u16 mIsUsed;
    /* a86 */ u16 mContentDirection;
    /* a88 */ u16 mIsShrinkPending;
    /* a8a */ u16 mIsStretched;
    /* a8c */ u16 mIsHidden;
    /* a8e */ s8 mContactSlots[2];
    /* a90 */ s8 mVerticalContactSlots[2];
    /* a92 */ s8 mSideContactSlots[2];
    /* a94 */ s8 mBreakSlots[2];
    /* a96 */ s8 mBreakCodes[2];
    /* a98 */ u8 mIsBreakPending;
    /* a99 */ s8 mStrikerSlot;
    /* a9a */ s8 mCurrentFuncStep;
    /* a9b */ u8 mStrikeKind;
    /* a9c */ u8 mIsVerticalContact;
    /* a9d */ u8 mSideContactCode;
    /* a9e */ u8 mUnk_a9e;
    /* a9f */ u8 pad_a9f[1];
    static void RecordContactAndScoreChain(HangingStripBlock *self, ColliderObject *contactObject);
    static void RecordVerticalStrikeAndBreak(HangingStripBlock *self, ColliderObject *contactObject);
    static void RecordSideAndBreakOnGiant(HangingStripBlock *self, ColliderObject *contactObject);
};

extern HangingStripBlockFn gStripStruckFuncEntry;
extern HangingStripBlockFn gStripBrokenFuncEntry;
extern HangingStripBlockFn gStripDefaultFuncEntry;
extern const u16 gStripBreakValues[2];
extern const u8 gStripTimerValues[4];
extern const s32 gStripSideOffsets[2];
extern BoundsRecord gStripBoundsRecord;
