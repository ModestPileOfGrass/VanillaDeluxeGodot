#pragma once

#include "types.h"
#include "ov023/sanbo.h"

struct TileBoundsRecord;

struct ProcessKindRecord;

extern ProcessKindRecord gFirstFSnakeRecord;

extern ProcessKindRecord gSecondFSnakeRecord;

class FSnake;

extern const s16 gHopVelocityXByFacing[2];

extern const s32 gHopVelocityYByRandomBit[2];

extern const TileBoundsRecord gFSnakeZeroBoundsRecord;

extern const ColliderParams gFSnakeTrailColliderParams;

extern const ColliderParams gFSnakeColliderParams;

// FSnake: f_snake and f_body are the stems of the model and pattern files this object loads (/enemy/f_snake.nsbmd,
// f_snake.nsbtp, f_body.nsbmd, f_body.nsbtp).
class FSnake : public ReactiveObject {
public:
    FSnake() {}
    virtual ~FSnake() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual void NudgeUpLight();
    virtual void StartDefeatedFlight(s32 horizontalVelocity, s32 verticalVelocity, s32 verticalAcceleration,
                                     u8 unreadStoredByte);
    virtual void StartDefeatedFlightWithSound(s32 horizontalVelocity, s32 verticalVelocity, s32 verticalAcceleration);
    BOOL AdvanceDefeatedFall(s32 funcArgument);
    BOOL AdvanceHoldThenHop(s32 funcArgument);
    BOOL AdvanceHop(s32 funcArgument);
    void UpdateRotationToNearest();
    void DrawTrail();
    void RemoveTrailCollidersWrapper();
    void ResetTrailColliderContacts();
    void UpdateTrail();
    void RemoveTrailColliders();
    void InitTrail();
    void ResetPointHistory();
    void AdvanceCurrentFunc(s32 funcArgument);
    BOOL SetCurrentFunc(FSnakeFn newFunc, s32 funcArgument);

    /* 3f4 */ ModelRender mFSnakeNsbmd;
    /* 484 */ ModelRender mFBodyNsbmd;
    /* 514 */ AnimationHolderBase mFSnakeNsbtp;
    /* 52c */ u8 pad_52c[0x534 - 0x52c];
    /* 534 */ AnimationHolderBase mFBodyNsbtp;
    /* 54c */ u8 pad_54c[0x554 - 0x54c];
    /* 554 */ FSnakeFn mCurrentFunc;
    /* 55c */ Collider mTrailColliders[4];
    /* 81c */ PlaneVector mTrailPoints[4];
// ring of 64 points, one written per call at mHistoryIndex & 63
    /* 84c */ PlaneVector mPointHistory[64];
    /* b4c */ s8 mCurrentFuncStep;
// counts down from 16 in AdvanceHoldThenHop
    /* b4d */ u8 mHoldTimer;
    /* b4e */ u8 mHistoryIndex;
// counts calls up; its low three bits are the pattern frame of both pattern holders
    /* b4f */ u8 mPatternFrames;
};

class Process;

BOOL LoadFSnakeFiles(void);

Process *CreateFSnake(void);

Process *CreateSecondFSnake(void);
