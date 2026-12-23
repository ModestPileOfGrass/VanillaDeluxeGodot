#pragma once

#include "types.h"
#include "ov010/hanging_strip.h"
#include "ov010/model_object.h"

class ContentObject;

struct BoundsRecord;

struct ProcessKindRecord;

class Process;

BOOL LoadBulgeCurveBlockFiles(void);

Process *CreateBulgeCurveBlock(void);

extern ProcessKindRecord gCurveRecord;

class BulgeCurveBlock;

typedef BOOL (BulgeCurveBlock::*BulgeCurveBlockFn)();

class BulgeCurveBlock : public ModelObject {
public:
    BulgeCurveBlock() {}
    virtual ~BulgeCurveBlock() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    BOOL AdvanceEndWhenCurveFinished();
    BOOL AdvanceStartCurveWhenFlagged();
    BOOL AdvanceResolveStrikeAndBreak();
    BOOL ResolveStrikeAndBreak();
    void KnockBackContactSlots();
    void KnockBackSlot(s32 slot);
    void UpdateContentOffsetAndPos();
    void CreateContent();
    void AdvanceCurrentFuncOrDefault();
    BOOL SetCurrentFunc(BulgeCurveBlockFn *newFuncEntry);

    /* 4a0 */ BulgeCurveStrip mCurve;
    /* 58c */ ModelRender mIHatenaBlockNsbmd;
    /* 61c */ Bounds mBounds;
    /* 688 */ Vector mBoundsScale;
    /* 698 */ Vector mCurveStartPos;
    /* 6a8 */ PlaneVector mTilePos;
    /* 6b4 */ BulgeCurveBlockFn *mCurrentFuncEntry;
    /* 6b8 */ ContentObject *mContentObject;
    /* 6bc */ s32 mContentObjectId;
    /* 6c0 */ s32 mContentOffsetY;
    /* 6c4 */ s32 mFirstCurveExtent;
    /* 6c8 */ s32 mSecondCurveExtent;
    /* 6cc */ s32 mUnk_6cc;
    /* 6d0 */ s32 mUnk_6d0;
    /* 6d4 */ u8 pad_6d4[4];
    /* 6d8 */ s32 mUnk_6d8;
    /* 6dc */ s32 mContentKind;
    /* 6e0 */ u16 mUnk_6e0;
    /* 6e2 */ u16 mUnk_6e2;
    /* 6e4 */ u16 mUnk_6e4;
    /* 6e6 */ u16 mUnk_6e6;
    /* 6e8 */ u16 mIsUsed;
    /* 6ea */ u16 mContentDirection;
    /* 6ec */ u16 mIsHidden;
    /* 6ee */ u8 pad_6ee[2];
    /* 6f0 */ s8 mContactSlots[2];
    /* 6f2 */ s8 mVerticalContactSlots[2];
    /* 6f4 */ s8 mStrikerSlot;
    /* 6f5 */ s8 mBreakSlots[2];
    /* 6f7 */ s8 mBreakCodes[2];
    /* 6f9 */ u8 mIsBreakPending;
    /* 6fa */ u8 mIsVerticalContact;
    /* 6fb */ u8 mStrikeKind;
    /* 6fc */ u8 mSideContactCode;
    /* 6fd */ s8 mCurrentFuncStep;
    /* 6fe */ u8 pad_6fe[2];
    static void RecordContactAndScoreChain(BulgeCurveBlock *self, ColliderObject *contactObject);
    static void RecordVerticalStrikeAndBreak(BulgeCurveBlock *self, ColliderObject *contactObject);
    static void RecordSideAndBreakOnGiant(BulgeCurveBlock *self, ColliderObject *contactObject);
};

extern BulgeCurveBlockFn gCurveBrokenFuncEntry;
extern BulgeCurveBlockFn gCurveDefaultFuncEntry;
extern BulgeCurveBlockFn gCurveInitialFuncEntry;
extern const u16 gCurveBreakValues[2];
extern BoundsRecord gCurveBoundsRecord;
