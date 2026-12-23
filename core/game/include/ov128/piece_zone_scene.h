#pragma once

#include "types.h"
#include "ov128/common.h"
#include "wireless_system_commands.h"
#include "card_removal_handling.h"
#include "block_session_buffer_and_receive.h"

struct OamSourceEntry;
class PieceZoneScene;

struct KindTableRecord;

typedef void (PieceZoneScene::*PieceZoneSceneIndexFn)(s32);

typedef void (PieceZoneScene::*PieceZoneSceneVoidNoArgFn)();

typedef struct PieceZoneActor {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ u16 mCounter;
    /* 0a */ u8 pad_0a[0x2];
    /* 0c */ u8 mState;
    /* 0d */ u8 mIsActive;
    /* 0e */ union {
        u8 mIsShown;
        u8 mTopFrameIndex;
        u8 mCycleFrameIndex;
    };
    /* 0f */ union {
        u8 mFrameIndex;
        u8 mIsTopShown;
    };
} PieceZoneActor;

#define PIECE_ZONE_PIECE_STATE_TIMER_THEN_SHOW 0

#define PIECE_ZONE_PIECE_STATE_MOVING 1

#define PIECE_ZONE_PIECE_STATE_DRAGGING 2

#define PIECE_ZONE_PIECE_STATE_TIMER_THEN_REMOVE 3

#define PIECE_ZONE_PIECE_STATE_HOLD_ON_REMOVAL 4

#define PIECE_ZONE_PIECE_STATE_MOVE_IN_ZONE 5

#define PIECE_ZONE_PIECE_STATE_BY_STEP 6

#define PIECE_ZONE_PIECE_STEP_MOVE_TO_SIDE_EDGE 0

#define PIECE_ZONE_PIECE_STEP_MOVE_OFF_SCREEN 1

#define PIECE_ZONE_PIECE_STEP_IDLE_OFFSCREEN 2

#define PIECE_ZONE_PIECE_STEP_MOVE_TO_GRID_SLOT 3

#define PIECE_ZONE_PIECE_STEP_IDLE_AT_GRID_SLOT 4

#define PIECE_ZONE_PIECE_SLOT_STATE_FREE 0

#define PIECE_ZONE_PIECE_SLOT_STATE_LIVE 1

#define PIECE_ZONE_PIECE_SLOT_STATE_GAINED 2

#define PIECE_ZONE_PIECE_FRAME_KIND_ZONE 0

#define PIECE_ZONE_PIECE_FRAME_KIND_MOVING 1

#define PIECE_ZONE_PIECE_FRAME_KIND_EXPIRING 2

#define PIECE_ZONE_PIECE_FRAME_KIND_REMOVAL 3

#define PIECE_ZONE_CYCLE_ACTOR_STATE_STOPPED 0

#define PIECE_ZONE_CYCLE_ACTOR_STATE_CYCLING 1

#define PIECE_ZONE_ACTOR_STATE_CLEAR_COUNTER 0

#define PIECE_ZONE_ACTOR_STATE_FRAME_UP 1

#define PIECE_ZONE_ACTOR_STATE_FRAME_UP_HELD 2

#define PIECE_ZONE_ACTOR_STATE_FRAME_DOWN 3

typedef struct PieceZonePiece {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ s32 mGrabOffsetX;
    /* 0c */ s32 mGrabOffsetY;
    /* 10 */ s32 mSpeed;
    /* 14 */ s32 mUnk_14;
    /* 18 */ s32 mUnk_18;
    /* 1c */ s32 mLastPosX;
    /* 20 */ s32 mLastPosY;
    /* 24 */ s32 mPlayingSoundId;
    /* 28 */ s32 mPlayingDragSoundId;
    /* 2c */ u16 mAngle;
    /* 2e */ u16 mFrameShownFrames;
    /* 30 */ u16 mTimer;
    /* 32 */ u16 mLifeTimer;
    /* 34 */ u8 mFrameKind;
    /* 35 */ u8 mFrameIndex;
    /* 36 */ u8 mSide;
    /* 37 */ u8 mState;
    /* 38 */ u8 mSlotState;
    /* 39 */ u8 mIsVisible;
    /* 3a */ u8 mEndZoneNumber;
    /* 3b */ u8 mStep;
    /* 3c */ u8 mGridSlot;
    /* 3d */ u8 mIsRemoving;
    /* 3e */ u8 mIsOverZone;
    /* 3f */ u8 pad_3f[0x1];
} PieceZonePiece;

#define PIECE_ZONE_SCENE_STATE_SETUP_ACTORS 0

#define PIECE_ZONE_SCENE_STATE_SET_FLAGS_ONCE 1

#define PIECE_ZONE_SCENE_STATE_ACTORS_AND_PIECES 2

#define PIECE_ZONE_SCENE_STATE_STEP_AND_ACTORS 3

#define PIECE_ZONE_SCENE_STATE_TIMER_THEN_FINISH 4

#define PIECE_ZONE_SCENE_STEP_MOVE_TO_EDGE 0

#define PIECE_ZONE_END_KIND_NONE 0

#define PIECE_ZONE_END_KIND_BOTH_SIDES 1

#define PIECE_ZONE_SCENE_STEP_ASSIGN_SLOTS 1

#define PIECE_ZONE_SCENE_STEP_GAIN_PER_PIECE 2

#define PIECE_ZONE_SCENE_STEP_ADD_GAINED_VALUE 3

// PieceZoneScene: 112 pieces with a side are dragged by touch; side 0 zone x < 64, side 1 zone x > 192, y 64 to 128.
class PieceZoneScene : public ValueTableScene {
public:
    virtual ~PieceZoneScene() {}
    virtual s32 TryInitOnCreate();
    void HideSteppingPieces();
    void DrawFixedEntry();
    void SetFixedEntryShown();
    void AdvanceOffsetState();
    void ClearOffsetState();
    void DrawCycleActors();
    void AdvanceCycleActors();
    void StartCycleActor(s32 actorIndex);
    void ClearCycleActorStates();
    void DrawLatestValueAndEntry();
    void StartTopActorFrameDown();
    void StartTopActorFrameUp();
    void DrawTopActor();
    void AdvanceTopFrameDown(s32 actorIndex);
    void NopTopActorStateHandler(s32 actorIndex);
    void AdvanceTopFrameUp(s32 actorIndex);
    void ClearTopActorCounter(s32 actorIndex);
    void AdvanceTopActor();
    void SetupTopActor();
    void ClearTopActorFlags();
    void DrawZoneActors();
    void AdvanceZoneFrameDown(s32 actorIndex);
    void AdvanceZoneHoldCounterDown(s32 actorIndex);
    void AdvanceZoneFrameUpThenHold(s32 actorIndex);
    void ClearZoneActorCounter(s32 actorIndex);
    void AdvanceZoneActors();
    void SetupZoneActors();
    void StartZoneActor(s32 actorIndex);
    void ClearZoneActorFlags();
    void DrawEntranceActors();
    void AdvanceEntranceFrameDown(s32 actorIndex);
    void NopEntranceActorStateHandler(s32 actorIndex);
    void AdvanceEntranceFrameUp(s32 actorIndex);
    void ClearEntranceActorCounter(s32 actorIndex);
    void AdvanceEntranceActors();
    void SetupEntranceActors();
    void ClearEntranceActorFlags();
    void StartEntranceActor(s32 actorIndex);
    void DrawGainedAmount();
    void FinishIfZoneFull();
    void StartEndFromPiece(s32 pieceIndex);
    void AdvancePieceFrame(s32 pieceIndex);
    void EnterOwnZoneIfInside(s32 pieceIndex);
    void StartRemovalIfInOtherZone(s32 pieceIndex);
    void PickPieceAtTouch(s32 pieceIndex);
    void ReflectAtWalls(s32 pieceIndex);
    void DrawPieces();
    void AssignGridSlots();
    void NopPieceStepHandler(s32 pieceIndex);
    void AdvanceMoveToGridSlot(s32 pieceIndex);
    void NopStateHandler(s32 pieceIndex);
    void AdvanceMoveOffscreen(s32 pieceIndex);
    void AdvanceMoveToSideEdge(s32 pieceIndex);
    void AdvanceByStep(s32 pieceIndex);
    void AdvanceMoveInZone(s32 pieceIndex);
    void AdvanceHoldStateOnRemoval(s32 pieceIndex);
    void AdvanceTimerThenStartRemoval(s32 pieceIndex);
    void AdvanceDragUntilRelease(s32 pieceIndex);
    void AdvanceLifeTimerAndMove(s32 pieceIndex);
    void AdvanceTimerThenShow(s32 pieceIndex);
    void AdvancePieces();
    PieceZoneScene() {}
    void AddPieces();
    void ClearPieces();
    void AdvanceTimerThenAddGainedToValue();
    void AdvanceGainPerPiece();
    BOOL IsAnyLivePieceStepping();
    void AdvancePiecesThenAssignSlots();
    void AdvanceTimerThenMovePiecesToEdge();
    void AdvanceTimerThenFinish();
    void AdvanceStepAndActors();
    void AdvanceEntranceActorsAndPieces();
    void SetFlagsOnceAndEnterState();
    void SetupActorsThenEnterState();
    void ResetAll();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void ResetForStartCode(s32 startCode);

    /* 2520 */ PieceZonePiece mPieces[112];
    /* 4120 */ PieceZoneActor mEntranceActors[2];
    /* 4140 */ PieceZoneActor mZoneActors[2];
    /* 4160 */ PieceZoneActor mTopActor[1];
    /* 4170 */ PieceZoneActor mCycleActors[2];
    /* 4190 */ s32 mState;
    /* 4194 */ s32 mStep;
    /* 4198 */ s32 mAddedPieceCount;
    /* 419c */ s32 mOffset;
    /* 41a0 */ u16 mHoldTimer;
    /* 41a2 */ u16 mAddTimer;
    /* 41a4 */ u16 mStepTimer;
    /* 41a6 */ u16 mGainDelayFrames;
    /* 41a8 */ u16 mGainedAmount;
    /* 41aa */ u16 mStateHoldTimer;
    /* 41ac */ u16 mOffsetHoldTimer;
    /* 41ae */ u8 mOffsetState;
    /* 41af */ u8 mFullSide;
    /* 41b0 */ u8 mPickedSide;
    /* 41b1 */ u8 mEndKind;
    /* 41b2 */ u8 mIsGainedAmountShown;
    /* 41b3 */ u8 mIsFixedEntryShown;
    /* 41b4 */ u8 mIsPiecesFrozen;
    /* 41b5 */ u8 mAddToggle;
    /* 41b6 */ u8 pad_41b6[0x2];
};

extern PieceZoneSceneVoidNoArgFn gMainStepAdvanceFuncs[];

extern PieceZoneSceneVoidNoArgFn gMainStateAdvanceFuncs[];

extern const u16 gPieceAddDelays[];

extern PieceZoneSceneIndexFn gTopActorStateAdvanceFuncs[];

extern PieceZoneSceneIndexFn gZoneActorStateAdvanceFuncs[];

extern PieceZoneSceneIndexFn gEntranceActorStateAdvanceFuncs[];

extern PieceZoneSceneIndexFn gPieceStepAdvanceFuncs[];

extern PieceZoneSceneIndexFn gPieceStateAdvanceFuncs[];

extern u8 *gPieceFrameIndicesSideZero[];

extern u8 *gPieceFrameIndicesSideOne[];

extern u8 *gPieceFrameLengths[];

extern u8 gPieceFrameCounts[];

extern OamSourceEntry *gPieceEntries[];

extern KindTableRecord gPieceZoneSceneRecord;

extern s32 gPieceZoneSceneArchiveSlots[2];

class Process;

class PieceZoneScene;

Process *CreatePieceZoneScene(void);
