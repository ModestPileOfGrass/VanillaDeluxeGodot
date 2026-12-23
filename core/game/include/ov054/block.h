#pragma once

#include "types.h"
#include "ov010/animated_model_object.h"

struct ColliderParams;

struct ProcessKindRecord;

struct TileBoundsRecord;

extern const u16 gBlockTileImageIndices[4];
extern const TileBoundsRecord gBlockZeroBoundsRecord;
extern const u16 gHoldTimerStartValues[10];
extern const u16 gBlockSequenceImageIndices[12];
extern ProcessKindRecord gBlockRecord;
extern ProcessKindRecord gTileBlockRecord;
extern ProcessKindRecord gBlueSwitchRecord;
extern ProcessKindRecord gBlueTileSwitchRecord;
extern ProcessKindRecord gRedSwitchRecord;
extern ProcessKindRecord gRedTileSwitchRecord;

class Process;

Process *CreateRedTileSwitch(void);

Process *CreateRedSwitch(void);

Process *CreateBlueTileSwitch(void);

Process *CreateBlueSwitch(void);

Process *CreateTileBlock(void);

Process *CreateBlock(void);

class Block;

class Collider;

typedef BOOL (Block::*BlockFn)();

class Block : public AnimatedModelObject {
public:
    static BlockFn AdvanceActivateFunc();
    Block() {}
    virtual ~Block() {}
    virtual s32 Release();
    virtual s32 TryInitOnCreate();
    virtual s32 DrawObject();
    virtual BOOL AdvanceNormalState();
    virtual s32 ReactToHazard();
    BOOL StartContactResponse();
    BOOL TryEnterStartState();
    void SetupTileForm();
    void SetupObjectForm();
    BOOL AdvanceFallUntilGrounded();
    BOOL AdvanceBumpDown();
    BOOL AdvanceBumpUp();
    BOOL FinishBump();
    void StartObjectForm(s32 heightOffset);
    BOOL AdvanceContactResponse();
    BOOL AdvanceHoldThenReset();
    BOOL AdvanceUntilTimerEnds();
    BOOL AdvanceHideUntilFlagClear();
    BOOL AdvanceEndOrHide();
    BOOL AdvanceActivate();
    BOOL AdvanceFallUntilContact();
    void AdvanceFall();
    void EnterActivateStateIfContact();
    void EnterActivateStateAfterTwoContacts();
    void SetupBounds();
    void AdvanceCurrentFuncOrDefault();
    BOOL SetCurrentFunc(BlockFn *newFuncEntry);
    void StartBumpOrFlip();
    void StartTopPlayersJump();

    /* 4bc */ BoundsRecord mBoundsRecord;
    /* 4d8 */ s32 mColliderOffsetX;
    /* 4dc */ s32 mColliderOffsetY;
    /* 4e0 */ s32 mColliderHalfWidth;
    /* 4e4 */ s32 mColliderHalfHeight;
    /* 4e8 */ Bounds mBounds;
    /* 554 */ Vector mBoundsScale;
    /* 564 */ BlockFn *mCurrentFuncEntry;
    /* 568 */ s32 mHasTickSound;
    /* 56c */ PlaneVector mPointValuePos;
    /* 578 */ s32 mUnk_578;
    /* 57c */ s32 mIsTileKind;
    /* 580 */ u32 mIsUpsideDown;
    /* 584 */ s32 mUnk_584;
    /* 588 */ s32 mIsRepeatable;
    /* 58c */ s32 mDurationTens;
    /* 590 */ s32 mIsFlagInverted;
    /* 594 */ s32 mIsPermanent;
    /* 598 */ s32 mGlobalTimerId;
    /* 59c */ s32 mHasGravity;
    /* 5a0 */ u32 mKind;
    /* 5a4 */ s32 mHoldIndex;
    /* 5a8 */ u8 pad_5a8[0x2];
    /* 5aa */ u16 mPlayerColliderLatches[2];
    /* 5ae */ u16 mHasColliderContact;
    /* 5b0 */ u16 mFlagIndex;
    /* 5b2 */ u16 mHasPlayerContact;
    /* 5b4 */ u16 mContactFrames;
    /* 5b6 */ u16 mIsTileForm;
    /* 5b8 */ u16 mCallbackTimer;
    /* 5ba */ u16 mSequenceIndex;
    /* 5bc */ u16 mSequenceTimer;
    /* 5be */ u16 mHoldTimer;
    /* 5c0 */ u16 mSequenceRow;
    /* 5c2 */ u8 mStaysTileForm;
    /* 5c3 */ s8 mCurrentFuncStep;
    /* 5c4 */ PlaneVector mTileImageScale;
    /* 5d0 */ s32 mIsFlippable;
    /* 5d4 */ s32 mHomeY;
    /* 5d8 */ s8 mTopContactSlotPlayerOne;
    /* 5d9 */ s8 mTopContactSlotPlayerTwo;
    /* 5da */ s8 mBottomContactSlotPlayerOne;
    /* 5db */ s8 mBottomContactSlotPlayerTwo;
    /* 5dc */ u8 pad_5dc[0x1];
    /* 5dd */ u8 mBumpDownward;
    /* 5de */ u8 pad_5de[0x2];
    /* 5e0 */ u8 mHasBottomContact;
    /* 5e1 */ u8 mUnk_5e1;
    /* 5e2 */ s8 mSideContactSlotPlayerOne;
    /* 5e3 */ s8 mSideContactSlotPlayerTwo;
    /* 5e4 */ u8 pad_5e4[0x2];
    /* 5e6 */ u8 mUnk_5e6;
};

class TileBlock : public Block {
public:
    TileBlock() {}
    virtual ~TileBlock() {}
};

class BlueSwitch : public Block {
public:
    BlueSwitch() {}
    virtual ~BlueSwitch() {}
};

class BlueTileSwitch : public Block {
public:
    BlueTileSwitch() {}
    virtual ~BlueTileSwitch() {}
};

class RedSwitch : public Block {
public:
    RedSwitch() {}
    virtual ~RedSwitch() {}
};

class RedTileSwitch : public Block {
public:
    RedTileSwitch() {}
    virtual ~RedTileSwitch() {}
};

extern BlockFn gBlockEndOrHideFuncEntry;
extern BlockFn gBlockFallUntilContactFuncEntry;
extern BlockFn gBlockHoldThenResetFuncEntry;
extern BlockFn gBlockActivateFuncEntry;
extern BlockFn gBlockUntilTimerEndsFuncEntry;
extern BlockFn gBlockFallUntilGroundedFuncEntry;
extern BlockFn gBlockBumpDownFuncEntry;
extern BlockFn gBlockBumpUpFuncEntry;
extern BlockFn gBlockContactResponseFuncEntry;
extern BlockFn gBlockHideUntilFlagClearFuncEntry;

void ResolveBlockBottomContact(Block *block, ReactiveObject *other);
void ResolveBlockTopContact(Block *block, ColliderObject *other);
void ResolveBlockSideContact(Block *block, ReactiveObject *other);

extern const BoundsContactFn gBlockBottomCallbackByOrientation[2];

void ResolveBlockPlayerContact(Block *block, ReactiveObject *other);
void ResolveBlockColliderContact(Collider *ownCollider, Collider *otherCollider);

extern const BoundsContactFn gBlockTopCallbackByOrientation[2];
extern const ColliderParams gBlockColliderParams;
