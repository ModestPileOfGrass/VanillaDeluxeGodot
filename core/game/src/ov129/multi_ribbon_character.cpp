#include "main/file_ids.h"
#include "ov129/multi_ribbon_character.h"
#include "ov130/mgvs_sound_ids.h"
#include "types.h"
#include "main/connection_callback_queue.h"
#include "main/common.h"
#include "ov129/live_scene.h"
#include "main/slot_players.h"
#include "ov129/multi_character.h"
#include "ov129/common.h"
#include "ov129/multi_ribbon.h"
#include "registers.h"
#include "fixed_vector_math_2.h"
#include "model_set_and_texture_getters.h"
#include "billboard_opcodes_and_draw_setup.h"
#include "animation_object_calc.h"
#include "main/kind_overlays.h"
#include "main/sub_oam_entries.h"
#include "main/display_and_geometry_init.h"
#include "main/emitter_managers.h"
#include "ov127/scene.h"
#include "fixed_vector_math_3.h"
#include "autoload_3/scratch_matrix.h"
#include "fixed12.h"

enum {
    HANDLER_ADVANCE_RISING_MOVE,
    HANDLER_ADVANCE_RISING_MOVE_WITH_FRAME_SOUNDS,
};

enum {
    HANDLER_ADVANCE_TIMER_THEN_LAUNCH_AT_RANDOM_X,
    HANDLER_ADVANCE_FALLING_MOVE_FROM_START_LAUNCH_ALTERNATING_SIDE,
};

BOOL MultiRibbonCharacter::TryInitArray(s32 objectCount) {
    gObjectCount = objectCount;
    gObjectCountLimit = objectCount;
    gObjectArray = this;
    for (s32 i = 0; i < gObjectCount; i++) {
        if (!gObjectArray[i].TryInitModelAndAnimation()) {
            return FALSE;
        }
        MultiRibbonCharacter *target = &gObjectArray[i];
        if (i < 5) {
            gMultiRibbonTargets[i] = target;
        }
    }
    return TRUE;
}

void MultiRibbonCharacter::RefreshSpeedsFromSquared(s32 speedSquared) {
    if (speedSquared > 12288) {
        speedSquared = 12288;
    }
    s32 speedRoot = FX_Sqrt(speedSquared);
    mSpeedSquared = speedSquared;
    mVelocityYLimit = MUL_FIXED12_ROUNDED(speedRoot, -6144);
    mGravity = MUL_FIXED12_ROUNDED(speedSquared, 192);
    mLaunchSpeedY = MUL_FIXED12_ROUNDED(speedRoot, 22528);
    mMaxSpeedY = MUL_FIXED12_ROUNDED(speedRoot, 24576);
    mLaunchSpeedX = MUL_FIXED12_ROUNDED(speedRoot, 384);
}

void MultiRibbonCharacter::RefreshSpeedsAddingToSquared(s32 squaredIncrease) {
    RefreshSpeedsFromSquared(mSpeedSquared + squaredIncrease);
}

void ResetEachObjectAndCounters(s32 roundIndex) {
    for (s32 i = 0; i < 2; i++) {
        gFallOutsRemainingBySide[i] = 3;
    }
    gUnreadFallOutCounter = 0;
    gUnreadIsLaunchStarted = 0;
    gNextLaunchSide = 0;
    for (s32 i = 0; i < gObjectCountLimit; i++) {
        gObjectArray[i].ResetToStart();
        gObjectArray[i].RefreshModelMatrix();
        gObjectArray[i].RefreshSpeedsFromSquared(4096);
    }
}

void AdvanceEachObject() {
    for (s32 i = 0; i < gObjectCount; i++) {
        gObjectArray[i].AdvanceHandlerAndMove();
    }
}

void WriteLightsAndDrawEachObject() {
    Vector firstLightDirection(0, 0, -4088);
    firstLightDirection.RotateYZ(-8192);
    firstLightDirection.RotateXZ(-12288);
    reg_G3_LIGHT_VECTOR = ((s16) firstLightDirection.x >> 3 & 0x3ff) |
                          ((s16) firstLightDirection.y >> 3 & 0x3ff) << 10 |
                          ((s16) firstLightDirection.z >> 3 & 0x3ff) << 20;
    Vector secondLightDirection(0, 0, -4088);
    secondLightDirection.RotateYZ(-8192);
    reg_G3_LIGHT_VECTOR = ((s16) secondLightDirection.x >> 3 & 0x3ff) |
                          ((s16) secondLightDirection.y >> 3 & 0x3ff) << 10 |
                          ((s16) secondLightDirection.z >> 3 & 0x3ff) << 20 | 0x40000000;
    reg_G3_LIGHT_COLOR = 0x7fff;
    reg_G3_LIGHT_COLOR = 0x40007fff;
    for (s32 i = 0; i < gObjectCount; i++) {
        gObjectArray[i].DrawModelIfVisible();
    }
}

void StartSpreadLaunchTimers() {
    s32 startCount = gObjectCount;
    if (startCount > 3) {
        startCount = 3;
    }
    for (s32 i = 0; i < startCount; i++) {
        gObjectArray[i].StartTimerBeforeShowAndLaunch(i * 20);
        gObjectArray[i].mPos.x = (i << 16) - 131072;
        s32 launchSpeedX = gObjectArray[i].mLaunchSpeedX;
        s32 spread = (i << 11) - 4096;
        gObjectArray[i].mVelocity.x = ((s64) launchSpeedX * spread + 0x800) >> 12;
        gObjectArray[i].RefreshModelMatrix();
    }
}

void AddObjectAndStartTimer() {
    ApproachTargetValue(&gObjectCount, gObjectCountLimit, 1);
    for (s32 i = 0; i < gObjectCount; i++) {
        if (gObjectArray[i].mHandlerFunc ==
            MultiRibbonCharacter::ClearPosY3Func()) {
            gObjectArray[i].StartTimerBeforeShowAndLaunch(i * 20);
            gObjectArray[i].mPos.x = 0;
            s32 launchSpeedX = gObjectArray[i].mLaunchSpeedX;
            s32 spread = (i << 11) - 4096;
            gObjectArray[i].mVelocity.x = ((s64) launchSpeedX * spread + 0x800) >> 12;
            gObjectArray[i].RefreshModelMatrix();
            return;
        }
    }
}

void StartEachObjectLaunchUp() {
    gUnreadIsLaunchStarted = 1;
    for (s32 i = 0; i < gObjectCount; i++) {
        gObjectArray[i].StartLaunchUpThenReset();
        gObjectArray[i].RefreshModelMatrix();
    }
}

BOOL DoesEveryObjectHaveClearPosYHandler() {
    for (s32 i = 0; i < gObjectCount; i++) {
        if (gObjectArray[i].mHandlerFunc !=
            MultiRibbonCharacter::ClearPosY2Func()) {
            return FALSE;
        }
    }
    return TRUE;
}

MultiRibbonCharacter::MultiRibbonCharacter() {}

MultiRibbonCharacter::~MultiRibbonCharacter() {
    ReleaseFileReference(&gObjectModelFile);
    ReleaseFileReference(&gObjectJumpAnmFile);
    ReleaseFileReference(&gObject2jmp1AnmFile);
    ReleaseFileReference(&gObjectWjmpAnmFile);
    ReleaseFileReference(&gObject2jmp2AnmFile);
    ReleaseFileReference(&gObjectJmpedAnmFile);
    ReleaseFileReference(&gObjectRisingAnmFile);
    ReleaseFileReference(&gObjectFallOutAnmFile);
    ReleaseFileReference(&gObjectSdownAnmFile);
    gObjectJumpAnmHeader = NULL;
    gObject2jmp1AnmHeader = NULL;
    gObjectWjmpAnmHeader = NULL;
    gMultiRibbonUnreadAnimation = NULL;
    gMultiRibbonUnreadJmpedAnimation = NULL;
    gObjectRisingAnmHeader = NULL;
    gObjectFallOutAnmHeader = NULL;
    gMultiRibbonUnreadLastAnimation = NULL;
}

BOOL MultiRibbonCharacter::TryInitModelAndAnimation() {
    NNSG3dResFileHeader *modelFile = AcquireFileHeaderWithResSetup(&gObjectModelFile);
    gObjectJumpAnmHeader = AcquireFileHeader(&gObjectJumpAnmFile);
    gObject2jmp1AnmHeader = AcquireFileHeader(&gObject2jmp1AnmFile);
    gObjectWjmpAnmHeader = AcquireFileHeader(&gObjectWjmpAnmFile);
    gMultiRibbonUnreadAnimation = AcquireFileHeader(&gObject2jmp2AnmFile);
    gMultiRibbonUnreadJmpedAnimation = AcquireFileHeader(&gObjectJmpedAnmFile);
    gObjectRisingAnmHeader = AcquireFileHeader(&gObjectRisingAnmFile);
    gObjectFallOutAnmHeader = AcquireFileHeader(&gObjectFallOutAnmFile);
    gMultiRibbonUnreadLastAnimation = AcquireFileHeader(&gObjectSdownAnmFile);
    BOOL result = mModelAndAnimation.TryInitModelAndAnm(modelFile, gObjectJumpAnmHeader, 0, 0, 0);
    mAnimationIndex = 0;
    if (gFirstCamera != NULL) {
        gFirstCamera->ProjectToScreen(&mPos, &mScreenPosX);
    }
    mGravity = 0;
    NNS_G3dMdlSetMdlDiffAll(mModelAndAnimation.mModelResource, 32767);
    NNS_G3dMdlSetMdlAmbAll(mModelAndAnimation.mModelResource, 17407);
    ResetToStart();
    return result;
}

void MultiRibbonCharacter::ResetToStart() {
    mVisible = 0;
    mPos.y = 0;
    mPos.x = 0;
    mPos.z = 0;
    mVelocity.x = gZeroVector.mX;
    mVelocity.y = gZeroVector.mY;
    mVelocity.z = gZeroVector.mZ;
    mGravity = 0;
    mEdgeContactCount = 0;
    mModelAndAnimation.StartAnm(gObjectJumpAnmHeader, 0, 0, 2048, 0);
    mHandlerFunc = ClearPosYFunc();
}

void MultiRibbonCharacter::ClearPosY() {
    mPos.y = 0;
}

void MultiRibbonCharacter::StartSoundBySideForLocalPlayer() {
    s32 posX = mPos.x;
    s32 soundId;
    if (posX > 0 && gOwnParticipantIndex == 0 || posX <= 0 && gOwnParticipantIndex == 1) {
        soundId = 219;
    } else {
        soundId = 218;
    }
    StartSound2(soundId);
}

void MultiRibbonCharacter::StartSoundForLocalPlayer(s32 soundId, s32 centerOffset) {
    if (gOwnParticipantIndex == 1) {
        centerOffset = -centerOffset;
    }
    StartSoundWithPanFromX(soundId, centerOffset);
}

static inline void SubtractVectorInPlace(Vector *minuend, const Vec3 &subtrahend) {
    VEC_Subtract(minuend, &subtrahend, minuend);
}

static inline s32 ComputeDotProduct(Vector *firstVec, const Vec3 &secondVec) {
    return VEC_DotProduct(firstVec, &secondVec);
}

static inline u32 KeepOrAddEmitterAtPosition(u32 handle, s32 x, s32 y, s32 z) {
    Vector v(x, y, z);
    return KeepOrAddEmitterEntry(handle, 8, v, NULL, NULL, NULL, NULL);
}

void MultiRibbonCharacter::StartIdOffsetSoundForLocalPlayer(s32 soundId, s32 centerOffset) {
    if (gOwnParticipantIndex == 1) {
        centerOffset = -centerOffset;
    }
    StartSoundWithIdOffsetAndPanFromX(0, soundId, centerOffset);
}

void MultiRibbonCharacter::StartTimerBeforeShowAndLaunch(s16 frameCount) {
    mTimer = frameCount;
    RefreshSpeedsFromSquared(4096);
    mHandlerFunc = &MultiRibbonCharacter::AdvanceTimerThenShowAndLaunch;
}

ModelFile gObjectModelFile(FILE_MARIO_MODEL_MG_MARIO_MODEL_MG_NSBMD);
AnimationFile gObjectJumpAnmFile(0xd305);
s32 gNextLaunchSide;
s32 gFallOutsRemainingBySide[2] = {3, 3};
s32 gObjectCount;
NNSG3dResFileHeader *gObject2jmp1AnmHeader;
void MultiRibbonCharacter::AdvanceTimerThenShowAndLaunch() {
    if (ApproachTargetValueHalfword(&mTimer, 0, 1) == 0) {
        mPos.y = 0;
        return;
    }
    mPos.y = 0;
    mPrevPos.x = mPos.x;
    mPrevPos.y = mPos.y;
    mPrevPos.z = mPos.z;
    mVisible = 1;
    StartLaunchAlternatingSide();
}

void MultiRibbonCharacter::StartFallingMove() {
    mHandlerFunc = &MultiRibbonCharacter::AdvanceFallingMove;
    AdvanceFallingMove();
}

void MultiRibbonCharacter::AdvanceFallingMove() {
    if (mRibbonContactKind == RIBBON_TARGET_CONTACT_KIND_CROSSED) {
        StartImpulseMove();
        return;
    }
    if (mRibbonContactKind == RIBBON_TARGET_CONTACT_KIND_SMALL_OFFSET) {
        StartImpulseMoveWithEmitters();
        return;
    }
    gFirstCamera->ProjectToScreen(&mPos, &mScreenPosX);
    s32 posX = mPos.x;
    if ((posX < -425984 && mVelocity.x < 0) || (posX > 425984 && mVelocity.x > 0)) {
        if (posX < -589824) {
            posX = -589824;
        } else if (posX > 589824) {
            posX = 589824;
        }
        mPos.x = posX;
        mVelocity.x = (s32) (((s64) mVelocity.x * -3584 + 0x800) >> 12);
        StartSoundBySideForLocalPlayer();
        s32 velocityY = mVelocity.y;
        if ((velocityY > -2048 && mPos.y < 0) || (velocityY < 2048 && mPos.y > 0)) {
            if (ApproachTargetValue(&mEdgeContactCount, 5, 1) == 0) {
                if (mPos.y > 0) {
                    mVelocity.y = -2048;
                } else {
                    mVelocity.y = 2048;
                }
                mAnimationIndex = 2;
                mModelAndAnimation.StartAnm(*gObjectAnimationRefs[mAnimationIndex], 0, 1073741824, 2048, 0);
                mModelAndAnimation.mFrameIndexCounter.mFramePosition = 0;
                StartIdOffsetSoundForLocalPlayer(mAnimationIndex, mPos.x);
                mHandlerFunc = &MultiRibbonCharacter::AdvanceRisingMove;
                return;
            }
        }
    } else if (mRibbonContactKind == RIBBON_TARGET_CONTACT_KIND_ENDPOINT) {
        ClearRibbonContactKind();
        mVelocity.x = (s32) (((s64) mVelocity.x * -3584 + 0x800) >> 12);
    }
    s32 velocityX = mVelocity.x;
    if (velocityX > 8192) {
        ApproachTargetAngle(&mRotation.mAngleY, 8192, 3072);
    } else if (velocityX < -8192) {
        ApproachTargetAngle(&mRotation.mAngleY, -8192, 3072);
    } else {
        ApproachTargetAngle(&mRotation.mAngleY, velocityX, 3072);
    }
    s32 posY = mPos.y;
    if (posY < -966656 || posY > 966656) {
        StartFallOut();
    }
}

void MultiRibbonCharacter::StartFallOut() {
    if (gFallOutsRemainingBySide[1] > 1 && gFallOutsRemainingBySide[0] > 1) {
        StartSoundForLocalPlayer(NCS_SE_MGS_MVFALL2, mPos.x);
    } else {
        StartSound2(NCS_SE_MGS_MVFALL1);
    }
    mModelAndAnimation.StartAnm(gObjectFallOutAnmHeader, 0, 0, 2048, 0);
    mTimer = 40;
    mHandlerFunc = &MultiRibbonCharacter::AdvanceFallOut;
}

NNSG3dResFileHeader *gObjectWjmpAnmHeader;
s32 gUnreadFallOutCounter;
NNSG3dResFileHeader *gMultiRibbonUnreadJmpedAnimation;
static s32 data_ov129_unused_05[2] = {1, 1}; // no code reads it; the link drops it
static s32 data_ov129_unused_01[2] = {1, 1}; // no code reads it; the link drops it
MultiRibbonCharacter *gObjectArray;
static s32 data_ov129_unused_02[2] = {1, 1}; // no code reads it; the link drops it
NNSG3dResFileHeader *gObjectJumpAnmHeader;
void MultiRibbonCharacter::AdvanceFallOut() {
    mTimer--;
    if (mTimer == 0) {
        gUnreadFallOutCounter--;
        s16 markerIndex;
        if (mPos.y > 0) {
            ApproachTargetValue(&gFallOutsRemainingBySide[1], 0, 1);
            markerIndex = 2 - gFallOutsRemainingBySide[1];
        } else {
            ApproachTargetValue(&gFallOutsRemainingBySide[0], 0, 1);
            markerIndex = 2 - gFallOutsRemainingBySide[0];
        }
        StartSound2(NCS_SE_MGM_HERU_MARIO);
        ClearRibbonContactKind();
        mEdgeContactCount = 0;
        PlaneVector screenPos = ComputeScreenPos();
        if (screenPos.mY >= 0) {
            screenPos.mY = 786432;
        } else {
            screenPos.mY = -851968 - GetScreenGap();
        }
        {
            PlaneVector markerPos(screenPos.mX, screenPos.mY);
            StartFallOutMarker(markerPos, markerIndex);
        }
        StartTimerBeforeLaunchAtRandomX();
    } else {
        mVelocity.x = MUL_FIXED12_ROUNDED(mVelocity.x, 3072);
        s32 posX = mPos.x;
        if (posX < -442368) {
            mPos.x = -442368;
        } else if (posX > 442368) {
            mPos.x = 442368;
        }
    }
}

void MultiRibbonCharacter::StartTimerBeforeLaunchAtRandomX() {
    mTimer = 60;
    mPos.y = 0;
    mPrevPos.x = mPos.x;
    mPrevPos.y = mPos.y;
    mPrevPos.z = mPos.z;
    mVelocity.y = 0;
    mModelAndAnimation.StartAnm(gObjectWjmpAnmHeader, 0, 1073741824, 2048, 0);
    mHandlerFunc = HandlerFor(HANDLER_ADVANCE_TIMER_THEN_LAUNCH_AT_RANDOM_X);
}

void MultiRibbonCharacter::AdvanceTimerThenLaunchAtRandomX() {
    mTimer--;
    if (mTimer == 0) {
        mPos.y = 0;
        mPos.x = (AdvanceRandomAndSetCallerShifted() - 2048) * 192;
        if (gNextLaunchSide == 0) {
            mVelocity.y = (s32) (((s64) -mLaunchSpeedY * 3072 + 0x800) >> 12);
            gNextLaunchSide = 1;
        } else {
            mVelocity.y = (s32) (((s64) mLaunchSpeedY * 3072 + 0x800) >> 12);
            gNextLaunchSide = 0;
        }
        s32 launchSpeedX = mLaunchSpeedX;
        s32 centeredRandom = AdvanceRandomAndSetCallerShifted() - 2048;
        mVelocity.x = (s32) (((s64) (centeredRandom << 1) * launchSpeedX + 0x800) >> 12);
        mModelAndAnimation.StartAnm(gObjectWjmpAnmHeader, 0, 1073741824, 2048, 0);
        mPrevPos.x = mPos.x;
        mPrevPos.y = mPos.y;
        mPrevPos.z = mPos.z;
        RefreshSpeedsFromSquared(4096);
        StartFallingMove();
    } else {
        mPos.y = 0;
        mVelocity.y = 0;
    }
}

void MultiRibbonCharacter::StartLaunchAlternatingSide() {
    if (gNextLaunchSide == 0) {
        mVelocity.y = (s32) (((s64) -mLaunchSpeedY * 3072 + 0x800) >> 12);
        gNextLaunchSide = 1;
    } else {
        mVelocity.y = (s32) (((s64) mLaunchSpeedY * 3072 + 0x800) >> 12);
        gNextLaunchSide = 0;
    }
    ClearRibbonContactKind();
    mEdgeContactCount = 0;
    mAnimationIndex = 0;
    mModelAndAnimation.StartAnm(gObjectWjmpAnmHeader, 0, 1073741824, 2048, 0);
    StartSoundForLocalPlayer(NCS_SE_MGH_YAHHA, mPos.x);
    mUnk_8c = 0;
    mHandlerFunc = HandlerFor(HANDLER_ADVANCE_FALLING_MOVE_FROM_START_LAUNCH_ALTERNATING_SIDE);
}

void MultiRibbonCharacter::StartImpulseMove() {
    RefreshSpeedsAddingToSquared(96);
    s32 crossOffsetMagnitude = mCrossOffset;
    s32 crossHalfLength = mCrossHalfLength;
    if (crossOffsetMagnitude < 0) {
        crossOffsetMagnitude = -crossOffsetMagnitude;
    }
    Vector *crossDirectionPtr = &mCrossDirection;
    Vector contactVector(*crossDirectionPtr);
    s32 velocityAlongContact = ComputeDotProduct(&mVelocity, contactVector);
    {
        Vector removedPart = contactVector.ComputeMultiplied(MUL_FIXED12_ROUNDED(velocityAlongContact, 4608));
        SubtractVectorInPlace(&mVelocity, removedPart);
    }
    {
        Vector impulse = contactVector.ComputeMultiplied(
            (s32) (((s64) mLaunchSpeedY * FX_Div(crossHalfLength, crossHalfLength + crossOffsetMagnitude) + 0x800) >>
                   12));
        mVelocity += impulse;
    }
    s32 clampedVelocityX = mVelocity.x;
    if (clampedVelocityX < -10240) {
        clampedVelocityX = -10240;
    } else if (clampedVelocityX > 10240) {
        clampedVelocityX = 10240;
    }
    mVelocity.x = clampedVelocityX;
    if (mPos.y > 0) {
        s32 limitedVelocityY = MUL_FIXED12_ROUNDED(-mLaunchSpeedY, 1536);
        if (mVelocity.y <= limitedVelocityY) {
            limitedVelocityY = mVelocity.y;
        }
        mVelocity.y = limitedVelocityY;
    } else {
        s32 limitedVelocityY = MUL_FIXED12_ROUNDED(mLaunchSpeedY, 1536);
        if (mVelocity.y >= limitedVelocityY) {
            limitedVelocityY = mVelocity.y;
        }
        mVelocity.y = limitedVelocityY;
    }
    ClearRibbonContactKind();
    mEdgeContactCount = 0;
    if (mAnimationIndex != 0) {
        mAnimationIndex = 0;
    } else {
        mAnimationIndex = 1;
    }
    mModelAndAnimation.StartAnm(*gObjectAnimationRefs[mAnimationIndex], 0, 1073741824, 2048, 0);
    mModelAndAnimation.mFrameIndexCounter.mFramePosition = 0;
    StartIdOffsetSoundForLocalPlayer(mAnimationIndex, mPos.x);
    mHandlerFunc = HandlerForGroup1(HANDLER_ADVANCE_RISING_MOVE);
    AdvanceRisingMove();
}

void MultiRibbonCharacter::AdvanceRisingMove() {
    s32 velocityY = mVelocity.y;
    if ((velocityY <= 0 && mPos.y < 0) || (velocityY > 0 && mPos.y >= 0)) {
        StartFallingMove();
        return;
    }
    gFirstCamera->ProjectToScreen(&mPos, &mScreenPosX);
    s32 posX = mPos.x;
    if ((posX < -425984 && mVelocity.x < 0) || (posX > 425984 && mVelocity.x > 0)) {
        if (posX < -589824) {
            posX = -589824;
        } else if (posX > 589824) {
            posX = 589824;
        }
        mPos.x = posX;
        if (ApproachTargetValue(&mEdgeContactCount, 5, 1) == 0) {
            s32 reboundVelocityX = MUL_FIXED12_ROUNDED(-mVelocity.x, 4608);
            if (reboundVelocityX < -5120) {
                reboundVelocityX = -5120;
            } else if (reboundVelocityX > 5120) {
                reboundVelocityX = 5120;
            }
            mVelocity.x = reboundVelocityX;
            if (mPos.y > 0) {
                mVelocity.y = mVelocity.y - (s32) (((s64) mLaunchSpeedY * 1024 + 0x800) >> 12);
                s32 limitedVelocityY = -mMaxSpeedY;
                if (mVelocity.y >= limitedVelocityY) {
                    limitedVelocityY = mVelocity.y;
                }
                mVelocity.y = limitedVelocityY;
            } else {
                mVelocity.y = mVelocity.y + (s32) (((s64) mLaunchSpeedY * 1024 + 0x800) >> 12);
                s32 limitedVelocityY = mMaxSpeedY;
                if (mVelocity.y <= limitedVelocityY) {
                    limitedVelocityY = mVelocity.y;
                }
                mVelocity.y = limitedVelocityY;
            }
            mAnimationIndex = 2;
            mModelAndAnimation.StartAnm(*gObjectAnimationRefs[mAnimationIndex], 0, 1073741824, 2048, 0);
            mModelAndAnimation.mFrameIndexCounter.mFramePosition = 0;
            StartIdOffsetSoundForLocalPlayer(mAnimationIndex, mPos.x);
            StartSoundBySideForLocalPlayer();
        }
    } else if (mRibbonContactKind == RIBBON_TARGET_CONTACT_KIND_ENDPOINT) {
        ClearRibbonContactKind();
        mVelocity.x = MUL_FIXED12_ROUNDED(mVelocity.x, -3584);
    }
    s32 velocityX = mVelocity.x;
    if (velocityX > 8192) {
        ApproachTargetAngle(&mRotation.mAngleY, 8192, 3072);
    } else if (velocityX < -8192) {
        ApproachTargetAngle(&mRotation.mAngleY, -8192, 3072);
    } else {
        ApproachTargetAngle(&mRotation.mAngleY, velocityX, 3072);
    }
}

void MultiRibbonCharacter::StartImpulseMoveWithEmitters() {
    RefreshSpeedsAddingToSquared(96);
    s32 crossOffsetMagnitude = mCrossOffset;
    s32 crossHalfLength = mCrossHalfLength;
    if (crossOffsetMagnitude < 0) {
        crossOffsetMagnitude = -crossOffsetMagnitude;
    }
    Vector *crossDirectionPtr = &mCrossDirection;
    Vector contactVector(*crossDirectionPtr);
    s32 velocityAlongContact = ComputeDotProduct(&mVelocity, contactVector);
    {
        Vector removedPart = contactVector.ComputeMultiplied(MUL_FIXED12_ROUNDED(velocityAlongContact, 5120));
        SubtractVectorInPlace(&mVelocity, removedPart);
    }
    {
        Vector impulse = contactVector.ComputeMultiplied(
            (s32) (((s64) mMaxSpeedY * FX_Div(crossHalfLength, crossHalfLength + crossOffsetMagnitude) + 0x800) >> 12));
        mVelocity += impulse;
    }
    s32 clampedVelocityX = mVelocity.x;
    if (clampedVelocityX < -10240) {
        clampedVelocityX = -10240;
    } else if (clampedVelocityX > 10240) {
        clampedVelocityX = 10240;
    }
    mVelocity.x = clampedVelocityX;
    if (mPos.y > 0) {
        s32 limitedVelocityY = MUL_FIXED12_ROUNDED(-mMaxSpeedY, 3072);
        if (mVelocity.y <= limitedVelocityY) {
            limitedVelocityY = mVelocity.y;
        }
        mVelocity.y = limitedVelocityY;
    } else {
        s32 limitedVelocityY = MUL_FIXED12_ROUNDED(mMaxSpeedY, 3072);
        if (mVelocity.y >= limitedVelocityY) {
            limitedVelocityY = mVelocity.y;
        }
        mVelocity.y = limitedVelocityY;
    }
    mUnk_6c = mVelocity.y;
    s16 contactVectorShorts[3];
    contactVectorShorts[0] = contactVector.x;
    contactVectorShorts[1] = contactVector.y;
    contactVectorShorts[2] = contactVector.z;
    if (mHandlerFunc != &MultiRibbonCharacter::AdvanceTimerThenShowAndLaunch) {
        {
            Vector emitterPos(mPos.x, mPos.y, mPos.z);
            KeepOrAddEmitterEntry(0, 6, emitterPos, contactVectorShorts, NULL, NULL, NULL);
        }
        {
            Vector emitterPos(mPos.x, mPos.y, mPos.z);
            KeepOrAddEmitterEntry(0, 7, emitterPos, contactVectorShorts, NULL, NULL, NULL);
        }
        mObjectId = KeepOrAddEmitterAtPosition(mObjectId, mPos.x, mPos.y, mPos.z);
    }
    ClearRibbonContactKind();
    mEdgeContactCount = 0;
    mModelAndAnimation.StartAnm(gObjectRisingAnmHeader, 0, 1073741824, 2048, 0);
    mModelAndAnimation.mFrameIndexCounter.mFramePosition = 0;
    StartIdOffsetSoundForLocalPlayer(4, mPos.x);
    StartSoundForLocalPlayer(NCS_SE_MGS_MJUMP1, mPos.x);
    mUnk_8c = 0;
    mHandlerFunc = HandlerForGroup1(HANDLER_ADVANCE_RISING_MOVE_WITH_FRAME_SOUNDS);
    AdvanceRisingMoveWithFrameSounds();
}

inline MultiRibbonCharacterFn MultiRibbonCharacter::ClearPosYFunc() {  // PORT: by value, was a reference to a temporary
    return &MultiRibbonCharacter::ClearPosY;
}
inline MultiRibbonCharacterFn MultiRibbonCharacter::ClearPosY2Func() {  // PORT: by value, was a reference to a temporary
    return &MultiRibbonCharacter::ClearPosY;
}
static s32 data_ov129_unused_06[2] = {1, 1}; // no code reads it; the link drops it
NNSG3dResFileHeader **gObjectAnimationRefs[3] = {&gObjectJumpAnmHeader, &gObject2jmp1AnmHeader, &gObjectWjmpAnmHeader};
s32 gUnreadIsLaunchStarted;
static s32 data_ov129_unused_13[2] = {1, 1}; // no code reads it; the link drops it
const Vec3 gObjectDrawScale = {0x2000, 0x2000, 0x2000};
inline MultiRibbonCharacterFn MultiRibbonCharacter::ClearPosY3Func() {  // PORT: by value, was a reference to a temporary
    return &MultiRibbonCharacter::ClearPosY;
}
void MultiRibbonCharacter::AdvanceRisingMoveWithFrameSounds() {
    s32 velocityY = mVelocity.y;
    if ((velocityY <= 0 && mPos.y < 0) || (velocityY > 0 && mPos.y >= 0)) {
        StartFallingMove();
        return;
    }
    if (mModelAndAnimation.mAnimationResource == GetFileEntryByIndex(gObjectRisingAnmFile.mData, 0)) {
        if (mModelAndAnimation.mFrameIndexCounter.DoesStepPassFrame(12) != 0 ||
            mModelAndAnimation.mFrameIndexCounter.DoesStepPassFrame(24) != 0) {
            StartSoundForLocalPlayer(NCS_SE_MGS_MJUMP1, mPos.x);
        }
    }
    gFirstCamera->ProjectToScreen(&mPos, &mScreenPosX);
    s32 posX = mPos.x;
    if ((posX < -425984 && mVelocity.x < 0) || (posX > 425984 && mVelocity.x > 0)) {
        if (posX < -589824) {
            posX = -589824;
        } else if (posX > 589824) {
            posX = 589824;
        }
        mPos.x = posX;
        if (ApproachTargetValue(&mEdgeContactCount, 5, 1) == 0) {
            mAnimationIndex = 2;
            mModelAndAnimation.StartAnm(*gObjectAnimationRefs[mAnimationIndex], 0, 1073741824, 2048, 0);
            mModelAndAnimation.mFrameIndexCounter.mFramePosition = 0;
            StartIdOffsetSoundForLocalPlayer(mAnimationIndex, mPos.x);
            s32 reboundVelocityX = MUL_FIXED12_ROUNDED(-mVelocity.x, 4608);
            if (reboundVelocityX < -5120) {
                reboundVelocityX = -5120;
            } else if (reboundVelocityX > 5120) {
                reboundVelocityX = 5120;
            }
            mVelocity.x = reboundVelocityX;
            if (mPos.y > 0) {
                mVelocity.y = mVelocity.y - (s32) (((s64) mLaunchSpeedY * 1024 + 0x800) >> 12);
                s32 limitedVelocityY = -mMaxSpeedY;
                if (mVelocity.y >= limitedVelocityY) {
                    limitedVelocityY = mVelocity.y;
                }
                mVelocity.y = limitedVelocityY;
            } else {
                mVelocity.y = mVelocity.y + (s32) (((s64) mLaunchSpeedY * 1024 + 0x800) >> 12);
                s32 limitedVelocityY = mMaxSpeedY;
                if (mVelocity.y <= limitedVelocityY) {
                    limitedVelocityY = mVelocity.y;
                }
                mVelocity.y = limitedVelocityY;
            }
            StartSoundBySideForLocalPlayer();
        }
    } else if (mRibbonContactKind == RIBBON_TARGET_CONTACT_KIND_ENDPOINT) {
        ClearRibbonContactKind();
        mVelocity.x *= -1;
    }
    s32 velocityX = mVelocity.x;
    if (velocityX > 8192) {
        ApproachTargetAngle(&mRotation.mAngleY, 8192, 3072);
    } else if (velocityX < -8192) {
        ApproachTargetAngle(&mRotation.mAngleY, -8192, 3072);
    } else {
        ApproachTargetAngle(&mRotation.mAngleY, velocityX, 3072);
    }
}

 inline MultiRibbonCharacterFn MultiRibbonCharacter::HandlerFor(s32 use) {  // PORT: by value, was a reference to a temporary
    return use == HANDLER_ADVANCE_TIMER_THEN_LAUNCH_AT_RANDOM_X ? &MultiRibbonCharacter::AdvanceTimerThenLaunchAtRandomX
           : &MultiRibbonCharacter::AdvanceFallingMove;
}
inline MultiRibbonCharacterFn MultiRibbonCharacter::HandlerForGroup1(s32 use) {  // PORT: by value, was a reference to a temporary
    return use == HANDLER_ADVANCE_RISING_MOVE ? &MultiRibbonCharacter::AdvanceRisingMove
           : &MultiRibbonCharacter::AdvanceRisingMoveWithFrameSounds;
}
static s32 data_ov129_unused_09[2] = {1, 1}; // no code reads it; the link drops it
static s32 data_ov129_unused_00[2] = {1, 1};AnimationFile gObject2jmp1AnmFile(0xd300);
static s32 data_ov129_unused_07[2] = {1, 1}; // no code reads it; the link drops it
AnimationFile gObjectWjmpAnmFile(0xd30f);
NNSG3dResFileHeader *gMultiRibbonUnreadLastAnimation;
AnimationFile gObject2jmp2AnmFile(0xd301);
AnimationFile gObjectJmpedAnmFile(0xd304);
AnimationFile gObjectRisingAnmFile(0xd308);
AnimationFile gObjectFallOutAnmFile(0xd30b);
static s32 data_ov129_unused_12[2] = {1, 1}; // no code reads it; the link drops it
AnimationFile gObjectSdownAnmFile(0xd30a);
static s32 data_ov129_unused_03[2] = {1, 1}; // no code reads it; the link drops it
static s32 data_ov129_unused_08[2] = {1, 1}; // no code reads it; the link drops it
NNSG3dResFileHeader *gObjectRisingAnmHeader;
void MultiRibbonCharacter::StartLaunchUpThenReset() {
    if (mHandlerFunc == &MultiRibbonCharacter::ClearPosY) {
        return;
    }
    if (mHandlerFunc == &MultiRibbonCharacter::AdvanceTimerThenLaunchAtRandomX) {
        ResetToStart();
        return;
    }
    mVelocityYLimit = -18432;
    mGravity = 256;
    mVelocity.x = 0;
    mVelocity.y = 8192;
    StartSoundForLocalPlayer(NCS_SE_MGS_MVFALL1, mPos.x);
    mModelAndAnimation.StartAnm(gObjectFallOutAnmHeader, 0, 0, 2048, 0);
    mModelAndAnimation.mFrameIndexCounter.mFramePosition = 0;
    mHandlerFunc = &MultiRibbonCharacter::ResetIfPastYLimits;
}

static s32 data_ov129_unused_04[2] = {1, 1};
static s32 data_ov129_unused_10[2] = {1, 1}; // no code reads it; the link drops it
NNSG3dResFileHeader *gMultiRibbonUnreadAnimation;
NNSG3dResFileHeader *gObjectFallOutAnmHeader;
void MultiRibbonCharacter::ResetIfPastYLimits() {
    s32 posY = mPos.y;
    if (posY < -1376256 || posY > 1376256) {
        mVelocity.y = 0;
        ResetToStart();
    }
}

void MultiRibbonCharacter::AdvanceVelocityAndPosition() {
    s32 posY = mPos.y;
    if ((posY < 0 || (posY < 196608 && mVelocity.y < 0)) && (posY <= -196608 || mVelocity.y <= 0)) {
        ApproachTargetValue(&mVelocity.y, mVelocityYLimit, mGravity);
    } else {
        ApproachTargetValue(&mVelocity.y, -mVelocityYLimit, mGravity);
    }
    if (mPos.y < 0) {
        mRotation.mAngleZ = 0;
    } else {
        mRotation.mAngleZ = -32768;
    }
    mPos += mVelocity;
}

void MultiRibbonCharacter::AdvanceHandlerAndMove() {
    mPrevPos.x = mPos.x;
    mPrevPos.y = mPos.y;
    mPrevPos.z = mPos.z;
    if (mHandlerFunc != 0) {
        (this->*mHandlerFunc)();
    }
    AdvanceVelocityAndPosition();
    RefreshModelMatrix();
    mModelAndAnimation.mFrameIndexCounter.AdvanceFrame();
}

void MultiRibbonCharacter::RefreshModelMatrix() {
    WriteTranslationMatrix(&gScratchMatrix, mPos.x, mPos.y, mPos.z);
    ConcatRotationMatrixY(&gScratchMatrix, mRotation.mAngleY);
    ConcatRotationMatrixZ(&gScratchMatrix, mRotation.mAngleZ);
    mModelAndAnimation.mDrawMatrix = gScratchMatrix;
}

PlaneVector MultiRibbonCharacter::ComputeScreenPos() {
    return PlaneVector(mScreenPosX << 12, mScreenPosY << 12);
}

void MultiRibbonCharacter::DrawModelIfVisible() {
    if (mVisible == 0) {
        return;
    }
    NNS_G3dMdlSetMdlDiffAll(mModelAndAnimation.mModelResource, 32767);
    NNS_G3dMdlSetMdlAmbAll(mModelAndAnimation.mModelResource, 17407);
    mModelAndAnimation.DrawWithScale(&gObjectDrawScale);
}

Vector *MultiRibbonCharacter::GetPosition() {
    return &mPos;
}

Vector *MultiRibbonCharacter::GetPrevPosition() {
    return &mPrevPos;
}

BOOL MultiRibbonCharacter::IsCrossable() {
    BOOL result = FALSE;
    BOOL isNotFallOutHandler = mHandlerFunc != &MultiRibbonCharacter::AdvanceFallOut;
    if (isNotFallOutHandler) {
        BOOL isNotClearPosYHandler = mHandlerFunc != &MultiRibbonCharacter::ClearPosY;
        if (isNotClearPosYHandler) {
            result = TRUE;
        }
    }
    return result;
}

s32 gObjectCountLimit;
static s32 data_ov129_unused_11[2] = {1, 1}; // no code reads it; the link drops it
Vector *MultiRibbonCharacter::GetVelocity() {
    return &mVelocity;
}
