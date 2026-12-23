#pragma once

#include "types.h"
#include "ov128/common.h"
#include "main/common.h"
#include "card_removal_handling.h"

struct OamSourceEntry;

struct NNSG3dResFileHeader;

typedef struct TileEntryQuad {
    /* 00 */ u16 mTopLeft;
    /* 02 */ u16 mTopRight;
    /* 04 */ u16 mBottomLeft;
    /* 06 */ u16 mBottomRight;
} TileEntryQuad;

extern const TileEntryQuad gTileEntries[];

extern OamSourceEntry *gDrifterParticleImages[];

void WriteQuaternionBetweenVectors(Quaternion *quat, Vector *firstVector, Vector *secondVector);

class BallScene;

struct KindTableRecord;

typedef void (BallScene::*BallSceneFn)(s32);

extern BallSceneFn gDrifterVerticalStepAdvanceFuncs[];

extern BallSceneFn gDrifterSlowStepAdvanceFuncs[];

extern BallSceneFn gDrifterStateAdvanceFuncs[];

extern BallSceneFn gDrifterFastStepAdvanceFuncs[];

extern const u8 gDrifterFastNextStep[];

extern const s32 gDrifterNextState[];

extern const u8 gDrifterSlowNextStep[];

extern KindTableRecord gBallSceneRecord;

#define DRIFTER_STATE_TO_RANDOM_STATE 0

#define DRIFTER_HORIZONTAL_STEP_PAUSE 0

// PICK_TARGET picks a random target velocity, LOWER waits the remaining frames and then lowers the velocity.
#define DRIFTER_VERTICAL_STEP_PICK_TARGET 0

#define DRIFTER_VERTICAL_STEP_TO_TARGET 1

#define DRIFTER_HORIZONTAL_STEP_BRAKE 3

#define DRIFTER_VERTICAL_STEP_LOWER 2

typedef struct Drifter {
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
} Drifter;

class BallParticle {
public:
    BallParticle();
    ~BallParticle();

    /* 00 */ Vector mPos;
    /* 10 */ Vector mVelocity;
    /* 20 */ s32 mFramesRemaining;
    /* 24 */ s32 mImageIndex;
    /* 28 */ u8 mIsActive;
    /* 29 */ u8 pad_29[0x3];
};

// Tile kinds of the ball scene: a corner name is the small triangle in that corner of the tile, NOT_ followed by a
// corner is the whole tile without that triangle.
#define TILE_EMPTY 0

#define TILE_SOLID_FULL 1

#define TILE_SOLID_LEFT_HALF 2

#define TILE_SOLID_NOT_BOTTOM_RIGHT 3

#define TILE_SOLID_TOP_LEFT 4

#define TILE_SOLID_NOT_TOP_RIGHT 5

#define TILE_SOLID_BOTTOM_LEFT 6

#define TILE_SOLID_RIGHT_HALF 7

#define TILE_SOLID_TOP_RIGHT 8

#define TILE_SOLID_NOT_BOTTOM_LEFT 9

#define TILE_SOLID_BOTTOM_RIGHT 10

#define TILE_SOLID_NOT_TOP_LEFT 11

#define TILE_PIECE_SPOT 12

#define TILE_FINISH_ROW_EMPTY 13

#define TILE_FINISH_ROW_SOLID_LEFT_HALF 14

#define TILE_FINISH_ROW_SOLID_RIGHT_HALF 15

#define TILE_BLOCKED_FULL 16

#define TILE_BLOCKED_LEFT_HALF 17

#define TILE_BLOCKED_NOT_BOTTOM_RIGHT 18

#define TILE_BLOCKED_TOP_LEFT 19

#define TILE_BLOCKED_NOT_TOP_RIGHT 20

#define TILE_BLOCKED_BOTTOM_LEFT 21

#define TILE_BLOCKED_RIGHT_HALF 22

#define TILE_BLOCKED_TOP_RIGHT 23

#define TILE_BLOCKED_NOT_BOTTOM_LEFT 24

#define TILE_BLOCKED_BOTTOM_RIGHT 25

#define TILE_BLOCKED_NOT_TOP_LEFT 26

#define TILE_FINISH_ROW_BLOCKED_LEFT_HALF 27

#define TILE_FINISH_ROW_BLOCKED_RIGHT_HALF 28

#define BALL_SCENE_STATE_COUNTDOWN 0

#define BALL_SCENE_STATE_FRAMES_REMAINING 1

#define BALL_SCENE_STATE_GOAL_REACHED 2

#define BALL_SCENE_STATE_RESULT_REMAINING 3

#define BALL_SCENE_STATE_FAIL_END_FRAMES 4

#define BALL_SCENE_STATE_AFTER_FAIL 5

#define BALL_SCENE_DECOR_KIND_BY_SIDE 3

// Values of the wall slope of a row in the corridor: the corridor gets narrower or wider on the next row.
#define BALL_SCENE_WALL_SLOPE_NONE 0

#define BALL_SCENE_WALL_SLOPE_NARROWS 1

#define BALL_SCENE_WALL_SLOPE_WIDENS 2

class BallScene : public CameraScene {
public:
    BallScene();
    virtual ~BallScene() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void ResetForStartCode(s32 startCode);
    virtual BOOL TryContinueFrameStart();
    virtual BOOL TryContinueVBlankWrite();
    virtual s32 UpdateOnVBlank();
    void ResetGame();
    void ResetMapPiecesAndDecor();
    void AdvanceFastPauseThenRandomStep(s32 drifterIndex);
    void AdvanceFastSteps(s32 drifterIndex);
    void AdvanceToRandomState(s32 drifterIndex);
    void AdvanceDrifters();
    void ResetDrifters();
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
    void DrawParticles();
    void AdvanceParticles();
    void ClearParticles();
    BOOL IsPointBlocked(PlaneVector *point);
    BOOL TryMarkPieceTouched(PlaneVector *point);
    BOOL IsPointSolid(PlaneVector *point);
    void ResolveContacts();
    void RefreshCameraAndModelMatrix();
    void WriteVisibleTileRows();
    void WriteTileRow(s32 row, s32 half);

    /* 2dda */ u16 mTileKinds[16][368];
    /* 5bdc */ PlaneVector mPos;
    /* 5be8 */ PlaneVector mPrevPos;
    /* 5bf4 */ PlaneVector mStartPos;
    /* 5c00 */ PlaneVector mLastSoundPos;
    /* 5c0c */ s32 mDownTravel;
    /* 5c10 */ s32 mFinishCenterX;
    /* 5c14 */ PlaneVector mVelocity;
    /* 5c20 */ PlaneVector mScrollPos;
    /* 5c2c */ PlaneVector mTouchPos;
    /* 5c38 */ Rotation mRotation;
    /* 5c44 */ Rotation mPrevRotation;
    /* 5c50 */ Vector mUnitVectorY;
    /* 5c60 */ Quaternion mOrientation;
    /* 5c70 */ s32 mRadius;
    /* 5c74 */ ModelFile mSnowmanHeadModelFile;
    /* 5c7c */ ModelRenderDefaultScale mModel;
    /* 5d0c */ NNSG3dResFileHeader *mModelHeader;
    /* 5d10 */ u8 mPointContactNow[32];
    /* 5d30 */ u8 mPointContactAny[32];
    /* 5d50 */ u8 mPointBlocked[32];
    /* 5d70 */ u8 mPieceActive[128];
    /* 5df0 */ PlaneVector mPiecePos[128];
    /* 63f0 */ s32 mPieceIsUpper[128];
    /* 65f0 */ u8 mPieceTouched[128];
    /* 6670 */ u8 mDecorActive[128];
    /* 66f0 */ s32 mDecorKind[128];
    /* 68f0 */ PlaneVector mDecorPos[128];
    /* 6ef0 */ s32 mPieceCycleFrames;
    /* 6ef4 */ s32 mFramesRemaining;
    /* 6ef8 */ s32 mElapsedFrames;
    /* 6efc */ u8 mPieceContact;
    /* 6efd */ u8 mAllPointsBlocked;
    /* 6efe */ u8 mUpperPieceTouched;
    /* 6eff */ u8 pad_6eff[0x1];
    /* 6f00 */ PlaneVector mUpperPiecePos;
    /* 6f0c */ s32 mIsFailed;
    /* 6f10 */ s32 mState;
    /* 6f14 */ u8 mMainOnBottom;
    /* 6f15 */ u8 pad_6f15[0x3];
    /* 6f18 */ s32 mCountdownRemaining;
    /* 6f1c */ s32 mStartY;
    /* 6f20 */ s32 mFinishY;
    /* 6f24 */ s32 mRowCount;
    /* 6f28 */ s32 mEndFrames;
    /* 6f2c */ s32 mResultRemaining;
    /* 6f30 */ BallParticle mParticles[32];
    /* 74b0 */ Drifter mDrifters[50];
};

class Process;

class BallScene;

Process *CreateBallScene(void);
