#pragma once

#include "types.h"
#include "ov127/floater.h"

class PlaneVector;

void RefreshLaunchAndGravity(s32 speedScale);

void DrawCharacters(void);

void AdvanceCharactersAndContacts(void);

void ResetCharacters(void);

void HideLocalCharacterIndicator(void);

void ShowLocalCharacterIndicator(void);

BOOL DoAllCharactersHidden(void);

struct ReferenceCountedFile;

class MultiCharacter;

typedef void (MultiCharacter::*MultiCharacterFn)();

class MultiCharacter : public ContactTarget {
public:
    virtual Vector *GetPosition();
    virtual Vector *GetVelocity();
    virtual BOOL IsContactable();
    virtual s32 GetPlayerIndex();
    MultiCharacter();
    ~MultiCharacter();
    PlaneVector ComputeScreenPos();
    void RefreshModelMatrix();
    void DrawModelAndIndicator();
    void AdvanceHandlerAndMove();
    void AdvanceFallOutThenRestart();
    void StartFallOutLaunched();
    void AdvanceTimerThenRestart();
    void StartFallOutWithTimer();
    void StartHurtInPlace();
    void StartRequestedLaunch();
    void AdvanceHurtTimer();
    void StartHurtWithPush();
    void AdvanceFallingMove();
    void StartFallingMove();
    void AdvanceLowerOffscreen();
    void StartLowerOffscreen();
    void AdvanceRiseOffscreen();
    void StartRiseOffscreen();
    void StartRisingMoveWithSound();
    void AdvanceRisingMove();
    void StartRisingMove();
    void AdvanceLaunchAfterTimer();
    void StartLaunchAfterTimer(s32 timer);
    void AdvanceHidden();
    void StartHidden();
    void AdvanceHiddenTimerThenAppear();
    void StartHiddenTimer();
    BOOL TryInitModelAndAnimation(s32 playerIndex);
    BOOL TryInitCharacters(s32 playerCount);
    static MultiCharacterFn AdvanceLowerOffscreenFunc();  // PORT: by value, was a reference to a temporary

    /* 18 */ Vector mPos;
    /* 28 */ Vector mVelocity;
    /* 38 */ Rotation mRotation;
    /* 44 */ s16 mTimer;
    /* 46 */ u8 pad_46[0x1];
    /* 47 */ u8 mIsVisible;
    /* 48 */ s16 mScreenPosX;
    /* 4a */ s16 mScreenPosY;
    /* 4c */ MultiCharacterFn mHandlerFunc;
    /* 54 */ ReferenceCountedFile *mModelFile;
    /* 58 */ s32 mPlayerIndex;
    /* 5c */ s32 mAnimationIndex;
    /* 60 */ u8 pad_60[0x4];
    /* 64 */ ModelRenderDefaultScaleAnimation mModelAndAnimation;
    /* 110 */ u8 pad_110[0x8];
};

extern s32 gStartPosXForSix[];

extern s32 gStartPosXByCount[][4];

extern const s32 gCharacterPlayerIndicesForTwo[];

extern const s32 gCharacterPlayerIndices[];

extern const Vec3 gCharacterDrawScale;

extern u16 gAmbientColorSecondCamera;

extern u16 gAmbientColorFirstCamera;

extern const s32 *gCurrentCharacterPlayerIndices;

extern s32 gFallsRemaining;

extern s32 gContactTargetCount;

void StartRiseOrLowerCharactersOffscreen(u8 *riseFlags);

void PlaceCharactersAndStartLaunch(void);

struct NNSG3dResFileHeader;

extern NNSG3dResFileHeader **gCharacterAnmTable[];

struct ReferenceCountedFile;

NNSG3dResFileHeader *AcquireFileHeader(ReferenceCountedFile *referenceCountedFile);

NNSG3dResFileHeader *AcquireFileHeaderWithResSetup(ReferenceCountedFile *referenceCountedFile);
