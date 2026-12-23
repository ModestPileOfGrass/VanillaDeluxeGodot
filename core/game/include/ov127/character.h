#pragma once

#include "types.h"
#include "ov127/floater.h"

class AnimationFile;
class ModelFile;

class Character;

typedef void (Character::*CharacterFn)();

class Character : public ContactTarget {
public:
    Character();
    ~Character();
    virtual Vector *GetPosition();
    virtual Vector *GetVelocity();
    virtual BOOL IsContactable();
    void RefreshModelMatrix();
    void AdvanceFallOut();
    void StartFallOut();
    void AdvanceHurtTimer();
    void StartHurtWithPush();
    void AdvanceFallingMove();
    void StartFallingMove();
    void AdvanceLowerOffscreen();
    void StartLowerOffscreen();
    void StartRisingMoveWithSound();
    void AdvanceRisingMove();
    void StartRisingMove();
    void AdvanceLaunchAfterTimer();
    void StartLaunchAfterTimer(s16 launchFrameCount);
    void AdvanceHidden();
    void StartHidden();
    void AdvanceHiddenTimerThenAppear();
    void StartHiddenTimer();
    BOOL TryInitModelAndAnimation();
    void DrawModelAndIndicator();
    void AdvanceHandlerAndMove();
    BOOL TryInitCharacters(s32 count);

    /* 18 */ Vector mPos;
    /* 28 */ Vector mVelocity;
    /* 38 */ Rotation mRotation;
    /* 44 */ s16 mTimer;
    /* 46 */ u8 pad_46[0x1];
    /* 47 */ u8 mIsVisible;
    /* 48 */ s16 mScreenPosX;
    /* 4a */ s16 mScreenPosY;
    /* 4c */ CharacterFn mHandlerFunc;
    /* 54 */ s32 mAnimationIndex;
    /* 58 */ u8 pad_58[0x4];
    /* 5c */ ModelRenderDefaultScaleAnimation mModelAndAnimation;
    /* 108 */ u8 pad_108[0x8];
};

extern Character *gCharacterArray;

typedef struct StartEntry {
    /* 00 */ s32 mLaunchFrameCounts;
    /* 04 */ s32 mPosX;
    /* 08 */ s32 mVelocityXFactor;
} StartEntry;

extern const StartEntry gStartTable[][3];
extern const Vec3 gModelDrawScale;
extern u32 gStartCount;
extern s32 gCharacterFallsRemaining;
extern s32 gUnreadResetValue;
extern u16 gCurrentCameraIndex;

void ResetCharactersAndSpeeds(s32 startCount, s32 startTableIndex);
void HideIndicator();
void ShowIndicator();

BOOL IsEveryCharacterHidden();

void StartLowerCharactersOffscreen();
void PlaceCharactersFromStartTable();

struct NNSG3dResFileHeader;

extern NNSG3dResFileHeader **gAnimationTable[];
extern s32 gStartVelocityXFactor;
extern s32 gLaunchVelocityXPerPixel;
extern u8 gIsIndicatorShown;
extern u16 gIndicatorAngle;
extern s32 gStartTableIndex;
extern NNSG3dResFileHeader *gAlternateJumpAnimation;
extern NNSG3dResFileHeader *gWjmpAnimation;
extern s32 gCharacterTotal;
extern NNSG3dResFileHeader *gJumpAnimation;
extern NNSG3dResFileHeader *gStruggleAnimation;
extern NNSG3dResFileHeader *gSdownAnimation;
extern NNSG3dResFileHeader *gRollJumpAnimation;
extern s32 gLaunchVelocityY;
extern s32 gRequestLaunchVelocityY;
extern s32 gMaxFallVelocityY;
extern s32 gFallGravity;
extern ModelFile gModelFile;
extern AnimationFile gJumpAnimationFile;
extern AnimationFile gAlternateJumpAnimationFile;
extern AnimationFile gRollJumpAnimationFile;
extern AnimationFile gWjmpAnimationFile;
extern AnimationFile gSdownAnimationFile;
extern AnimationFile gStruggleAnimationFile;
