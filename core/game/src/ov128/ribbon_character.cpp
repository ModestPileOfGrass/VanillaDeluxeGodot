#include "main/file_ids.h"
#include "ov128/ribbon.h"
#include "types.h"
#include "ov128/ribbon_set.h"
#include "ov128/ribbon_character.h"
#include "main/file_slot.h"
#include "autoload_2/vector.h"
#include "ov128/roamer_trap_scene.h"
#include "main/slot_players.h"
#include "ov130/mgvs_sound_ids.h"
#include "ov128/roamer_start_kind_by_pattern.h"
#include "ov128/ribbon_scene.h"
#include "ov128/ribbon_scene_side_blink_oam_entries.h"
#include "ov128/common.h"
#include "ov128/jump_scene.h"
#include "ov128/find_scene.h"
#include "ov128/chain.h"
#include "ov128/dasher_image_entries.h"
#include "ov128/roamer_trap_scene_dasher_end_pose_images.h"
#include "ov128/grid_scene.h"
#include "autoload_3/scratch_matrix.h"
#include "autoload_3/transition_view_and_toon_state.h"
#include "main/kind_overlays.h"
#include "main/sub_oam_entries.h"
#include "main/display_and_geometry_init.h"
#include "main/emitter_managers.h"
#include "main/common.h"
#include "ov127/fall_marker.h"
#include "fixed_vector_math_2.h"
#include "model_set_and_texture_getters.h"
#include "model_draw_state.h"
#include "billboard_opcodes_and_draw_setup.h"
#include "animation_object_calc.h"
#include "fixed_vector_math_3.h"
#include "fixed12.h"
static inline void PlaceOnRowAndWalkToRightLimit(RibbonCharacter *character);
static inline BOOL IsNotAtStartHandler(RibbonCharacter *character);
static inline BOOL IsNeitherFallOutNorAtStart(RibbonCharacter *character);
static inline BOOL IsWholeArrayAtStart();
static inline void StartStruggleFallUnlessOffscreen(RibbonCharacter *character);
static inline void PlaceAtFirstRowAndWalkRight(RibbonCharacter *character);
static inline BOOL IsAtStartHandler(RibbonCharacter *character);
static inline void StartStruggleUnlessStartOrOffscreen(RibbonCharacter *character);

ModelFile gRibbonModelFile(FILE_MARIO_MODEL_MG_MARIO_MODEL_MG_NSBMD);
AnimationFile gRibbonJumpAnimationFile(0xd305);
AnimationFile gRibbonAlternateJumpAnimationFile(0xd300);
AnimationFile gRibbonWjmpAnimationFile(0xd30f);
AnimationFile gRibbonHangUpAnimationFile(0xd303);
AnimationFile gRibbonRollJumpEndAnimationFile(0xd309);
AnimationFile gRibbonWalkAnimationFile(0xd30e);
AnimationFile gRibbonUnreadAnimationFile(0xd301);
AnimationFile gRibbonJmpedAnimationFile(0xd304);
AnimationFile gRibbonTurnAnimationFile(0xd30d);
AnimationFile gRibbonTrnedAnimationFile(0xd30c);
inline RibbonCharacterFn RibbonCharacter::AdvanceMoveToRightLimitAndTurnFunc() {
    return &RibbonCharacter::AdvanceMoveToRightLimitAndTurn;
}
static inline BOOL IsNotAtStartHandler(RibbonCharacter *character) {
    return character->mHandlerFunc != &RibbonCharacter::SetYToFirstRowHeight;
}
NNSG3dResFileHeader *gRibbonJmpedAnimation;
const StartPosition gStartPositions[6] = {{-0x50000, 0x100000, 0}, {-0x30000, 0x100000, 0}, {0x10000, 0x100000, 0},
                                          {0x10000, 0x100000, 0},  {0x30000, 0x100000, 0},  {0x50000, 0x100000, 0}};
static s32 data_ov128_unused_05[2] = {1, 1}; // no code reads it; the link drops it
const Vec3 gRibbonModelDrawScale = {0x2000, 0x2000, 0x2000};
NNSG3dResFileHeader *gRibbonJumpAnimation;
static inline void PlaceOnRowAndWalkToRightLimit(RibbonCharacter *character) {
    character->mGravity = 0;
    character->mPos.y = gHeightByRow[character->mRow];
    character->mPos.z = 0;
    character->mVelocity.x = 0;
    character->mVelocity.y = 0;
    character->mVelocity.z = 0;
    if (character->mHandlerFunc == &RibbonCharacter::AdvanceLandOnRow) {
        character->mModelAndAnimation.StartAnm(gRibbonJmpedAnimation, 0, 0x40000000, 2048, 0);
    } else {
        character->mModelAndAnimation.StartAnm(gRibbonWalkAnimation, 0, 0, 2048, 0);
    }
    gSideSwapBlockCount = gSideSwapBlockCount + 1;
    character->mHandlerFunc = RibbonCharacter::AdvanceMoveToRightLimitAndTurnFunc();
}
NNSG3dResFileHeader *gRibbonTurnAnimation;
RibbonCharacter *gArray;
inline RibbonCharacterFn RibbonCharacter::ResetIfBelowBottomFunc() {
    return &RibbonCharacter::ResetIfBelowBottom;
}
static inline void PlaceAtFirstRowAndWalkRight(RibbonCharacter *character) {
    character->mGravity = 0;
    character->mPos.y = gHeightByRow[0];
    character->mPos.z = 0;
    character->mPrevPos.x = character->mPos.x;
    character->mPrevPos.y = character->mPos.y;
    character->mPrevPos.z = character->mPos.z;
    character->mVelocity.x = 6144;
    character->mVelocity.y = 0;
    character->mVelocity.z = 0;
    character->mRotation.mAngleY = 16384;
    character->mModelAndAnimation.StartAnm(gRibbonWalkAnimation, 0, 0, 2048, 0);
    if (character->mHandlerFunc != &RibbonCharacter::AdvanceMoveToLeftLimitAndTurn) {
        gActiveCount = gActiveCount + 1;
    }
    character->mHandlerFunc = RibbonCharacter::AdvanceMoveRightThenRiseFunc();
}
// acquired in TryInitModelAndAnimation and cleared in the destructor, never read.
NNSG3dResFileHeader *gRibbonUnreadAnimation;
NNSG3dResFileHeader *gRibbonRollJumpAnimation;
NNSG3dResFileHeader *gRibbonHangUpAnimation;
static s32 data_ov128_unused_06[2] = {1, 1}; // no code reads it; the link drops it
s32 gStartPositionIndex;
s32 gOffscreenCount;
static inline BOOL IsAtStartHandler(RibbonCharacter *character) {
    return character->mHandlerFunc == &RibbonCharacter::SetYToFirstRowHeight;
}
static inline void StartStruggleUnlessStartOrOffscreen(RibbonCharacter *character) {
    if (character->mHandlerFunc == &RibbonCharacter::SetYToFirstRowHeight) {
        return;
    }
    StartStruggleFallUnlessOffscreen(character);
}
static s32 data_ov128_unused_01[2] = {1, 1}; // no code reads it; the link drops it
static s32 data_ov128_unused_00[2] = {1, 1}; // no code reads it; the link drops it
static inline void StartStruggleFallUnlessOffscreen(RibbonCharacter *character) {
    if (character->mHandlerFunc == &RibbonCharacter::AdvanceMoveOffscreenThenReset) {
        return;
    }
    character->mGravity = 256;
    character->mVelocity.x = 0;
    character->mVelocity.y = 8192;
    StartSound2(NCS_SE_MGS_MVFALL1);
    character->mModelAndAnimation.StartAnm(gRibbonStruggleAnimation, 0, 0, 2048, 0);
    character->mModelAndAnimation.mFrameIndexCounter.mFramePosition = 0;
    character->mHandlerFunc = RibbonCharacter::ResetIfBelowBottomFunc();
}
// objects in the right-side handler or moving offscreen; the owner's side swap is blocked while non-zero.
s32 gSideSwapBlockCount;
static inline BOOL IsWholeArrayAtStart() {
    for (s32 index = 0; index < gArrayCount; index++) {
        if (gArray[index].mHandlerFunc != &RibbonCharacter::SetYToFirstRowHeight) {
            return FALSE;
        }
    }
    return TRUE;
}
s32 gArrayCount;
// starts at 3, lowered when a fall-out ends; at 0 the owner starts its end timer.
s32 gFallOutsRemaining = 3;
NNSG3dResFileHeader **gRibbonAnimationTable[] = {&gRibbonJumpAnimation, &gRibbonAlternateJumpAnimation,
                                                 &gRibbonWjmpAnimation};
NNSG3dResFileHeader *gRibbonWjmpAnimation;
NNSG3dResFileHeader *gRibbonRollJumpEndAnimation;
// row index stored from the owner's side value; a right-side landing or approach on this row ends in
// StartMoveOffscreen.
s16 gOffscreenRow;
static s32 data_ov128_unused_07[2] = {1, 1}; // no code reads it; the link drops it
static inline BOOL IsNeitherFallOutNorAtStart(RibbonCharacter *character) {
    return character->mHandlerFunc != &RibbonCharacter::AdvanceFallOut && IsNotAtStartHandler(character);
}
NNSG3dResFileHeader *gRibbonStruggleAnimation;
NNSG3dResFileHeader *gRibbonWalkAnimation;
const s32 gRemovalTimerLength = 0x14;
AnimationFile gRibbonRollJumpAnimationFile(0xd308);
AnimationFile gRibbonStruggleAnimationFile(0xd30b);
// created with id 0xd30a, not read anywhere in this file.
AnimationFile gRibbonSdownAnimationFile(0xd30a);
s32 gHeightByRow[2] = {gInitialHeightByRow.mFirstRowHeight, gInitialHeightByRow.mSecondRowHeight};
static s32 data_ov128_unused_04[2] = {1, 1}; // no code reads it; the link drops it
s32 gVelocityYLimit = gInitialVelocityYLimit;
static s32 data_ov128_unused_02[2] = {1, 1}; // no code reads it; the link drops it
NNSG3dResFileHeader *gRibbonTrnedAnimation;
s32 gGravity = gInitialGravity;
s32 gLaunchSpeedX = gInitialLaunchSpeedX;
s32 gLaunchSpeedY = gInitialLaunchSpeedY;
inline RibbonCharacterFn RibbonCharacter::AdvanceMoveRightThenRiseFunc() {
    return &RibbonCharacter::AdvanceMoveRightThenRise;
}
static s32 data_ov128_unused_03[2] = {1, 1}; // no code reads it; the link drops it
BOOL RibbonCharacter::TryInitArray(s32 arrayCount) {
    gArrayCount = arrayCount;
    gArray = this;
    for (s32 index = 0; index < gArrayCount; index++) {
        if (gArray[index].TryInitModelAndAnimation() == FALSE) {
            return FALSE;
        }
        RibbonCharacter *slot = &gArray[index];
        if (index < 5) {
            gRibbonTargets[index] = slot;
        }
    }
    return TRUE;
}

void RefreshHeightByRow(s32 heightOffset) {
    gHeightByRow[0] = gInitialHeightByRow.mFirstRowHeight + (heightOffset << 12);
    gHeightByRow[1] = gInitialHeightByRow.mSecondRowHeight + (heightOffset << 12);
}

void RefreshSpeedsFromSquared(s32 squared) {
    if (squared > 10240) {
        squared = 10240;
    }
    s32 root = FX_Sqrt(squared);
    gVelocityYLimit = ((s64) root * -9216 + 0x800) >> 12;
    gGravity = ((s64) squared * 224 + 0x800) >> 12;
    gLaunchSpeedX = ((s64) root * 3072 + 0x800) >> 12;
    gLaunchSpeedY = ((s64) root * 18432 + 0x800) >> 12;
    gMaxSpeedY = ((s64) root * 21504 + 0x800) >> 12;
}

void ResetArrayAndSpeeds(u32 valueTens, s32 heightOffset) {
    RefreshSpeedsFromSquared((valueTens % 5 + valueTens / 5) * 336 + 4096);
    RefreshHeightByRow(heightOffset);
    gFallOutsRemaining = 3;
    gOffscreenCount = 0;
    gActiveCount = 0;
    gSideSwapBlockCount = 0;
    for (s32 index = 0; index < gArrayCount; index++) {
        gArray[index].ResetToStart();
        gArray[index].RefreshModelMatrix();
    }
    ResetFallMarkers(0, NULL);
}

void AdvanceArray(void) {
    for (s32 index = 0; index < gArrayCount; index++) {
        gArray[index].AdvanceHandlerAndMove();
    }
    if (gSideSwapBlockCount != 0) {
        RibbonScene::BlockSideSwap();
    } else {
        RibbonScene::UnblockSideSwap();
    }
    AdvanceFallMarkers();
}

void WriteLightsAndDrawArrayAndMarkers(void) {
    Vector firstLightDirection(0, 0, -4088);
    firstLightDirection.RotateYZ(8192);
    firstLightDirection.RotateXZ(0);
    NNS_G3dGlbLightColor(0, 0x7fff);
    NNS_G3dGlbLightVector(0, firstLightDirection.x, firstLightDirection.y, firstLightDirection.z);
    Vector secondLightDirection(0, 0, -4088);
    secondLightDirection.RotateYZ(-8192);
    NNS_G3dGlbLightColor(0, 0x7fff);
    NNS_G3dGlbLightVector(0, secondLightDirection.x, secondLightDirection.y, secondLightDirection.z);
    for (s32 index = 0; index < gArrayCount; index++) {
        gArray[index].DrawWithScaleWrapper();
    }
    DrawFallMarkers();
}

void StartArrayLaunchUp(void) {
    s32 i = 0;
    gGravity = 256;
    gVelocityYLimit = -18432;
    for (; i < gArrayCount; i++) {
        gArray[i].StartLaunchUpThenReset();
        gArray[i].RefreshModelMatrix();
    }
}

BOOL IsEveryArrayEntryAtStart(void) {
    return IsWholeArrayAtStart();
}

RibbonCharacter::RibbonCharacter() {}

RibbonCharacter::~RibbonCharacter() {
    ReleaseFileReference(&gRibbonModelFile);
    ReleaseFileReference(&gRibbonJumpAnimationFile);
    ReleaseFileReference(&gRibbonAlternateJumpAnimationFile);
    ReleaseFileReference(&gRibbonWjmpAnimationFile);
    ReleaseFileReference(&gRibbonHangUpAnimationFile);
    ReleaseFileReference(&gRibbonRollJumpEndAnimationFile);
    ReleaseFileReference(&gRibbonWalkAnimationFile);
    ReleaseFileReference(&gRibbonUnreadAnimationFile);
    ReleaseFileReference(&gRibbonJmpedAnimationFile);
    ReleaseFileReference(&gRibbonTurnAnimationFile);
    ReleaseFileReference(&gRibbonTrnedAnimationFile);
    ReleaseFileReference(&gRibbonRollJumpAnimationFile);
    ReleaseFileReference(&gRibbonStruggleAnimationFile);
    gRibbonJumpAnimation = NULL;
    gRibbonAlternateJumpAnimation = NULL;
    gRibbonWjmpAnimation = NULL;
    gRibbonHangUpAnimation = NULL;
    gRibbonRollJumpEndAnimation = NULL;
    gRibbonWalkAnimation = NULL;
    gRibbonUnreadAnimation = NULL;
    gRibbonJmpedAnimation = NULL;
    gRibbonTurnAnimation = NULL;
    gRibbonTrnedAnimation = NULL;
    gRibbonRollJumpAnimation = NULL;
    gRibbonStruggleAnimation = NULL;
}

BOOL RibbonCharacter::TryInitModelAndAnimation() {
    NNSG3dResFileHeader *modelHeader = AcquireFileHeaderWithResSetup(&gRibbonModelFile);
    gRibbonJumpAnimation = AcquireFileHeader(&gRibbonJumpAnimationFile);
    gRibbonAlternateJumpAnimation = AcquireFileHeader(&gRibbonAlternateJumpAnimationFile);
    gRibbonWjmpAnimation = AcquireFileHeader(&gRibbonWjmpAnimationFile);
    gRibbonHangUpAnimation = AcquireFileHeader(&gRibbonHangUpAnimationFile);
    gRibbonRollJumpEndAnimation = AcquireFileHeader(&gRibbonRollJumpEndAnimationFile);
    gRibbonWalkAnimation = AcquireFileHeader(&gRibbonWalkAnimationFile);
    gRibbonUnreadAnimation = AcquireFileHeader(&gRibbonUnreadAnimationFile);
    gRibbonJmpedAnimation = AcquireFileHeader(&gRibbonJmpedAnimationFile);
    gRibbonTurnAnimation = AcquireFileHeader(&gRibbonTurnAnimationFile);
    gRibbonTrnedAnimation = AcquireFileHeader(&gRibbonTrnedAnimationFile);
    gRibbonRollJumpAnimation = AcquireFileHeader(&gRibbonRollJumpAnimationFile);
    gRibbonStruggleAnimation = AcquireFileHeader(&gRibbonStruggleAnimationFile);
    BOOL result = mModelAndAnimation.TryInitModelAndAnm(modelHeader, gRibbonWalkAnimation, 0, 0, 0);
    mAnimationIndex = 0;
    if (gSceneFirstCamera != NULL) {
        gSceneFirstCamera->ProjectToScreen(&mPos, &mScreenPosX);
    }
    mGravity = 0;
    NNS_G3dMdlSetMdlDiffAll(mModelAndAnimation.mModelResource, 0x6bff);
    NNS_G3dMdlSetMdlAmbAll(mModelAndAnimation.mModelResource, 0x21d);
    ResetToStart();
    return result;
}

void RibbonCharacter::ResetToStart() {
    mPos.y = gHeightByRow[0];
    mPos.x = -589824;
    mPos.z = 0;
    mVelocity.x = gZeroVector.mX;
    mVelocity.y = gZeroVector.mY;
    mVelocity.z = gZeroVector.mZ;
    mGravity = 0;
    mModelAndAnimation.StartAnm(gRibbonWalkAnimation, 0, 0, 2048, 0);
    mHandlerFunc = &RibbonCharacter::SetYToFirstRowHeight;
}

const s32 gInitialLaunchSpeedY = 0x4800;
void RibbonCharacter::SetYToFirstRowHeight() {
    mPos.y = gHeightByRow[0];
}

BOOL RibbonCharacter::IsAtStart() {
    return IsAtStartHandler(this);
}

void RibbonCharacter::StartMoveToLeftLimit() {
    mGravity = 0;
    mPos.y = gHeightByRow[0];
    mPos.z = 0;
    mVelocity.x = 0;
    mVelocity.y = 0;
    mVelocity.z = 0;
    mModelAndAnimation.StartAnm(gRibbonJmpedAnimation, 0, 0x40000000, 2048, 0);
    mHandlerFunc = &RibbonCharacter::AdvanceMoveToLeftLimitAndTurn;
}

void RibbonCharacter::AdvanceMoveToLeftLimitAndTurn() {
    mPos.y = gHeightByRow[0];
    if (mModelAndAnimation.mAnimationResource == GetFileEntryByIndex(gRibbonJmpedAnimationFile.mData, 0)) {
        if (mModelAndAnimation.mFrameIndexCounter.IsAtEnd() != 0) {
            mModelAndAnimation.StartAnm(gRibbonWalkAnimation, 0, 0, 2048, 0);
            return;
        }
    }
    if (mModelAndAnimation.mAnimationResource == GetFileEntryByIndex(gRibbonWalkAnimationFile.mData, 0)) {
        if (mVelocity.x < 0) {
            if (mPos.x >= -458752) {
                return;
            }
            mPos.x = -458752;
            mVelocity.x = 0;
            mModelAndAnimation.StartAnm(gRibbonTurnAnimation, 0, 0x40000000, 2048, 0);
            return;
        }
        if (ApproachTargetAngle(&mRotation.mAngleY, -16384, 2048) != 0) {
            mVelocity.x = -4096;
        }
        return;
    }
    if (mModelAndAnimation.mAnimationResource == GetFileEntryByIndex(gRibbonTurnAnimationFile.mData, 0)) {
        if (mModelAndAnimation.mFrameIndexCounter.IsAtEnd() != 0) {
            mModelAndAnimation.StartAnm(gRibbonTrnedAnimation, 0, 0x40000000, 2048, 0);
            return;
        }
    }
    if (mModelAndAnimation.mAnimationResource != GetFileEntryByIndex(gRibbonTrnedAnimationFile.mData, 0)) {
        return;
    }
    if (mModelAndAnimation.mFrameIndexCounter.IsAtEnd() == 0) {
        return;
    }
    StartMoveRight();
}

void RibbonCharacter::StartMoveRight() {
    PlaceAtFirstRowAndWalkRight(this);
}

void RibbonCharacter::AdvanceMoveRightThenRise() {
    mPos.y = gHeightByRow[0];
    if (mPos.x <= -376840) {
        return;
    }
    StartRisingMove();
}

void RibbonCharacter::StartMoveToRightLimit() {
    PlaceOnRowAndWalkToRightLimit(this);
}

void RibbonCharacter::AdvanceMoveToRightLimitAndTurn() {
    mPos.y = gHeightByRow[mRow];
    if (mModelAndAnimation.mAnimationResource == GetFileEntryByIndex(gRibbonJmpedAnimationFile.mData, 0)) {
        if (mModelAndAnimation.mFrameIndexCounter.IsAtEnd() != 0) {
            mModelAndAnimation.StartAnm(gRibbonWalkAnimation, 0, 0, 2048, 0);
            return;
        }
    }
    if (mModelAndAnimation.mAnimationResource == GetFileEntryByIndex(gRibbonWalkAnimationFile.mData, 0)) {
        if (mVelocity.x > 0) {
            if (mPos.x <= 458752) {
                return;
            }
            mPos.x = 458752;
            mVelocity.x = 0;
            mModelAndAnimation.StartAnm(gRibbonTurnAnimation, 0, 0x40000000, 2048, 0);
            return;
        }
        if (ApproachTargetAngle(&mRotation.mAngleY, 16384, 2048) != 0) {
            mVelocity.x = 4096;
        }
        return;
    }
    if (mModelAndAnimation.mAnimationResource == GetFileEntryByIndex(gRibbonTurnAnimationFile.mData, 0)) {
        if (mModelAndAnimation.mFrameIndexCounter.IsAtEnd() != 0) {
            mModelAndAnimation.StartAnm(gRibbonTrnedAnimation, 0, 0x40000000, 2048, 0);
            return;
        }
    }
    if (mModelAndAnimation.mAnimationResource != GetFileEntryByIndex(gRibbonTrnedAnimationFile.mData, 0)) {
        return;
    }
    if (mModelAndAnimation.mFrameIndexCounter.IsAtEnd() == 0) {
        return;
    }
    StartMoveLeft();
}

void RibbonCharacter::StartMoveLeft() {
    mGravity = 0;
    mPos.y = gHeightByRow[mRow];
    mPos.z = 0;
    mVelocity.x = -6144;
    mVelocity.y = 0;
    mVelocity.z = 0;
    mRotation.mAngleY = -16384;
    mModelAndAnimation.StartAnm(gRibbonWalkAnimation, 0, 0, 2048, 0);
    mHandlerFunc = &RibbonCharacter::AdvanceMoveLeftThenRise;
}

const s32 gInitialVelocityYLimit = -0x2400;
NNSG3dResFileHeader *gRibbonAlternateJumpAnimation;
void RibbonCharacter::AdvanceMoveLeftThenRise() {
    mPos.y = gHeightByRow[mRow];
    if (mPos.x >= 376824) {
        return;
    }
    gSideSwapBlockCount = gSideSwapBlockCount - 1;
    StartRisingMove();
}

void RibbonCharacter::StartFallingMove() {
    mHandlerFunc = &RibbonCharacter::AdvanceFallingMove;
    AdvanceFallingMove();
}

void RibbonCharacter::AdvanceFallingMove() {
    if (mRibbonContactKind == RIBBON_TARGET_CONTACT_KIND_CROSSED) {
        StartImpulseMove();
        return;
    }
    if (mRibbonContactKind == RIBBON_TARGET_CONTACT_KIND_SMALL_OFFSET) {
        StartImpulseMoveWithEmitters();
        return;
    }
    gSceneFirstCamera->ProjectToScreen(&mPos, &mScreenPosX);
    s32 currentX = mPos.x;
    if ((currentX < -376832 && mVelocity.x < 0) || (currentX > 376832 && mVelocity.x > 0)) {
        s32 currentY = mPos.y;
        if (currentY > gHeightByRow[0]) {
            mRow = 0;
            StartLandOnRow();
            return;
        }
        if (currentY > gHeightByRow[0] - 131072) {
            if (currentX > 0) {
                mRow = 0;
                StartApproachRowHeight();
                return;
            }
        } else if (currentX > 0 && currentY < gHeightByRow[1] + 196608) {
            if (currentY > gHeightByRow[1]) {
                mRow = 1;
                StartLandOnRow();
                return;
            }
            if (currentY > gHeightByRow[1] - 131072) {
                mRow = 1;
                StartApproachRowHeight();
                return;
            }
        }
        StartSoundWithPanFromFixedX(NCS_SE_MGS_MCLASH, mPos.x + 524288);
        mVelocity.x *= -1;
    } else if (mRibbonContactKind == RIBBON_TARGET_CONTACT_KIND_ENDPOINT) {
        ClearRibbonContactKind();
        mVelocity.x *= -1;
    }
    s32 currentVelocityX = mVelocity.x;
    if (currentVelocityX > 16384) {
        ApproachTargetAngle(&mRotation.mAngleY, 16384, 3072);
    } else if (currentVelocityX < -32768) {
        ApproachTargetAngle(&mRotation.mAngleY, -16384, 3072);
    } else {
        ApproachTargetAngle(&mRotation.mAngleY, currentVelocityX, 3072);
    }
    if (mPos.y < -819200) {
        StartFallOut();
    }
}

void RibbonCharacter::StartFallOut() {
    if (gFallOutsRemaining > 1) {
        StartSoundWithPanFromFixedX(NCS_SE_MGS_MVFALL2, mPos.x + 524288);
    } else {
        StartSound2(NCS_SE_MGS_MVFALL1);
    }
    mModelAndAnimation.StartAnm(gRibbonStruggleAnimation, 0, 0, 2048, 0);
    mTimer = 40;
    mHandlerFunc = &RibbonCharacter::AdvanceFallOut;
}

void RibbonCharacter::AdvanceFallOut() {
    mTimer = mTimer - 1;
    if (mTimer == 0) {
        AddFallMarker(mScreenPosX, 192);
        gActiveCount = gActiveCount - 1;
        ApproachTargetValue(&gFallOutsRemaining, 0, 1);
        StartSound2(NCS_SE_MGM_HERU_MARIO);
        ResetToStart();
        return;
    }
    mVelocity.x = (((s64) mVelocity.x * 3072 + 0x800) >> 12);
    if (mPos.x < -442368) {
        mPos.x = -442368;
    } else if (mPos.x > 442368) {
        mPos.x = 442368;
    }
}

void RibbonCharacter::StartRisingMove() {
    mGravity = gGravity;
    mVelocity.x = gLaunchSpeedX + AdvanceRandomAndSetCallerShifted();
    if (mPos.x > 0) {
        mVelocity.x = -mVelocity.x;
    }
    mVelocity.y = mVelocity.y + MUL_FIXED12_ROUNDED(gLaunchSpeedY, 2048);
    ClearRibbonContactKind();
    mAnimationIndex = 0;
    mModelAndAnimation.StartAnm(*gRibbonAnimationTable[mAnimationIndex], 0, 0x40000000, 2048, 0);
    mModelAndAnimation.mFrameIndexCounter.mFramePosition = 0;
    StartSoundSeqWithPanFromX(0, mAnimationIndex, mPos.x);
    mHandlerFunc = &RibbonCharacter::AdvanceRisingMove;
    AdvanceRisingMove();
}

void RibbonCharacter::StartImpulseMove() {
    s32 offsetMagnitude = mCrossOffset;
    s32 halfLength = mCrossHalfLength;
    if (offsetMagnitude < 0) {
        offsetMagnitude = -offsetMagnitude;
    }
    Vector *crossDirection = &mCrossDirection;
    Vector contactVector(*crossDirection);
    {
        Vector removedPart =
            contactVector.ComputeMultiplied((((s64) mVelocity.ComputeDotProduct(contactVector) * 4608 + 0x800) >> 12));
        mVelocity -= removedPart;
    }
    s32 crossShare = FX_Div(halfLength, halfLength + offsetMagnitude);
    mGravity = gGravity;
    {
        Vector impulse = contactVector.ComputeMultiplied((((s64) gLaunchSpeedY * crossShare + 0x800) >> 12));
        mVelocity += impulse;
    }
    s32 clampedVelocityX = mVelocity.x;
    if (clampedVelocityX < -4096) {
        clampedVelocityX = -4096;
    } else if (clampedVelocityX > 4096) {
        clampedVelocityX = 4096;
    }
    mVelocity.x = clampedVelocityX;
    s32 minVelocityY = gLaunchSpeedY >> 2;
    if (mVelocity.y >= minVelocityY) {
        minVelocityY = mVelocity.y;
    }
    mVelocity.y = minVelocityY;
    ClearRibbonContactKind();
    if (mAnimationIndex != 0) {
        mAnimationIndex = 0;
    } else {
        mAnimationIndex = 1;
    }
    mModelAndAnimation.StartAnm(*gRibbonAnimationTable[mAnimationIndex], 0, 0x40000000, 2048, 0);
    mModelAndAnimation.mFrameIndexCounter.mFramePosition = 0;
    StartSoundSeqWithPanFromX(0, mAnimationIndex, mPos.x);
    mHandlerFunc = &RibbonCharacter::AdvanceRisingMove;
    AdvanceRisingMove();
}
const HeightByRow gInitialHeightByRow = {0x28000, -0x98000};
void RibbonCharacter::AdvanceRisingMove() {
    if (mVelocity.y <= 0) {
        StartFallingMove();
        return;
    }
    gSceneFirstCamera->ProjectToScreen(&mPos, &mScreenPosX);
    s32 currentX = mPos.x;
    if ((currentX < -376832 && mVelocity.x < 0) || (currentX > 376832 && mVelocity.x > 0)) {
        s32 currentY = mPos.y;
        if (currentY > gHeightByRow[0]) {
            mRow = 0;
            StartLandOnRow();
            return;
        }
        if (currentY > gHeightByRow[0] - 131072) {
            if (currentX > 0) {
                mRow = 0;
                StartApproachRowHeight();
                return;
            }
        } else if (currentX > 0 && currentY < gHeightByRow[1] + 196608) {
            if (currentY > gHeightByRow[1]) {
                mRow = 1;
                StartLandOnRow();
                return;
            }
            if (currentY > gHeightByRow[1] - 131072) {
                mRow = 1;
                StartApproachRowHeight();
                return;
            }
        }
        if (mVelocity.y > 0) {
            mAnimationIndex = 2;
            mModelAndAnimation.StartAnm(*gRibbonAnimationTable[mAnimationIndex], 0, 0x40000000, 2048, 0);
            mModelAndAnimation.mFrameIndexCounter.mFramePosition = 0;
            StartSoundSeqWithPanFromX(0, mAnimationIndex, mPos.x);
        }
        StartSoundWithPanFromFixedX(NCS_SE_MGS_MCLASH, mPos.x + 524288);
        mVelocity.x *= -1;
    } else if (mRibbonContactKind == RIBBON_TARGET_CONTACT_KIND_ENDPOINT) {
        ClearRibbonContactKind();
        mVelocity.x *= -1;
    }
    s32 currentVelocityX = mVelocity.x;
    if (currentVelocityX > 16384) {
        ApproachTargetAngle(&mRotation.mAngleY, 16384, 3072);
        return;
    }
    if (currentVelocityX < -16384) {
        ApproachTargetAngle(&mRotation.mAngleY, -16384, 3072);
        return;
    }
    ApproachTargetAngle(&mRotation.mAngleY, currentVelocityX, 3072);
}

static inline void AddEmitterEntryWithDirection(u32 emitterIndex, s32 x, s32 y, s32 z, s16 *shortDirection) {
    Vector position(x, y, z);
    KeepOrAddEmitterEntry(0, emitterIndex, position, shortDirection, 0, 0, 0);
}

static inline u32 KeepOrAddFixedIndexEmitterEntry(u32 emitterHandle, s32 x, s32 y, s32 z) {
    Vector position(x, y, z);
    return KeepOrAddEmitterEntry(emitterHandle, 8, position, 0, 0, 0, 0);
}

void RibbonCharacter::StartImpulseMoveWithEmitters() {
    s32 offsetMagnitude = mCrossOffset;
    s32 crossRatio = mCrossHalfLength;
    s16 shortDirection[3];
    if (offsetMagnitude < 0) {
        offsetMagnitude = -offsetMagnitude;
    }
    Vector *crossDirection = &mCrossDirection;
    Vector contactVector(*crossDirection);
    {
        Vector removedPart =
            contactVector.ComputeMultiplied((((s64) mVelocity.ComputeDotProduct(contactVector) * 5120 + 0x800) >> 12));
        mVelocity -= removedPart;
    }
    crossRatio = FX_Div(crossRatio, crossRatio + offsetMagnitude);
    mGravity = gGravity;
    shortDirection[0] = contactVector.x;
    shortDirection[1] = contactVector.y;
    shortDirection[2] = contactVector.z;
    AddEmitterEntryWithDirection(6, mPos.x, mPos.y, mPos.z, shortDirection);
    AddEmitterEntryWithDirection(7, mPos.x, mPos.y, mPos.z, shortDirection);
    mObjectId = KeepOrAddFixedIndexEmitterEntry(mObjectId, mPos.x, mPos.y, mPos.z);
    {
        Vector impulse = contactVector.ComputeMultiplied((((s64) gMaxSpeedY * crossRatio + 0x800) >> 12));
        mVelocity += impulse;
    }
    s32 clampedVelocityX = mVelocity.x;
    if (clampedVelocityX < -4096) {
        clampedVelocityX = -4096;
    } else if (clampedVelocityX > 4096) {
        clampedVelocityX = 4096;
    }
    mVelocity.x = clampedVelocityX;
    s32 minVelocityY = gMaxSpeedY >> 1;
    if (mVelocity.y >= minVelocityY) {
        minVelocityY = mVelocity.y;
    }
    mVelocity.y = minVelocityY;
    mLaunchVelocityY = mVelocity.y;
    ClearRibbonContactKind();
    if (mAnimationIndex != 0) {
        mAnimationIndex = 0;
    } else {
        mAnimationIndex = 1;
    }
    mModelAndAnimation.StartAnm(gRibbonRollJumpAnimation, 0, 0x40000000, 2048, 0);
    mModelAndAnimation.mFrameIndexCounter.mFramePosition = 0;
    StartSoundSeqWithPanFromX(0, 4, mPos.x);
    StartSoundWithPanFromFixedX(NCS_SE_MGS_MJUMP1, mPos.x + 524288);
    mUnk_74 = 0;
    mHandlerFunc = &RibbonCharacter::AdvanceRisingMoveWithFrameSounds;
    AdvanceRisingMoveWithFrameSounds();
}

void RibbonCharacter::AdvanceRisingMoveWithFrameSounds() {
    if (mVelocity.y <= 0) {
        StartFallingMove();
        return;
    }
    if (mModelAndAnimation.mAnimationResource == GetFileEntryByIndex(gRibbonRollJumpAnimationFile.mData, 0)) {
        if (mModelAndAnimation.mFrameIndexCounter.DoesStepPassFrame(12) != 0 ||
            mModelAndAnimation.mFrameIndexCounter.DoesStepPassFrame(24) != 0) {
            StartSoundWithPanFromFixedX(NCS_SE_MGS_MJUMP1, mPos.x + 524288);
        }
    }
    gSceneFirstCamera->ProjectToScreen(&mPos, &mScreenPosX);
    s32 currentX = mPos.x;
    if ((currentX < -376832 && mVelocity.x < 0) || (currentX > 376832 && mVelocity.x > 0)) {
        s32 currentY = mPos.y;
        if (currentY > gHeightByRow[0]) {
            mRow = 0;
            StartLandOnRow();
            return;
        }
        if (currentY > gHeightByRow[0] - 131072) {
            if (currentX > 0) {
                mRow = 0;
                StartApproachRowHeight();
                return;
            }
        } else if (currentX > 0 && currentY < gHeightByRow[1] + 196608) {
            if (currentY > gHeightByRow[1]) {
                mRow = 1;
                StartLandOnRow();
                return;
            }
            if (currentY > gHeightByRow[1] - 131072) {
                mRow = 1;
                StartApproachRowHeight();
                return;
            }
        }
        if (mVelocity.y > 0) {
            mAnimationIndex = 2;
            mModelAndAnimation.StartAnm(*gRibbonAnimationTable[mAnimationIndex], 0, 0x40000000, 2048, 0);
            mModelAndAnimation.mFrameIndexCounter.mFramePosition = 0;
            StartSoundSeqWithPanFromX(0, mAnimationIndex, mPos.x);
        }
        StartSoundWithPanFromFixedX(NCS_SE_MGS_MCLASH, mPos.x + 524288);
        mVelocity.x *= -1;
    } else if (mRibbonContactKind == RIBBON_TARGET_CONTACT_KIND_ENDPOINT) {
        ClearRibbonContactKind();
        mVelocity.x *= -1;
    }
    s32 currentVelocityX = mVelocity.x;
    if (currentVelocityX > 16384) {
        ApproachTargetAngle(&mRotation.mAngleY, 24576, 3072);
        return;
    }
    if (currentVelocityX < -16384) {
        ApproachTargetAngle(&mRotation.mAngleY, -24576, 3072);
        return;
    }
    ApproachTargetAngle(&mRotation.mAngleY, currentVelocityX, 3072);
}

void RibbonCharacter::StartLandOnRow() {
    mHandlerFunc = &RibbonCharacter::AdvanceLandOnRow;
    AdvanceLandOnRow();
}

void RibbonCharacter::AdvanceLandOnRow() {
    if (mPos.x > 0) {
        s16 row = mRow;
        s32 currentY = mPos.y;
        if (currentY <= gHeightByRow[row]) {
            if (row == gOffscreenRow) {
                StartMoveOffscreen();
            } else {
                StartMoveToRightLimit();
            }
            StartSoundWithPanFromFixedX(NCS_SE_MGS_MLAND, mPos.x + 524288);
        } else {
            s32 secondRowLimit = gHeightByRow[1] + 196608;
            if (currentY >= secondRowLimit) {
                if (row == 1) {
                    mPos.y = secondRowLimit;
                }
            }
        }
    } else {
        if (mPos.y <= gHeightByRow[0]) {
            StartSoundWithPanFromFixedX(NCS_SE_MGS_MLAND, mPos.x + 524288);
            StartMoveToLeftLimit();
            return;
        }
    }
    if (mPos.x > 458752) {
        mPos.x = 458752;
        mVelocity.x = 0;
        return;
    }
    if (mPos.x < -458752) {
        mPos.x = -458752;
        mVelocity.x = 0;
    }
}

void RibbonCharacter::StartApproachRowHeight() {
    mVelocity.x = gZeroVector.mX;
    mVelocity.y = gZeroVector.mY;
    mVelocity.z = gZeroVector.mZ;
    mModelAndAnimation.StartAnm(gRibbonHangUpAnimation, 0, 0x40000000, 2048, 0);
    StartSoundSeqWithPanFromX(0, 23, mPos.x);
    mHandlerFunc = &RibbonCharacter::AdvanceApproachRowHeight;
    mPos.y = mPos.y + 131072;
    AdvanceApproachRowHeight();
}

const s32 gInitialLaunchSpeedX = 0xc00;
s32 gMaxSpeedY = gInitialMaxSpeedY;
const s32 gInitialMaxSpeedY = 0x5400;
void RibbonCharacter::AdvanceApproachRowHeight() {
    ApproachTargetValue(&mPos.y, gHeightByRow[mRow], 16384);
    if (mPos.x > 0) {
        ApproachTargetAngle(&mRotation.mAngleY, 16384, 4096);
    } else {
        ApproachTargetAngle(&mRotation.mAngleY, -16384, 4096);
    }
    mVelocity.x = 0;
    mVelocity.y = 0;
    if (mModelAndAnimation.mAnimationResource != GetFileEntryByIndex(gRibbonHangUpAnimationFile.mData, 0)) {
        return;
    }
    if (mModelAndAnimation.mFrameIndexCounter.IsAtEnd() == 0) {
        return;
    }
    if (mRow == gOffscreenRow) {
        StartMoveOffscreen();
    } else {
        StartMoveToRightLimit();
    }
}

void RibbonCharacter::StartMoveOffscreen() {
    mPos.y = gHeightByRow[mRow];
    mVelocity.x = 0;
    mVelocity.y = 0;
    StartSoundSeqWithPanFromX(0, 16, mPos.x);
    mModelAndAnimation.StartAnm(gRibbonRollJumpEndAnimation, 0, 0x40000000, 2048, 0);
    gSideSwapBlockCount = gSideSwapBlockCount + 1;
    mHandlerFunc = &RibbonCharacter::AdvanceMoveOffscreenThenReset;
    AdvanceMoveOffscreenThenReset();
}

// objects that left the start state and have not yet fallen out or gone offscreen.
s32 gActiveCount;
const s32 gInitialGravity = 0xe0;
void RibbonCharacter::AdvanceMoveOffscreenThenReset() {
    s32 screenColumn;
    s32 screenRow;
    s32 rowHeight = gHeightByRow[mRow];
    if (mPos.y <= rowHeight) {
        mPos.y = rowHeight;
        mVelocity.y = 0;
    }
    if (mModelAndAnimation.mAnimationResource == GetFileEntryByIndex(gRibbonRollJumpEndAnimationFile.mData, 0)) {
        ApproachTargetAngleByDivisorNoMin(&mRotation.mAngleY, 0, 2, 4096);
        if (mModelAndAnimation.mFrameIndexCounter.IsAtEnd() == 0) {
            return;
        }
        mModelAndAnimation.StartAnm(gRibbonWalkAnimation, 0, 0, 2048, 0);
        return;
    }
    if (mPos.x > 0) {
        ApproachTargetValue(&mVelocity.x, 16384, 2048);
        ApproachTargetValueHalfword(&mRotation.mAngleY, 16384, 4096);
    } else {
        ApproachTargetValue(&mVelocity.x, -16384, 2048);
        ApproachTargetValueHalfword(&mRotation.mAngleY, -16384, 4096);
    }
    if (mPos.x <= 589824 && mPos.x >= -589824) {
        return;
    }
    StartSoundWithPanFromFixedX(NCS_SE_MGS_GOLSTA, 1048576);
    ApproachTargetValue(&gOffscreenCount, 9999, 1);
    gActiveCount = gActiveCount - 1;
    gSideSwapBlockCount = gSideSwapBlockCount - 1;
    if (mPos.y > 0) {
        gSceneSecondCamera->ProjectToScreenInts(&mPos, &screenColumn, &screenRow);
        screenRow = screenRow - (GetScreenGap() + 192);
    } else {
        gSceneFirstCamera->ProjectToScreenInts(&mPos, &screenColumn, &screenRow);
    }
    screenRow = screenRow - 32;
    AddStackedPopup(screenRow << 12, (s16) gOffscreenCount);
    gStartPositionIndex = gStartPositionIndex + 1;
    if (gStartPositionIndex >= 6) {
        gStartPositionIndex = 0;
    }
    const StartPosition *startPosition = &gStartPositions[gStartPositionIndex];
    mPos.x = startPosition->mX;
    mPos.y = startPosition->mY;
    mPos.z = startPosition->mZ;
    mVelocity.x = gZeroVector.mX;
    mVelocity.y = gZeroVector.mY;
    mVelocity.z = gZeroVector.mZ;
    ResetToStart();
}

void RibbonCharacter::StartLaunchUpThenReset() {
    StartStruggleUnlessStartOrOffscreen(this);
}

void RibbonCharacter::ResetIfBelowBottom() {
    if (mPos.y >= -0x120000) {
        return;
    }
    mVelocity.y = 0;
    ResetToStart();
}

void RibbonCharacter::AdvanceVelocityAndPosition() {
    ApproachTargetValue(&mVelocity.y, gVelocityYLimit, mGravity);
    mPos += mVelocity;
}

void RibbonCharacter::AdvanceHandlerAndMove() {
    mPrevPos.x = mPos.x;
    mPrevPos.y = mPos.y;
    mPrevPos.z = mPos.z;
    if (mHandlerFunc) {
        (this->*mHandlerFunc)();
    }
    AdvanceVelocityAndPosition();
    if (mVelocity.y > MUL_FIXED12_ROUNDED(mLaunchVelocityY, 2891)) {
        if (mModelAndAnimation.mAnimationResource == GetFileEntryByIndex(gRibbonRollJumpAnimationFile.mData, 0)) {
            s32 currentZ = mPos.z;
            s32 currentY = mPos.y;
            s32 currentX = mPos.x;
            u32 objectId = mObjectId;
            {
                Vector position(currentX, currentY, currentZ);
                objectId = KeepOrAddEmitterEntry(objectId, 8, position, NULL, NULL, NULL, NULL);
            }
            mObjectId = objectId;
        }
    }
    RefreshModelMatrix();
    mModelAndAnimation.mFrameIndexCounter.AdvanceFrame();
}

void RibbonCharacter::RefreshModelMatrix() {
    WriteTranslationMatrix(&gScratchMatrix, mPos.x, mPos.y, mPos.z);
    ConcatRotationMatrixY(&gScratchMatrix, mRotation.mAngleY);
    mModelAndAnimation.mDrawMatrix = gScratchMatrix;
}

void RibbonCharacter::DrawWithScaleWrapper() {
    ModelRenderDefaultScaleAnimation *modelAndAnimation = &mModelAndAnimation;
    modelAndAnimation->DrawWithScale(&gRibbonModelDrawScale);
}

Vector *RibbonCharacter::GetPosition() {
    return &mPos;
}

Vector *RibbonCharacter::GetPrevPosition() {
    return &mPrevPos;
}

BOOL RibbonCharacter::IsCrossable() {
    return IsNeitherFallOutNorAtStart(this);
}

Vector *RibbonCharacter::GetVelocity() {
    return &mVelocity;
}
