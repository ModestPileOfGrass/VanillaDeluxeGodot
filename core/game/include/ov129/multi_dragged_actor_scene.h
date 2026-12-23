#pragma once

#include "types.h"
#include "ov129/entries_and_counters.h"
#include "ov129/common.h"

struct KindTableRecord;

class Process;

class MultiMissileScene;

#define MULTI_DRAGGED_ACTOR_STATE_HIDDEN_TO_HOME 0

#define MULTI_DRAGGED_ACTOR_STATE_CYCLE_IMAGES 1

#define MULTI_DRAGGED_ACTOR_STATE_HURT_SOUND 2

#define MULTI_DRAGGED_ACTOR_STATE_HURT_IMAGES 3

#define MULTI_DRAGGED_ACTOR_STATE_NO_LIVES 4

class MultiDraggedActor {
public:
    MultiDraggedActor();
    ~MultiDraggedActor();
    void AdvanceMoveToTouch();
    u8 IsDragging();
    void Draw();
    void StartHurt();
    void OffsetPos(const PlaneVector &offset);
    BOOL TrySeparateFrom(MultiDraggedActor *otherActor);
    void AdvanceState();
    void StartPushedAwayFrom(PlaneVector *otherPosBeforeSeparation, PlaneVector *otherPosAfterSeparation);
    void RefreshTouchAndAdvanceState();
    void RefreshTouchPos();
    void AdvanceBlinkAndState();
    void Reset(s32 touchIndex, PlaneVector *startPos);

    /* 00 */ s32 mTouchIndex;
    /* 04 */ PlaneVector mPos;
    /* 10 */ PlaneVector mPrevPos;
    /* 1c */ PlaneVector mHomePos;
    /* 28 */ PlaneVector mPrevTouchPos;
    /* 34 */ PlaneVector mTouchPos;
    /* 40 */ PlaneVector mTouchOffset;
    /* 4c */ u8 mIsDragging;
    /* 4d */ u8 mIsPushedThisCall;
    /* 4e */ u8 mIsMoveSoundPending;
    /* 4f */ u8 pad_4f[0x1];
    /* 50 */ s32 mImageShownFrames;
    /* 54 */ s32 mImageIndex;
    /* 58 */ s32 mState;
    /* 5c */ s32 mLivesRemaining;
    /* 60 */ PlaneVector mVelocity;
    /* 6c */ s32 mBlinkRemaining;
};

class MultiEdgeShot {
public:
    MultiEdgeShot();
    ~MultiEdgeShot();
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

class MultiFaller {
public:
    MultiFaller();
    ~MultiFaller();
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

class MultiDraggedActorScene;

typedef void (MultiDraggedActorScene::*MultiDraggedActorSceneHandlerFn)();

// mTrailState: RIGHT is a positive and LEFT a negative mDropperVelocityX when the trail starts; the trail is drawn
// behind the dropper.
#define MULTI_DRAGGED_ACTOR_TRAIL_NONE -1

#define MULTI_DRAGGED_ACTOR_TRAIL_RIGHT_START 0

#define MULTI_DRAGGED_ACTOR_TRAIL_RIGHT_MOVING 1

#define MULTI_DRAGGED_ACTOR_TRAIL_RIGHT_ENDING 2

#define MULTI_DRAGGED_ACTOR_TRAIL_LEFT_START 3

#define MULTI_DRAGGED_ACTOR_TRAIL_LEFT_MOVING 4

#define MULTI_DRAGGED_ACTOR_TRAIL_LEFT_ENDING 5

#define MULTI_DRAGGED_ACTOR_SHOT_EDGE_TOP 0

#define MULTI_DRAGGED_ACTOR_SHOT_EDGE_BOTTOM 1

#define MULTI_DRAGGED_ACTOR_SHOT_EDGE_LEFT 2

#define MULTI_DRAGGED_ACTOR_SHOT_EDGE_RIGHT 3

// MultiDraggedActorScene: up to four touch-dragged actors with a life count, hurt by edge shots and fallers; the round
// ends when all but one actor have no life left.
class MultiDraggedActorScene : public LiveScene {
public:
    virtual ~MultiDraggedActorScene() {}
    virtual s32 TryInitOnCreate();
    void AdvanceTrailState();
    void AdvanceDropperSequence();
    void AdvanceDropper();
    void AdvanceActorState();
    void StartRankMessage();
    void AdvanceEndTimer();
    void StartEndTimer();
    void AdvanceRound();
    void EnterRound();
    void AdvanceCountdown();
    void StartCountdown();
    void DrawCountdown();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void ResetForStartCode(s32 startCode);

    /* c0 */ EntriesAndCounters mEntriesAndCounters;
    /* 1bc */ MultiDraggedActor mActors[4];
    /* 37c */ MultiEdgeShot mEdgeShots[64];
    /* a7c */ MultiFaller mFallers[64];
    /* 147c */ s32 mCountdownRemaining;
    /* 1480 */ s32 mPlayingFallerSoundId;
    /* 1484 */ s32 mRoundFrames;
    /* 1488 */ s32 mShotProgressPerCall;
    /* 148c */ s32 mShotProgress;
    /* 1490 */ s32 mEndTimer;
    /* 1494 */ s32 mAtTargetFrames;
    /* 1498 */ s32 mNextFallerIndex;
    /* 149c */ FrameSequence mDropperEntry;
    /* 14d4 */ FrameSequence mTrailEntry;
    /* 150c */ s32 mDropperSequenceIndex;
    /* 1510 */ s32 mTrailState;
    /* 1514 */ s32 mDropperPosX;
    /* 1518 */ s32 mDropperTargetPosX;
    /* 151c */ s32 mDropperVelocityX;
    /* 1520 */ s32 mPlayingDropperSoundId;
    /* 1524 */ u8 pad_1524[0x1];
    /* 1525 */ u8 mIsOwnEntryShown;
    /* 1526 */ u8 pad_1526[0x6];
    /* 152c */ MultiDraggedActorSceneHandlerFn mHandlerFunc;
};

Process *CreateMultiDraggedActorScene();

extern s32 gMultiDraggedActorSceneArchiveSlots[];
extern KindTableRecord gMultiDraggedActorSceneRecord;
