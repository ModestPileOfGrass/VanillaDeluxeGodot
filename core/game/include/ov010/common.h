#pragma once
#include "types.h"
#include "main/second_startup_screen.h"
#include "main/file_slot.h"
#include "ov010/rotated_strip.h"

class Heap;

class TransientPool;

extern TransientPool *gTransientPool;
extern Vector gDrawScale;
extern PlaneVector gUnreadPlaneVector;
extern PlaneVector gSlopeFollowHalfExtents;
extern Vector gDrawPosition;
extern Vector gDrawModelScale;
extern Vector gContactPosition;

class FrameCycles {
public:
    FrameCycles();
    virtual ~FrameCycles();
    static void operator delete(void *memory) {
        ::operator delete(memory);
    }
};

#define TRANSIENT_PART_DRAW_FRAME_COUNT 4

#define TRANSIENT_PART_DRAW_FRAME_INDEX_MASK 3

class TransientPart {
public:
    TransientPart();
    ~TransientPart();

    /* 00 */ u8 mDrawBits;
    /* 01 */ u8 mDrawFrameIndex;
    /* 02 */ u8 pad_02[2];
    /* 04 */ Vector mPos;
    /* 14 */ Vector mVelocity;
};

class Transient;

typedef void (Transient::*TransientFn)();

#define TRANSIENT_KIND_LIVE_THROTTLED_PARTS 22

class Transient {
public:
    Transient();
    virtual ~Transient();
    static void operator delete(void *memory) {
        ::operator delete(memory);
    }
    void DrawEntryTable();
    void SetupEntryTable();
    void AdvanceFallInWorld();
    void AdvanceFallOnScreen();
    void AdvanceToCountPosition();
    void AdvanceRiseThenToCountPosition();
    void DrawFixedFrame();
    void NopHandler();
    void AdvanceFrameSequence();
    void DrawSequenceFrame();
    void SetupFrameSequence();
    void AdvanceRiseAndPulse();
    void DrawByInitValue();
    void NopSetupRiseAndPulse();
    void AdvanceUntilTimerOrChange();
    void DrawByKind();
    void CopySlotValue();
    void AdvanceCurrentFunc();
    void Draw();
    void ClearPresent();
    void SetCurrentFunc(TransientFn func);
    static TransientFn HandlerFor(s32 use);
    BOOL SetupAtPosition(s32 kind, Vector *pos, u32 unreadValue, s16 direction, s8 slotIndex, u32 initValue);
    void AdvanceScatteredParts();
    void DrawScatteredParts();
    void SetupScatteredParts();
    void AdvanceThrottledParts();
    void DrawThrottledParts();
    void SetupThrottledParts();
    void AdvanceFirstParts();
    void DrawFirstParts();
    void SetupFirstParts();
    void DrawFiveFrames();
    void SetupFiveFrames();
    void AdvanceFramesThenRemove();
    void DrawSixFrames();
    void SetupSixFrames();
    void AdvanceEntryTableThenRemove();
    void UpdateVelocityY();
    void AddOffsetToPos(Vector *offset);
    void UpdatePos();

    /* 04 */ TransientFn mDrawFunc;
    /* 0c */ TransientFn mCurrentFunc;
    /* 14 */ EntryTableAnimation mEntryTable;
    /* 2c */ Vector mPos;
    /* 3c */ Vector mVelocity;
    /* 4c */ Vector mVelocityLimit;
    /* 5c */ Vector mScale;
    /* 6c */ Rotation mRotation;
    /* 78 */ s32 mVelocityYPerCall;
    /* 7c */ s32 mUnk_7c;
    /* 80 */ s32 mScreenPosX;
    /* 84 */ s32 mScreenPosY;
    /* 88 */ u8 pad_88[8];
    /* 90 */ s32 mUnk_90;
    /* 94 */ s32 mDrawParam;
    /* 98 */ u8 pad_98[8];
    /* a0 */ s16 mUnk_a0;
    /* a2 */ s16 mUnk_a2;
    /* a4 */ s16 mUnk_a4;
    /* a6 */ s16 mDrawParamCycleIndex;
    /* a8 */ s16 mDirection;
    /* aa */ s8 mPoolIndex;
    /* ab */ s8 mPresent;
    /* ac */ s8 mKind;
    /* ad */ s8 mCurrentFuncStep;
    /* ae */ u8 mCounter;
    /* af */ s8 mSlotIndex;
    /* b0 */ u32 mInitValue;
    /* b4 */ TransientPart mFirstParts[4];
    /* 144 */ TransientPart mSecondParts[4];
};

class TransientPool {
public:
    TransientPool();
    virtual ~TransientPool();
    void RemoveTransient(s32 poolIndex);
    void UpdateTransients();
    void DrawTransients();
    BOOL AddTransient(s32 kind, Vector *pos, u32 unreadValue, s16 direction, s8 slotIndex, u32 initValue);
    BOOL NopAlwaysTrue();
    static void operator delete(void *memory) {
        ::operator delete(memory);
    }

    /* 0004 */ Transient mTransients[32];
    /* 3a84 */ s8 mActiveIndices[32];
    /* 3aa4 */ s8 mActiveCount;
};

class ModelProjectile;

class GuidedByObjectState {
public:
    GuidedByObjectState();
    virtual ~GuidedByObjectState();

    /* 04 */ Vector mAnchorPos;
    /* 14 */ s32 mExitSpeed;
    /* 18 */ s32 mHorizontalOffset;
    /* 1c */ s16 mAngle;
    /* 1e */ u16 mLiftRemaining;
    /* 20 */ s8 mGuided;
    /* 21 */ u8 mContactThisCall;
    /* 22 */ s8 mUnk_22;
};

class QuadGrid {
public:
    QuadGrid();
    virtual ~QuadGrid();
    static void operator delete(void *memory) {
        ::operator delete(memory);
    }

    /* 004 */ TextureParams *mCells[22][28];
    /* 9a4 */ TextureParams mTextureParams[143];
};

struct PathPoint {
    /* 00 */ s16 mX;
    /* 02 */ s16 mY;
    /* 04 */ s32 mTargetSpeed;
    /* 08 */ s32 mSpeedPerCall;
    /* 0c */ u16 mDelay;
    /* 0e */ u16 mBits;
};

#define PATH_FOLLOWER_FLAG_DELAYING 4

#define PATH_FOLLOWER_FLAG_STOPPED 8

class JumpStartParams {
public:
    JumpStartParams();
    JumpStartParams(s32 jumpSpeed, u8 withSound, u8 refreshChain, u8 forceSpeed, s8 jumpKind);
    virtual ~JumpStartParams();

    /* 04 */ s32 mJumpSpeed;
    /* 08 */ u8 mWithSound;
    /* 09 */ u8 mRefreshChain;
    /* 0a */ u8 mForceSpeed;
    /* 0b */ s8 mJumpKind;
};

class SpinJumpStartParams {
public:
    SpinJumpStartParams();
    SpinJumpStartParams(s32 jumpSpeed, s16 spinAnglePerCall, u8 withSound);
    virtual ~SpinJumpStartParams();

    /* 04 */ s32 mJumpSpeed;
    /* 08 */ s16 mSpinAnglePerCall;
    /* 0a */ u8 mWithSound;
};

class TileFollower;

// Values of TileFollower.mHandlerKind that follow a diagonal slope.
#define TILE_FOLLOWER_HANDLER_DIAGONAL_RISE 2

#define TILE_FOLLOWER_HANDLER_DIAGONAL_LOWER 3

class RiderPlatform;

extern u16 gMatTexPlttBaseAddend;
extern s16 gThrottledPartsLive;
extern s32 gContactHalfOverlapRow;
extern s32 gContactHalfOverlapRowLimit;

// gContactSide: ComputeContactSide did not return SLOT_PLAYER_CONTACT_SIDE_Y_GREATER or SLOT_PLAYER_CONTACT_SIDE_Y_LESS
// and the x of the object it is called on is smaller than the x of the other object.
#define SLOT_PLAYER_CONTACT_SIDE_X_LESS 0

// gContactSide: ComputeContactSide did not return SLOT_PLAYER_CONTACT_SIDE_Y_GREATER or SLOT_PLAYER_CONTACT_SIDE_Y_LESS
// and the x of the object it is called on is not smaller than the x of the other object.
#define SLOT_PLAYER_CONTACT_SIDE_X_NOT_LESS 1

// gContactSide: y differs, gContactHalfOverlapRow < gContactHalfOverlapRowLimit, the called-on y exceeds the y of
// the other object.
#define SLOT_PLAYER_CONTACT_SIDE_Y_GREATER 2

// gContactSide: y differs, gContactHalfOverlapRow < gContactHalfOverlapRowLimit, the called-on y is below the y of
// the other object.
#define SLOT_PLAYER_CONTACT_SIDE_Y_LESS 3

extern s32 gContactSide;
