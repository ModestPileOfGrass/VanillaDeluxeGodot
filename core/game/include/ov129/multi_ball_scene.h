#pragma once

#include "types.h"
#include "ov130/model_render_default_scale.h"
#include "ov129/common.h"
#include "parent_start_and_heap_forwarding.h"
#include "card_removal_handling.h"

class ModelFile;

class Process;

class MultiBallScene;

typedef void (MultiBallScene::*MultiBallSceneFn)(s32);

// MultiBall: one per participant slot of MultiBallScene; keeps a position, velocity and radius, turns its model by the
// speed over the radius and draws it scaled by the radius.
class MultiBall {
public:
    MultiBall(MultiBallScene *scene, s32 playerIndex);
    virtual ~MultiBall();
    BOOL IsPointBlocked(PlaneVector *pointPtr);
    BOOL TryMarkPieceTouchedOrRemoved(PlaneVector *pointPtr);
    BOOL IsPointSolid(PlaneVector *pointPtr);
    void ResolveContacts();
    void AccelerateVelocity();
    void BrakeVelocityAfterFinish();
    void UpdateRotationFromVelocity();
    void UpdateTouchDragAndMove();
    void SetPrevPosAndRotation();
    void ShrinkRadiusWithBurst(s32 shrinkAmount, PlaneVector *contactPosPtr);
    void RefreshModelMatrix();
    void DrawModel();
    void ResetToStartPos();
    void InitModel();
    static void *operator new(__SIZE_TYPE__ size) {
        return ForwardAllocFromCurrentHeap(size);
    }
    static void operator delete(void *memory) {
        ::operator delete(memory);
    }

    /* 04 */ MultiBallScene *mScene;
    /* 08 */ s32 mPlayerIndex;
    /* 0c */ s32 mContactTimer;
    /* 10 */ PlaneVector mPos;
    /* 1c */ PlaneVector mPrevPos;
    /* 28 */ PlaneVector mStartPos;
    /* 34 */ PlaneVector mLastSoundPos;
    /* 40 */ s32 mDownTravel;
    /* 44 */ s32 mMaxSpeed;
    /* 48 */ PlaneVector mVelocity;
    /* 54 */ PlaneVector mTouchPos;
    /* 60 */ Rotation mRotation;
    /* 6c */ Rotation mPrevRotation;
    /* 78 */ s32 mRadius;
    /* 7c */ PlaneVector mUpperPiecePos;
    /* 88 */ ModelRenderDefaultScale mModel;
    /* 118 */ u8 mPointContactNow[32];
    /* 138 */ u8 mPointContactAny[32];
    /* 158 */ u8 mPointBlocked[32];
    /* 178 */ u8 mPieceContact;
    /* 179 */ u8 mAllPointsBlocked;
    /* 17a */ u8 mUpperPieceTouched;
// MultiBall.mUnk_17b: set to 1 in the constructor and never read.
    /* 17b */ u8 mUnk_17b;
    /* 17c */ u8 mIsFinished;
    /* 17d */ u8 pad_17d[0x3];
};

#define MULTI_DRIFTER_HORIZONTAL_STEP_PAUSE 0

#define MULTI_DRIFTER_HORIZONTAL_STEP_BRAKE 3

// PICK_TARGET picks a random target velocity, LOWER waits the remaining frames and then lowers the velocity.
#define MULTI_DRIFTER_VERTICAL_STEP_PICK_TARGET 0

#define MULTI_DRIFTER_VERTICAL_STEP_TO_TARGET 1

#define MULTI_DRIFTER_VERTICAL_STEP_LOWER 2

struct MultiDrifter {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ s32 mVelocityX;
    /* 0c */ s32 mVelocityY;
    /* 10 */ s32 mTargetVelocityY;
    /* 14 */ u16 mPauseRemaining;
    /* 16 */ u16 mRunRemaining;
    /* 18 */ u16 mVerticalRemaining;
    /* 1a */ u8 mIsActive;
    /* 1b */ u8 mState;
    /* 1c */ u8 mHorizontalStep;
    /* 1d */ u8 mVerticalStep;
    /* 1e */ u8 mIsVisible;
    /* 1f */ u8 mFirstImage;
    /* 20 */ u8 mSecondImage;
    /* 21 */ u8 pad_21[0x3];
};

#define MULTI_DRIFTER_STATE_FAST_STEPS 1

#define MULTI_DRIFTER_STATE_SLOW_AND_VERTICAL 2

#define MULTI_DRIFTER_STATE_TO_RANDOM_STATE 0

// Tile kinds of the multiplayer ball scene: a corner name is the small triangle in that corner of the tile, NOT_
// followed by a corner is the whole tile without that triangle.
#define MULTI_TILE_EMPTY 0

#define MULTI_TILE_SOLID_FULL 1

#define MULTI_TILE_SOLID_LEFT_HALF 2

#define MULTI_TILE_SOLID_NOT_BOTTOM_RIGHT 3

#define MULTI_TILE_SOLID_TOP_LEFT 4

#define MULTI_TILE_SOLID_NOT_TOP_RIGHT 5

#define MULTI_TILE_SOLID_BOTTOM_LEFT 6

#define MULTI_TILE_SOLID_RIGHT_HALF 7

#define MULTI_TILE_SOLID_TOP_RIGHT 8

#define MULTI_TILE_SOLID_NOT_BOTTOM_LEFT 9

#define MULTI_TILE_SOLID_BOTTOM_RIGHT 10

#define MULTI_TILE_SOLID_NOT_TOP_LEFT 11

#define MULTI_TILE_PIECE_SPOT 12

#define MULTI_TILE_FINISH_ROW_EMPTY 13

#define MULTI_TILE_FINISH_ROW_SOLID_LEFT_HALF 14

#define MULTI_TILE_FINISH_ROW_SOLID_RIGHT_HALF 15

#define MULTI_TILE_BLOCKED_FULL 16

#define MULTI_TILE_BLOCKED_LEFT_HALF 17

#define MULTI_TILE_BLOCKED_NOT_BOTTOM_RIGHT 18

#define MULTI_TILE_BLOCKED_TOP_LEFT 19

#define MULTI_TILE_BLOCKED_NOT_TOP_RIGHT 20

#define MULTI_TILE_BLOCKED_BOTTOM_LEFT 21

#define MULTI_TILE_BLOCKED_RIGHT_HALF 22

#define MULTI_TILE_BLOCKED_TOP_RIGHT 23

#define MULTI_TILE_BLOCKED_NOT_BOTTOM_LEFT 24

#define MULTI_TILE_BLOCKED_BOTTOM_RIGHT 25

#define MULTI_TILE_BLOCKED_NOT_TOP_LEFT 26

#define MULTI_TILE_FINISH_ROW_BLOCKED_LEFT_HALF 27

#define MULTI_TILE_FINISH_ROW_BLOCKED_RIGHT_HALF 28

// Values of the wall slope of a row in the corridor: the corridor gets narrower or wider on the next row.
#define MULTI_BALL_SCENE_WALL_SLOPE_NONE 0

#define MULTI_BALL_SCENE_WALL_SLOPE_NARROWS 1

#define MULTI_BALL_SCENE_WALL_SLOPE_WIDENS 2

// MultiBallScene.mPieceKind: drawn from the cycling image table; a touch records the piece position as the upper piece.
#define MULTI_BALL_PIECE_KIND_CYCLE_UPPER 1

// MultiBallScene.mPieceKind: drawn by its image sequence; a touch removes the piece and runs the sequence.
#define MULTI_BALL_PIECE_KIND_SEQUENCE_REMOVED 2

#define MULTI_BALL_SCENE_DECOR_KIND_BY_SIDE 3

#define MULTI_BALL_SCENE_STATE_COUNTDOWN 0

#define MULTI_BALL_SCENE_STATE_FRAMES_REMAINING 1

#define MULTI_BALL_SCENE_STATE_END_FRAMES 4

#define MULTI_BALL_SCENE_STATE_RANKING 5

#define MULTI_BALL_SCENE_STATE_AFTER_RANKING 6

// MultiBallScene: creates a MultiBall for each participant slot, advances and draws them, moves 50 MultiDrifter records
// and writes the tile rows of the map.
class MultiBallScene : public MultiCameraScene {
public:
    MultiBallScene();
    virtual ~MultiBallScene();
    virtual s32 TryInitOnCreate();
    void StartSoundByVerticalDistance(s32 soundId, PlaneVector *positionPtr);
    void RefreshCamerasAndModelMatrices();
    void ResolvePlayerContacts();
    void WriteScreenEntryBuffer();
    void WriteVisibleTileRows();
    void WriteTileRow(s32 row, s32 half);
    void ResetMapPiecesAndDecor();
    void ResetGame();
    void ResetDrifters();
    void RefreshRanks();
    static MultiBallSceneFn HandlerFor(s32 use);  // PORT: by value, was a reference to a temporary
    static MultiBallSceneFn AdvanceSlowLeftThenBrakeFunc();  // PORT: by value, was a reference to a temporary
    s32 GetRank(s32 playerIndex);
    BOOL IsAllTied();
    void DrawDrifters();
    void AdvanceVerticalRemainingThenLower(s32 drifterIndex);
    void AdvanceVerticalToTarget(s32 drifterIndex);
    void AdvanceVerticalToRandomTarget(s32 drifterIndex);
    void AdvanceSlowBrake(s32 drifterIndex);
    void AdvanceSlowLeftThenBrake(s32 drifterIndex);
    void AdvanceSlowRightThenBrake(s32 drifterIndex);
    void AdvanceSlowPauseThenRandomStep(s32 drifterIndex);
    void AdvanceSlowAndVerticalSteps(s32 drifterIndex);
    void AdvanceFastBrake(s32 drifterIndex);
    void AdvanceFastLeftThenBrake(s32 drifterIndex);
    void AdvanceFastRightThenBrake(s32 drifterIndex);
    void AdvanceFastPauseThenRandomStep(s32 drifterIndex);
    void AdvanceFastSteps(s32 drifterIndex);
    void AdvanceToRandomState(s32 drifterIndex);
    void AdvanceDrifters();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void ResetForStartCode(s32 startCode);
    virtual s32 TryContinueFrameStart();
    virtual BOOL TryContinueVBlankWrite();
    virtual s32 UpdateOnVBlank();

    /* f04 */ s32 mPieceCycleFrames;
    /* f08 */ s32 mFramesRemaining;
    /* f0c */ s32 mElapsedFramesByPlayer[4];
    /* f1c */ s32 mTimerSlideRemaining;
    /* f20 */ s32 mFinishedCount;
    /* f24 */ u8 mIsFinishedByPlayer[4];
    /* f28 */ s32 mState;
    /* f2c */ u8 mMainOnBottom;
    /* f2d */ u8 pad_f2d[0x3];
    /* f30 */ s32 mCountdownRemaining;
    /* f34 */ s32 mEndFrames;
    // MultiBallScene.mUnk_f38: set to 0 in ResetGame, read only by DrawObject (above 0 in state 3, never true).
    /* f38 */ s32 mUnk_f38;
    /* f3c */ PlaneVector mScrollPosByPlayer[4];
    /* f6c */ s32 mMarkerCycleFrames;
    /* f70 */ RankRows mRankRows;
    /* 1004 */ s32 mRankByPlayer[4];
    /* 1014 */ MultiBall *mPlayers[4];
    /* 1024 */ s32 mMarkerRemainingByPlayer[4];
    /* 1034 */ s32 mStartY;
    /* 1038 */ s32 mFinishY;
    /* 103c */ s32 mRowCount;
    /* 1040 */ s32 mFinishCenterX;
    /* 1044 */ u16 mTileKinds[16][768];
    /* 7044 */ u8 mPieceActive[128];
    /* 70c4 */ u8 mPieceIsRemoved[128];
    /* 7144 */ PlaneVector mPiecePos[128];
    /* 7744 */ FrameSequence mPieceSequences[128];
    /* 9344 */ s32 mPieceKind[128];
    /* 9544 */ u8 mPieceTouched[128];
    /* 95c4 */ u8 mDecorActive[128];
    /* 9644 */ s32 mDecorKind[128];
    /* 9844 */ PlaneVector mDecorPos[128];
    /* 9e44 */ u16 mScreenEntryBuffer[0x800];
    /* ae44 */ u8 pad_ae44[0x1000];
    /* be44 */ MultiDrifter mDrifters[50];
};

extern MultiBallSceneFn gMultiDrifterVerticalAdvanceFuncs[];

extern MultiBallSceneFn gMultiDrifterStateAdvanceFuncs[];

extern MultiBallSceneFn gMultiDrifterSlowStepAdvanceFuncs[];

extern MultiBallSceneFn gMultiDrifterFastStepAdvanceFuncs[];

extern const u8 gMultiDrifterFastNextStep[];

extern const u8 gMultiDrifterSlowNextStep[];

extern const s32 gMultiDrifterNextState[];

Process *CreateMultiBallScene();

void StartSoundWithVolumeAndFixedXPan(s32 soundId, s32 positionX, s32 volume);

extern ModelFile gBallModelFile;

extern const u16 gMultiTileEntries[][4];

struct KindTableRecord;
extern s32 gMultiBallSceneArchiveSlots[];
extern KindTableRecord gMultiBallSceneRecord;
