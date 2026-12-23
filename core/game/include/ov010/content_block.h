#pragma once

#include "types.h"
#include "ov010/bumping_block.h"

struct ProcessKindRecord;

extern ProcessKindRecord gContentBlockRecord;

struct ColliderParams;

class PlaneVector;

class Vector;

class Collider;

struct BoundsRecord;

struct TileBoundsRecord;

class Process;

#define BUMPING_BLOCK_CONTACT_GROUND_POUND_DIVE 2

#define BUMPING_BLOCK_BUMP_SCALE_MAX 0x1480

#define BUMPING_BLOCK_BUMP_SCALE_MIN 0x1000

class ContentBlock;

typedef BOOL (ContentBlock::*ContentBlockFn)();

class ContentBlock : public BumpingBlock {
public:
    ContentBlock() {}
    virtual ~ContentBlock() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    BOOL AdvanceOrbit();
    void RefreshOrbitAngleAndPos();
    BOOL AdvanceIncrementStepOnce();
    BOOL AdvanceBumpDown();
    BOOL AdvanceBumpUp();
    void FinishBump();

    void CreateObjectToFacingSide();
    void CreateContentToFacingSide();
    void CreateTripleEmittersObjectAndSound();
    void UpdateContentCreation();
    void NopContentBlock();
    void CreateTripleEmittersAndObject();
    BOOL TryCreateContentObject();
    BOOL CreateContentAndJumpOrKnockSlots();
    void AdvanceCurrentFuncOrDefault();
    BOOL SetCurrentFunc(ContentBlockFn *newFunc);
    BOOL CreateContentForSlotOrDefer(u16 slot);

    /* 41c */ Bounds mBounds;
    /* 488 */ BoundsRecord mBoundsRecord;
    /* 4a4 */ u8 pad_4a4[0x4b4 - 0x4a4];
    /* 4b4 */ Vector mBoundsScale;
    /* 4c4 */ Vector mCreationPos;
    /* 4d4 */ PlaneVector mOrbitCenter;
    /* 4e0 */ ContentBlockFn *mCurrentFuncEntry;
    /* 4e4 */ u8 pad_4e4[4];
    /* 4e8 */ s32 mIsFirstTileForced;
    /* 4ec */ s32 mContentKind;
    /* 4f0 */ s32 mBlockKind;
    /* 4f4 */ s32 mMovementKind;
    /* 4f8 */ u16 mContentRemaining;
    /* 4fa */ u8 pad_4fa[0x4fe - 0x4fa];
    /* 4fe */ u16 mIsContentDeferred;
    /* 500 */ u16 mIsContentCreated;
    /* 502 */ u16 mDrawRotation;
    /* 504 */ u16 mOrbitAngle;
    /* 506 */ s16 mOrbitSweep;
    /* 508 */ u8 mHasTopContact;
    /* 509 */ u8 mUnk_509;
    /* 50a */ u8 mIsOrbitReturning;
    /* 50b */ u8 mUnk_50b;
    /* 50c */ u8 mCreatedGlobalTimerId;
    /* 50d */ u8 pad_50d;
    /* 50e */ u8 mCreatorSlot;
    /* 50f */ u8 mStrikeKind;
    /* 510 */ s8 mCurrentFuncStep;
    /* 511 */ u8 pad_511[3];
};

void StrikeObjectTouchingBlock(Collider *blockCollider, Collider *touchingCollider);

extern const s32 gContentBlockOrbitCenterXByFacing[2];

extern const TileBoundsRecord gContentBlockTopBounds;

extern const TileBoundsRecord gContentBlockUndersideBounds;

extern const u16 gContentBlockTileValueByTileIndex[10];

extern const ColliderParams gContentBlockColliderParams;

extern const s32 gContentBlockEntryIndexByBlockKind[9];

extern u8 gContentKindFlags[32];

extern ContentBlockFn gBumpDownFuncEntry;

extern ContentBlockFn gBumpUpFuncEntry;

extern ContentBlockFn gUnreadIncrementStepOnceFuncEntry;

extern ContentBlockFn gOrbitFuncEntry;

Process *CreateContentBlock(void);

extern const s32 gContentBlockTripleSoundObjectY[2];

extern const s32 gContentBlockTripleEmitterY[2];

extern const s32 gContentBlockTripleObjectY[2];

extern const s32 gContentBlockObjectSideXByFacing[2];

extern const s32 gContentBlockContentSideXByFacing[2];

extern const s32 gContentBlockTripleSoundEmitterY[2];
