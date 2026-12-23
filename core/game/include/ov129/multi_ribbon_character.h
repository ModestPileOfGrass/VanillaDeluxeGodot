#pragma once

#include "types.h"
#include "ov130/model_render_default_scale.h"
#include "ov127/mic_sampling.h"

class PlaneVector;

struct NNSG3dResFileHeader;

class MultiRibbonCharacter;

typedef void (MultiRibbonCharacter::*MultiRibbonCharacterFn)();

class MultiRibbonCharacter : public RibbonTarget {
public:
    MultiRibbonCharacter();
    ~MultiRibbonCharacter();
    virtual Vector *GetPosition();
    virtual Vector *GetPrevPosition();
    virtual Vector *GetVelocity();
    virtual BOOL IsCrossable();
    void ClearPosY();
    BOOL TryInitModelAndAnimation();
    void DrawModelIfVisible();
    PlaneVector ComputeScreenPos();
    void RefreshModelMatrix();
    void AdvanceHandlerAndMove();
    void AdvanceVelocityAndPosition();
    void ResetIfPastYLimits();
    void ResetToStart();
    void StartLaunchUpThenReset();
    void AdvanceRisingMoveWithFrameSounds();
    void StartImpulseMoveWithEmitters();
    void AdvanceRisingMove();
    void StartImpulseMove();
    void StartLaunchAlternatingSide();
    void AdvanceTimerThenLaunchAtRandomX();
    void StartTimerBeforeLaunchAtRandomX();
    void AdvanceFallOut();
    void StartFallOut();
    void AdvanceFallingMove();
    void StartFallingMove();
    void AdvanceTimerThenShowAndLaunch();
    void StartTimerBeforeShowAndLaunch(s16 frameCount);
    void StartIdOffsetSoundForLocalPlayer(s32 soundId, s32 centerOffset);
    void StartSoundForLocalPlayer(s32 soundId, s32 centerOffset);
    void StartSoundBySideForLocalPlayer();
    void RefreshSpeedsAddingToSquared(s32 squaredIncrease);
    void RefreshSpeedsFromSquared(s32 speedSquared);
    BOOL TryInitArray(s32 objectCount);
    static MultiRibbonCharacterFn ClearPosYFunc();  // PORT: by value, was a reference to a temporary
    static MultiRibbonCharacterFn ClearPosY2Func();  // PORT: by value, was a reference to a temporary
    static MultiRibbonCharacterFn ClearPosY3Func();  // PORT: by value, was a reference to a temporary
    static MultiRibbonCharacterFn HandlerForGroup1(s32 use);  // PORT: by value, was a reference to a temporary
    MultiRibbonCharacterFn HandlerFor(s32 use);  // PORT: by value, was a reference to a temporary

    /* 20 */ Vector mPos;
    /* 30 */ Vector mPrevPos;
    /* 40 */ Vector mVelocity;
    /* 50 */ s32 mVelocityYLimit;
    /* 54 */ u8 pad_54[0x4];
    /* 58 */ s32 mLaunchSpeedY;
    /* 5c */ s32 mMaxSpeedY;
    /* 60 */ s32 mLaunchSpeedX;
    /* 64 */ s32 mSpeedSquared;
    /* 68 */ s32 mGravity;
    /* 6c */ s32 mUnk_6c;
    /* 70 */ Rotation mRotation;
    /* 7c */ s16 mScreenPosX;
    /* 7e */ s16 mScreenPosY;
    /* 80 */ u32 mObjectId;
    /* 84 */ s32 mAnimationIndex;
    /* 88 */ s32 mEdgeContactCount;
    /* 8c */ s32 mUnk_8c;
    /* 90 */ s16 mTimer;
    /* 92 */ s16 mVisible;
    /* 94 */ MultiRibbonCharacterFn mHandlerFunc;
    /* 9c */ ModelRenderDefaultScaleAnimation mModelAndAnimation;
};

extern NNSG3dResFileHeader **gObjectAnimationRefs[];

void ResetEachObjectAndCounters(s32 roundIndex);

void AdvanceEachObject();

void WriteLightsAndDrawEachObject();

void StartSpreadLaunchTimers();

void AddObjectAndStartTimer();

void StartEachObjectLaunchUp();

BOOL DoesEveryObjectHaveClearPosYHandler();
