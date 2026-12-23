#pragma once

#include "types.h"
#include "ov000/reactive_object.h"
#include "ov059/wave_quad_drawer.h"

struct ProcessKindRecord;

extern ProcessKindRecord gBellowsCorkParentRecord;

class ObjCork;

class ObjBellows;

class BellowsCorkParent;

typedef BOOL (BellowsCorkParent::*BellowsCorkParentFn)(s32);

class BellowsCorkParent : public ReactiveObject {
public:
    BellowsCorkParent() {}
    virtual ~BellowsCorkParent() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual s32 TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    BOOL AdvanceUntilPlayerClaimed(s32 funcArgument);
    BOOL AdvanceLaunchCorkThenReduceHeight(s32 funcArgument);
    BOOL AdvanceGrowHeight(s32 funcArgument);
    BOOL AdvanceUntilBellowsContact(s32 funcArgument);
    BOOL TryClaimAttachedPlayer();
    void AdvanceCurrentFunc(s32 funcArgument);
    BOOL SetCurrentFunc(BellowsCorkParentFn newFunc, s32 funcArgument);

// mDrawer: draws with the I_dokan texture (dokan is Japanese for a pipe).
    /* 3f4 */ WaveQuadDrawer mDrawer;
    /* 42c */ Bounds mBounds;
    /* 498 */ BellowsCorkParentFn mCurrentFunc;
    /* 4a0 */ ObjCork *mCork;
    /* 4a4 */ ObjBellows *mBellows;
    /* 4a8 */ SlotPlayer *mLine;
    /* 4ac */ s32 mHeightPerCall;
    /* 4b0 */ s32 mHeight;
    /* 4b4 */ s8 mCurrentFuncStep;
    /* 4b5 */ u8 mTimer;
    /* 4b6 */ u8 mUnk_4b6;
    /* 4b7 */ u8 mEntryId;
    /* 4b8 */ u8 mItemHandle;
    /* 4b9 */ u8 pad_4b9[3];
};
