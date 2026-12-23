#include "main/file_ids.h"
#include "fixed12.h"
#include "ov127/character.h"
#include "main/slot_players.h"
#include "ov130/mgvs_sound_ids.h"
#include "ov127/floater.h"
#include "types.h"
#include "main/touch_record.h"
#include "autoload_3/scratch_matrix.h"
#include "main/end_fade_process.h"
#include "main/kind_overlays.h"
#include "main/main_oam_entries.h"
#include "autoload_2/vector_arithmetic.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/file_slot.h"
#include "main/line_rider.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "main/common.h"
#include "ov127/scene.h"
#include "ov127/matrix_entry.h"
#include "ov127/dealer.h"
#include "ov127/fall_marker.h"
#include "model_set_and_texture_getters.h"
#include "billboard_opcodes_and_draw_setup.h"
#include "animation_object_calc.h"
#include "fixed_vector_math_3.h"
#include "timing.h"
#include "ov127/fall_out_marker_indicator_entries.h"

static inline BOOL IsEqual(u16 value, s32 expected) {
    return value == expected;
}

static inline void AddVector(Vector *target, Vec3 *delta) {
    VEC_Add(target, delta, target);
}

static inline s32 GetAbsoluteValue(s32 value) {
    if (value < 0) {
        value = -value;
    }
    return value;
}

static inline s32 ComputeAbsoluteInt(s32 value) {
    return value < 0 ? -value : value;
}

static inline u8 GetTouchRowByIndex(u8 touchIndex) {
    return gTouchRecords[touchIndex].mY;
}

AnimationFile gJumpAnimationFile(0xd305);

Character::Character() {}

Character::~Character() {
    ReleaseFileReference(&gModelFile);
    ReleaseFileReference(&gJumpAnimationFile);
    ReleaseFileReference(&gAlternateJumpAnimationFile);
    ReleaseFileReference(&gRollJumpAnimationFile);
    ReleaseFileReference(&gWjmpAnimationFile);
    ReleaseFileReference(&gSdownAnimationFile);
    ReleaseFileReference(&gStruggleAnimationFile);
    gJumpAnimation = NULL;
    gAlternateJumpAnimation = NULL;
    gWjmpAnimation = NULL;
    gSdownAnimation = NULL;
    gStruggleAnimation = NULL;
}

BOOL Character::TryInitModelAndAnimation() {
    NNSG3dResFileHeader *modelHeader = AcquireFileHeaderWithResSetup(&gModelFile);
    gJumpAnimation = AcquireFileHeader(&gJumpAnimationFile);
    gAlternateJumpAnimation = AcquireFileHeader(&gAlternateJumpAnimationFile);
    gRollJumpAnimation = AcquireFileHeader(&gRollJumpAnimationFile);
    gWjmpAnimation = AcquireFileHeader(&gWjmpAnimationFile);
    gSdownAnimation = AcquireFileHeader(&gSdownAnimationFile);
    gStruggleAnimation = AcquireFileHeader(&gStruggleAnimationFile);
    if (!mModelAndAnimation.TryInitModelAndAnm(modelHeader, gJumpAnimation, 0, 0, 0)) {
        return FALSE;
    }
    mAnimationIndex = 0;
    if (gSceneFirstCamera != NULL) {
        gSceneFirstCamera->ProjectToScreen(&mPos, &mScreenPosX);
    }
    if (IsEqual(gEndFadeProcess->mKindNumber, 0x15a)) {
        NNS_G3dMdlSetMdlDiffAll(mModelAndAnimation.mModelResource, 0x7fff);
        NNS_G3dMdlSetMdlAmbAll(mModelAndAnimation.mModelResource, 0x210);
    }
    mModelAndAnimation.StartAnm(gJumpAnimation, 0, 0x40000000, 0x800, 0);
    StartHidden();
    return TRUE;
}

NNSG3dResFileHeader **gAnimationTable[3] = {&gJumpAnimation, &gAlternateJumpAnimation, &gWjmpAnimation};
Character *gCharacterArray;
AnimationFile gAlternateJumpAnimationFile(0xd300);
AnimationFile gRollJumpAnimationFile(0xd308);
AnimationFile gWjmpAnimationFile(0xd30f);
AnimationFile gSdownAnimationFile(0xd30a);
s32 gMaxFallVelocityY = -0x2400;
s32 gUnreadResetValue;
NNSG3dResFileHeader *gSdownAnimation;
AnimationFile gStruggleAnimationFile(0xd30b);
s32 gFallGravity = 0xe0;
NNSG3dResFileHeader *gRollJumpAnimation;
ModelFile gModelFile(FILE_MARIO_MODEL_MG_MARIO_MODEL_MG_NSBMD);
NNSG3dResFileHeader *gWjmpAnimation;
s32 gCharacterTotal;
u16 gIndicatorAngle;
s32 gLaunchVelocityXPerPixel = 0x200;
NNSG3dResFileHeader *gJumpAnimation;
const StartEntry gStartTable[15][3] = {{{0, 0, 0}, {0x80, -0x20000, -0x1000}, {0x100, 0x20000, 0x1000}},
                                       {{0, 0, 0x1000}, {0x40, 0x18000, 0}, {0x80, 0x30000, -0x1000}},
                                       {{0, -0x20000, 0x1000}, {0x20, -0x10000, 0x800}, {0x40, 0, 0}},
                                       {{0, 0, 0}, {0, -0xc000, -0x1000}, {0, -0x18000, -0x2000}},
                                       {{0, -0x10000, -0x800}, {0, 0x10000, 0x800}, {0, 0, 0}},
                                       {{0, -0x40000, -0x800}, {0, 0, -0x800}, {0, 0x40000, 0x800}},
                                       {{0, 0, 0}, {0x20, -0x20000, 0x800}, {0x40, -0x40000, 0x1000}},
                                       {{0, -0x20000, 0x1000}, {0x20, -0x10000, 0x800}, {0x40, 0, 0}},
                                       {{0, 0, 0}, {0, -0xc000, -0x1000}, {0, -0x18000, -0x2000}},
                                       {{0, -0x10000, -0x800}, {0, 0x10000, 0x800}, {0, 0, 0}},
                                       {{0, 0, 0}, {0, -0x20000, -0x1000}, {0, 0x20000, 0x1000}},
                                       {{0, 0, 0}, {0, -0x18000, 0}, {0, -0x30000, 0}},
                                       {{0, 0, 0}, {0x60, -0x20000, -0x800}, {0x60, 0x20000, 0x800}},
                                       {{0, -0x5c000, 0}, {0x40, 0x5c000, 0}, {0x80, -0x5c000, 0}},
                                       {{0, -0x20000, -0x1000}, {0, 0x20000, 0x1000}, {0x30, 0, 0}}};
const Vec3 gModelDrawScale = {0x2000, 0x2000, 0x2000};
s32 gCharacterFallsRemaining;
u8 gIsIndicatorShown;
NNSG3dResFileHeader *gAlternateJumpAnimation;
u32 gStartCount;

void Character::StartHiddenTimer() {
    mTimer = FRAMES_PER_SECOND;
    mPos.y = 0x100000;
    mVelocity.y = 0;
    mModelAndAnimation.StartAnm(gWjmpAnimation, 0, 0x40000000, 0x800, 0);
    mHandlerFunc = &Character::AdvanceHiddenTimerThenAppear;
}

void Character::AdvanceHiddenTimerThenAppear() {
    s32 velocityPerPixel;
    s32 randomOffset;
    mTimer = mTimer - 1;
    if (mTimer != 0) {
        mPos.y = 0x100000;
        mVelocity.y = 0;
        return;
    }
    mPos.y = 0x100000;
    mPos.x = (AdvanceRandomAndSetCallerShifted() - 0x800) * 192;
    mVelocity.y = 0;
    velocityPerPixel = gLaunchVelocityXPerPixel;
    randomOffset = (AdvanceRandomAndSetCallerShifted() - 0x800);
    mVelocity.x = ((s64) (velocityPerPixel = (s32) velocityPerPixel) * (randomOffset << 1) + 0x800 >> 12);
    mModelAndAnimation.StartAnm(gWjmpAnimation, 0, 0x40000000, 0x800, 0);
    StartFallingMove();
}

void Character::StartHidden() {
    mIsVisible = 0;
    mPos.y = 0;
    mHandlerFunc = &Character::AdvanceHidden;
}

void Character::AdvanceHidden() {
    mPos.y = 0;
}

void Character::StartLaunchAfterTimer(s16 launchFrameCount) {
    mTimer = launchFrameCount;
    mHandlerFunc = &Character::AdvanceLaunchAfterTimer;
}

void Character::AdvanceLaunchAfterTimer() {
    if (!ApproachTargetValueHalfword(&mTimer, 0, 1)) {
        mPos.y = 0;
        return;
    }
    mIsVisible = 1;
    mPos.y = 0;
    mVelocity.x = mVelocity.x << 1;
    mVelocity.y = gLaunchVelocityY;
    mRequestCode = 0;
    StartRisingMoveWithSound();
}

void Character::StartRisingMove() {
    mHandlerFunc = &Character::AdvanceRisingMove;
}

void Character::AdvanceRisingMove() {
    if (mVelocity.y < 0) {
        StartFallingMove();
        AdvanceFallingMove();
        return;
    }
    if (mModelAndAnimation.mAnimationResource == GetFileEntryByIndex(gRollJumpAnimationFile.mData, 0)) {
        if (mModelAndAnimation.mFrameIndexCounter.DoesStepPassFrame(12) ||
            mModelAndAnimation.mFrameIndexCounter.DoesStepPassFrame(24)) {
            StartSoundWithPanFromFixedX(NCS_SE_MGS_MJUMP1, mPos.x + 0x80000);
        }
    }
    if (mPos.x < -0x6c000 && mVelocity.x < 0) {
        mVelocity.x = -MUL_FIXED12_ROUNDED(mVelocity.x, 0xd00);
        if (mVelocity.y > 0) {
            mAnimationIndex = 2;
            mModelAndAnimation.StartAnm(*gAnimationTable[mAnimationIndex], 0, 0x40000000, 0x800, 0);
            mModelAndAnimation.mFrameIndexCounter.mFramePosition = 0;
            StartSoundSeqWithPanFromX(0, mAnimationIndex, mPos.x);
        }
    } else if (mPos.x > 0x6c000 && mVelocity.x > 0) {
        mVelocity.x = -MUL_FIXED12_ROUNDED(mVelocity.x, 0xd00);
        if (mVelocity.y > 0) {
            mAnimationIndex = 2;
            mModelAndAnimation.StartAnm(*gAnimationTable[mAnimationIndex], 0, 0x40000000, 0x800, 0);
            mModelAndAnimation.mFrameIndexCounter.mFramePosition = 0;
            StartSoundSeqWithPanFromX(0, mAnimationIndex, mPos.x);
        }
    } else if (mRequestCode == CONTACT_TARGET_REQUEST_RISE_WITH_SOUND) {
        mRequestCode = 0;
        mVelocity.y = gRequestLaunchVelocityY;
        StartRisingMoveWithSound();
        return;
    } else if (mRequestCode == CONTACT_TARGET_REQUEST_HURT_WITH_PUSH) {
        mRequestCode = 0;
        StartHurtWithPush();
        return;
    }
    if (mVelocity.x > 0) {
        ApproachTargetAngleByDivisorNoMin(&mRotation.mAngleY, 0x2800, 2, 0x1000);
    } else {
        ApproachTargetAngleByDivisorNoMin(&mRotation.mAngleY, -0x2800, 2, 0x1000);
    }
}

void Character::StartRisingMoveWithSound() {
    mModelAndAnimation.StartAnm(gRollJumpAnimation, 0, 0x40000000, 0x800, 0);
    mModelAndAnimation.mFrameIndexCounter.mFramePosition = 0;
    if (mHandlerFunc == &Character::AdvanceLaunchAfterTimer) {
        StartSoundWithPanFromFixedX(NCS_SE_MGH_YAHHA, mScreenPosX << 12);
    } else {
        StartSoundSeqWithPanFromX(0, 4, mPos.x);
    }
    StartSoundWithPanFromFixedX(NCS_SE_MGS_MJUMP1, mScreenPosX << 12);
    mHandlerFunc = &Character::AdvanceRisingMove;
}

s32 gRequestLaunchVelocityY = 0x5000;

void Character::StartLowerOffscreen() {
    if (mHandlerFunc == &Character::AdvanceHiddenTimerThenAppear) {
        mVelocity.y = 0;
        StartHidden();
    } else {
        mVelocity.x = 0;
        mVelocity.y = 0x2000;
        StartSound2(NCS_SE_MGS_MVFALL1);
        mModelAndAnimation.StartAnm(gStruggleAnimation, 0, 0, 0x800, 0);
        mModelAndAnimation.mFrameIndexCounter.mFramePosition = 0;
        mHandlerFunc = &Character::AdvanceLowerOffscreen;
    }
}

void Character::AdvanceLowerOffscreen() {
    if (mPos.y < -0x120000) {
        mVelocity.y = 0;
        StartHidden();
    }
}

void Character::StartFallingMove() {
    mHandlerFunc = &Character::AdvanceFallingMove;
}

void Character::AdvanceFallingMove() {
    BOOL hasNewPress;
    s32 horizontalOffset;
    u16 requestCode = mRequestCode;
    u8 touchX;
    u8 touchRowCopy;
    u8 touchIndex;
    u8 touchRow;
    s32 adjustedRow;
    s32 screenRow;
    if (requestCode == CONTACT_TARGET_REQUEST_RISE_WITH_SOUND) {
        mRequestCode = 0;
        mVelocity.y = gRequestLaunchVelocityY;
        if (mAnimationIndex != 0) {
            mAnimationIndex = 0;
        } else {
            mAnimationIndex = 1;
        }
        StartRisingMoveWithSound();
        return;
    }
    if (requestCode == CONTACT_TARGET_REQUEST_HURT_WITH_PUSH) {
        mRequestCode = 0;
        StartHurtWithPush();
        return;
    }
    hasNewPress = FALSE;
    touchIndex = gTouchRecordIndex;
    if (gTouchRecords[touchIndex].mDown != 0) {
        if (gTouchRecords[touchIndex].mDownChanged != 0) {
            hasNewPress = TRUE;
        }
    }
    if (hasNewPress != 0) {
        screenRow = mScreenPosY;
        touchX = gTouchRecords[touchIndex].mX;
        touchRow = gTouchRecords[touchIndex].mY;
        horizontalOffset = mScreenPosX;
        horizontalOffset = (u32) horizontalOffset;
        horizontalOffset -= touchX;
        touchRowCopy = touchRow;
        adjustedRow = screenRow - 32;
        if (ComputeAbsoluteInt(horizontalOffset) < 24 && GetAbsoluteValue(adjustedRow - touchRowCopy) < 38 &&
            screenRow < 188) {
            HideIndicator();
            Vector penPos(touchX - 128 << 12, -touchRowCopy << 12, 0);
            mVelocity.y = gLaunchVelocityY;
            mVelocity.x = gLaunchVelocityXPerPixel * horizontalOffset;
            if (mAnimationIndex != 0) {
                mAnimationIndex = 0;
            } else {
                mAnimationIndex = 1;
            }
            mModelAndAnimation.StartAnm(*gAnimationTable[mAnimationIndex], 0, 0x40000000, 0x800, 0);
            mModelAndAnimation.mFrameIndexCounter.mFramePosition = 0;
            {
                Vector emitterPos(mPos.x, mPos.y, mPos.z);
                CreateEmitterAt(0, &emitterPos);
            }
            {
                Vector penEmitterPos(penPos.x, penPos.y, penPos.z);
                CreateEmitterAt(1, &penEmitterPos);
            }
            {
                Vector d(penPos.x, penPos.y, penPos.z);
                CreateEmitterAt(2, &d);
            }
            StartSoundSeqWithPanFromX(0, mAnimationIndex, mPos.x);
            StartSoundWithPanFromFixedX(NCS_SE_MGS_MPUSH, mScreenPosX << 12);
            StartRisingMove();
        }
    }
    if (mScreenPosY > 188) {
        StartFallOut();
        return;
    }
    if (mPos.x < -0x6c000 && mVelocity.x < 0) {
        mVelocity.x = -MUL_FIXED12_ROUNDED(mVelocity.x, 0xd00);
        if (mVelocity.y > 0) {
            mAnimationIndex = 2;
            mModelAndAnimation.StartAnm(*gAnimationTable[mAnimationIndex], 0, 0x40000000, 0x800, 0);
            mModelAndAnimation.mFrameIndexCounter.mFramePosition = 0;
            StartSoundSeqWithPanFromX(0, mAnimationIndex, mPos.x);
        }
    } else if (mPos.x > 0x6c000 && mVelocity.x > 0) {
        mVelocity.x = -MUL_FIXED12_ROUNDED(mVelocity.x, 0xd00);
        if (mVelocity.y > 0) {
            mAnimationIndex = 2;
            mModelAndAnimation.StartAnm(*gAnimationTable[mAnimationIndex], 0, 0x40000000, 0x800, 0);
            mModelAndAnimation.mFrameIndexCounter.mFramePosition = 0;
            StartSoundSeqWithPanFromX(0, mAnimationIndex, mPos.x);
        }
    }
    if (mVelocity.x > 0) {
        ApproachTargetAngleByDivisorNoMin(&mRotation.mAngleY, 0x2800, 2, 0x1000);
    } else {
        ApproachTargetAngleByDivisorNoMin(&mRotation.mAngleY, -0x2800, 2, 0x1000);
    }
}

void Character::StartHurtWithPush() {
    Vector offsetFromContact = ComputeVectorDifference(mPos, mContactPos);
    if (offsetFromContact.TryNormalize() != 0) {
        mVelocity.x = offsetFromContact.x;
        mVelocity.y = offsetFromContact.y;
        mVelocity.z = offsetFromContact.z;
    } else {
        mVelocity.x = -mVelocity.x;
        mVelocity.y = -mVelocity.y;
    }
    mModelAndAnimation.StartAnm(gSdownAnimation, 0, 0x40000000, 0x800, 0);
    mModelAndAnimation.mFrameIndexCounter.mFramePosition = 0;
    StartSoundSeqWithPanFromX(0, 6, mPos.x);
    mTimer = 32;
    mHandlerFunc = &Character::AdvanceHurtTimer;
}

void Character::AdvanceHurtTimer() {
    BOOL hasNewPress = FALSE;
    u8 touchIndex = gTouchRecordIndex;
    if (gTouchRecords[touchIndex].mDown != 0) {
        if (gTouchRecords[touchIndex].mDownChanged != 0) {
            hasNewPress = TRUE;
        }
    }
    if (hasNewPress != 0) {
        u8 touchRow = GetTouchRowByIndex(touchIndex);
        s32 adjustedRow = mScreenPosY - 32;
        if (GetAbsoluteValue(mScreenPosX - gTouchRecords[touchIndex].mX) < 24 &&
            GetAbsoluteValue(adjustedRow - touchRow) < 38) {
            ApproachTargetValueHalfword(&mTimer, 0, 8);
        }
    }
    {
        s32 clampedHorizontal = mPos.x;
        if (clampedHorizontal < -0x6c000) {
            clampedHorizontal = -0x6c000;
        } else if (clampedHorizontal > 0x6c000) {
            clampedHorizontal = 0x6c000;
        }
        mPos.x = clampedHorizontal;
    }
    if (mRequestCode == CONTACT_TARGET_REQUEST_RISE_WITH_SOUND) {
        mRequestCode = 0;
        mVelocity.y = gRequestLaunchVelocityY;
        StartRisingMoveWithSound();
    } else if (ApproachTargetValueHalfword(&mTimer, 0, 1)) {
        mRequestCode = 0;
        if (mVelocity.y > 0) {
            StartRisingMove();
            AdvanceRisingMove();
        } else {
            StartFallingMove();
            AdvanceFallingMove();
        }
    } else if (mScreenPosY >= 188) {
        StartFallOut();
    }
}

void Character::StartFallOut() {
    if (gCharacterFallsRemaining > 1) {
        StartSound2(NCS_SE_MGS_MVFALL2);
    } else {
        StartSound2(NCS_SE_MGS_MVFALL1);
    }
    mModelAndAnimation.StartAnm(gStruggleAnimation, 0, 0, 0x800, 0);
    mTimer = 40;
    mHandlerFunc = &Character::AdvanceFallOut;
}

s32 gLaunchVelocityY = 0x4c00;

void Character::AdvanceFallOut() {
    mTimer = mTimer - 1;
    if (mTimer == 0) {
        ApproachTargetValue(&gCharacterFallsRemaining, 0, 1);
        StartSound2(NCS_SE_MGM_HERU_MARIO);
        AddFallMarker(mScreenPosX, 192);
        StartHiddenTimer();
    } else {
        mVelocity.x = MUL_FIXED12_ROUNDED(mVelocity.x, 0xc00);
        if (mPos.x < -0x6c000) {
            mPos.x = -0x6c000;
        } else if (mPos.x > 0x6c000) {
            mPos.x = 0x6c000;
        }
    }
}

void Character::AdvanceHandlerAndMove() {
    ApproachTargetValue(&mVelocity.y, gMaxFallVelocityY, gFallGravity);
    AddVector(&mPos, &mVelocity);
    (this->*mHandlerFunc)();
    gSceneFirstCamera->ProjectToScreen(&mPos, &mScreenPosX);
    RefreshModelMatrix();
    mModelAndAnimation.mFrameIndexCounter.AdvanceFrame();
}

void Character::DrawModelAndIndicator() {
    s16 screenPos[2];
    s32 horizontalScale;
    s32 verticalScale;
    if (mIsVisible == 0) {
        return;
    }
    if (gIsIndicatorShown != 0) {
        gSceneCurrentCamera->ProjectToScreen(&mPos, screenPos);
        screenPos[1] = screenPos[1] - ((FX_SinIdx(gIndicatorAngle) * 4 + 0x30000) >> 12);
        horizontalScale = FX_Inv((FX_SinIdx(gIndicatorAngle) >> 2) + 0x1000);
        verticalScale = -FX_Inv((FX_CosIdx(gIndicatorAngle) >> 2) + 0x1000);
        if (gCurrentCameraIndex == 1) {
            screenPos[1] = screenPos[1] - (GetScreenGap() + 192);
        }
        s32 matrix[4] = {0, 0, 0, 0};
        matrix[0] = horizontalScale;
        matrix[3] = verticalScale;
        DrawMatrixEntryOnBoth(gIndicatorEntry, screenPos[0], screenPos[1], -1, -1, matrix);
    }
    mModelAndAnimation.DrawWithScale(&gModelDrawScale);
}

void Character::RefreshModelMatrix() {
    WriteTranslationMatrix(&gScratchMatrix, mPos.x, mPos.y, mPos.z);
    ConcatRotationMatrixY(&gScratchMatrix, mRotation.mAngleY);
    mModelAndAnimation.mDrawMatrix = gScratchMatrix;
}

Vector *Character::GetPosition() {
    return &mPos;
}

Vector *Character::GetVelocity() {
    return &mVelocity;
}

BOOL Character::IsContactable() {
    return mHandlerFunc != &Character::AdvanceHidden && mHandlerFunc != &Character::AdvanceLaunchAfterTimer;
}

NNSG3dResFileHeader *gStruggleAnimation;
s32 gStartTableIndex;

BOOL Character::TryInitCharacters(s32 count) {
    s32 i;
    Character *character;
    gCharacterArray = this;
    gCharacterTotal = count;
    gCharacterFallsRemaining = count;
    for (i = 0; i < gCharacterTotal; i++) {
        if (!gCharacterArray[i].TryInitModelAndAnimation()) {
            return FALSE;
        }
        gCharacterArray[i].StartHidden();
        gCharacterArray[i].RefreshModelMatrix();
        character = &gCharacterArray[i];
        if (i < 4) {
            gContactTargets[i] = character;
        }
        gContactTargetCount++;
    }
    gMaxFallVelocityY = -0x1e00;
    return TRUE;
}

void PlaceCharactersFromStartTable() {
    s32 i;
    for (i = 0; i < gCharacterTotal; i++) {
        StartEntry &entry = (StartEntry &) gStartTable[gStartTableIndex][i];
        gCharacterArray[i].StartLaunchAfterTimer(gStartTable[gStartTableIndex][i].mLaunchFrameCounts);
        gCharacterArray[i].mPos.x = entry.mPosX;
        gCharacterArray[i].mVelocity.x = MUL_FIXED12_ROUNDED(gStartVelocityXFactor, entry.mVelocityXFactor);
        gCharacterArray[i].RefreshModelMatrix();
    }
}

void StartLowerCharactersOffscreen() {
    s32 i;
    gFallGravity = 0x100;
    gMaxFallVelocityY = -0x4800;
    for (i = 0; i < gCharacterTotal; i++) {
        gCharacterArray[i].StartLowerOffscreen();
        gCharacterArray[i].RefreshModelMatrix();
    }
}

BOOL IsEveryCharacterHidden() {
    s32 i;
    for (i = 0; i < gCharacterTotal; i++) {
        if (gCharacterArray[i].mHandlerFunc != &Character::AdvanceHidden) {
            return FALSE;
        }
    }
    return TRUE;
}

s32 gStartVelocityXFactor = 0x180;

void ShowIndicator() {
    gIsIndicatorShown = 1;
}

void HideIndicator() {
    gIsIndicatorShown = 0;
}

void ResetCharactersAndSpeeds(s32 startCount, s32 startTableIndex) {
    s32 i;
    gStartCount = startCount;
    gStartTableIndex = startTableIndex;
    RefreshCharacterSpeedsFromSquared((u32) startCount < 5 ? startCount * 320 + 0x1000
                                                           : (startCount % 5 + startCount / 5) * 640 + 0x1000);
    if (gStartCount % 5 == 0) {
        gCharacterFallsRemaining = gCharacterTotal;
    }
    for (i = 0; i < gCharacterTotal; i++) {
        gCharacterArray[i].StartHidden();
    }
    ResetFallMarkers(gCharacterTotal - gCharacterFallsRemaining, NULL);
    gUnreadResetValue = 0;
}
