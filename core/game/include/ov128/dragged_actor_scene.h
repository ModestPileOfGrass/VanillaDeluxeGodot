#pragma once

#include "types.h"
#include "ov130/model_render_default_scale.h"
#include "ov128/common.h"
#include "card_removal_handling.h"

struct KindTableRecord;

extern KindTableRecord gKindRecord357;

class Process;

class RisingTargetScene;

class EdgeShot {
public:
    EdgeShot();
    ~EdgeShot();
    BOOL IsWithinRadius(PlaneVector *targetPos);
    void Draw();
    void Advance();
    void Start(PlaneVector *startPos, PlaneVector *velocity);
    void Clear();

    /* 00 */ PlaneVector mPos;
    /* 0c */ PlaneVector mVelocity;
    /* 18 */ u8 mIsActive;
    /* 19 */ u8 pad_19[0x3];
};

class Faller {
public:
    Faller();
    ~Faller();
    BOOL IsWithinRadius(PlaneVector *targetPos);
    void Draw();
    void Advance();
    void Start(PlaneVector *startPos, s32 targetPosX, PlaneVector *velocity);
    void Clear();

    /* 00 */ PlaneVector mPos;
    /* 0c */ s32 mTargetPosX;
    /* 10 */ PlaneVector mVelocity;
    /* 1c */ s32 mScaleDivisor;
    /* 20 */ u16 mAngleStep;
    /* 22 */ u16 mAngle;
    /* 24 */ u8 mIsActive;
    /* 25 */ u8 pad_25[0x3];
};

#define DRAGGED_ACTOR_STATE_BLINK_THEN_HOME 0

#define DRAGGED_ACTOR_STATE_CYCLE_IMAGES 1

#define DRAGGED_ACTOR_STATE_HURT_THEN_SOUND 2

#define DRAGGED_ACTOR_STATE_IMAGES_THEN_BLINK 3

// mTrailState: RIGHT is a positive and LEFT a negative mDropperVelocityX when the trail starts; the trail is drawn
// behind the dropper.
#define DRAGGED_ACTOR_TRAIL_NONE -1

#define DRAGGED_ACTOR_TRAIL_RIGHT_START 0

#define DRAGGED_ACTOR_TRAIL_RIGHT_MOVING 1

#define DRAGGED_ACTOR_TRAIL_RIGHT_ENDING 2

#define DRAGGED_ACTOR_TRAIL_LEFT_START 3

#define DRAGGED_ACTOR_TRAIL_LEFT_MOVING 4

#define DRAGGED_ACTOR_TRAIL_LEFT_ENDING 5

#define DRAGGED_ACTOR_SHOT_EDGE_TOP 0

#define DRAGGED_ACTOR_SHOT_EDGE_BOTTOM 1

#define DRAGGED_ACTOR_SHOT_EDGE_LEFT 2

#define DRAGGED_ACTOR_SHOT_EDGE_RIGHT 3

class DraggedActor {
public:
    DraggedActor() {}
    void Draw();
    void StartHurt();
    void AdvanceState();
    void RefreshTouchAndAdvanceState();
    void RefreshTouchPos();
    void AdvanceMoveToTouch();
    void Reset(s32 touchIndex, PlaneVector *startPos);

    /* 00 */ s32 mTouchIndex;
    /* 04 */ PlaneVector mPos;
    /* 10 */ PlaneVector mPrevPos;
    /* 1c */ PlaneVector mHomePos;
    /* 28 */ PlaneVector mPrevTouchPos;
    /* 34 */ PlaneVector mTouchPos;
    /* 40 */ PlaneVector mTouchOffset;
    /* 4c */ u8 mIsDragging;
    /* 4d */ u8 mUnk_4d;
    /* 4e */ u8 mIsMoveSoundPending;
    /* 4f */ u8 pad_4f[0x1];
    /* 50 */ s32 mImageShownFrames;
    /* 54 */ s32 mImageIndex;
    /* 58 */ s32 mState;
    /* 5c */ PlaneVector mVelocity;
    /* 68 */ s32 mBlinkRemaining;
};

class DraggedActorScene;

typedef void (DraggedActorScene::*DraggedActorSceneHandlerFn)();

class DraggedActorScene : public ValueTableScene {
public:
    virtual ~DraggedActorScene() {}
    virtual s32 TryInitOnCreate();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void ResetForStartCode(s32 startCode);
    void AdvanceTrailState();
    void AdvanceDropperSequence();
    void AdvanceDropper();
    void AdvanceActorState();
    void EnterAdvanceActorState();
    void AdvanceEndTimer();
    void StartEndTimer();
    void AdvanceRound();
    void EnterRound();
    void AdvanceCountdown();
    void StartCountdown();
    void DrawCountdown();

    /* 2520 */ DraggedActor mActor;
    /* 258c */ EdgeShot mEdgeShots[64];
    /* 2c8c */ Faller mFallers[64];
    /* 368c */ s32 mCountdownRemaining;
    /* 3690 */ s32 mPlayingFallerSoundId;
    /* 3694 */ s32 mRoundFrames;
    /* 3698 */ s32 mShotProgressPerCall;
    /* 369c */ s32 mShotProgress;
    /* 36a0 */ s32 mEndTimer;
    /* 36a4 */ s32 mAtTargetFrames;
    /* 36a8 */ s32 mNextFallerIndex;
    /* 36ac */ s32 mDropperSequenceIndex;
    /* 36b0 */ s32 mTrailState;
    /* 36b4 */ s32 mDropperPosX;
    /* 36b8 */ s32 mDropperTargetPosX;
    /* 36bc */ s32 mDropperVelocityX;
    /* 36c0 */ s32 mPlayingDropperSoundId;
    /* 36c4 */ FrameSequence mDropperEntry;
    /* 36fc */ FrameSequence mTrailEntry;
    /* 3734 */ DraggedActorSceneHandlerFn mHandlerFunc;
};

Process *CreateDraggedActorScene();
