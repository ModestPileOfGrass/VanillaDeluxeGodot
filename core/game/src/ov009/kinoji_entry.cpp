#include "ov009/kinoji_entry.h"
#include "autoload_2/process_kinds.h"
#include "main/sound_requests.h"
#include "ov009/common.h"
#include "autoload_3/scratch_matrix.h"
#include "autoload_2/process_create_delete.h"
#include "main/file_slot_loading.h"
#include "main/kind_overlays.h"
#include "types.h"
#include "main/sub_oam_entries.h"
#include "main/display_and_geometry_init.h"
#include "ov000/tile_map_view_ov000.h"
#include "fixed12.h"
#include "ov009/peach.h"
#include "ov009/title_character.h"
#include "fixed_vector_math_2.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "angle.h"

// Frames each random motion kind runs at least before the next starts; the first two kinds also wait for landing.
#define KINOJI_ENTRY_VERTICAL_ONLY_FRAMES 0x1e
#define KINOJI_ENTRY_COSINE_X_FRAMES 0x3c
#define KINOJI_ENTRY_SINE_X_COSINE_Y_FRAMES 0x19
#define KINOJI_ENTRY_SINE_X_FRAMES 0x19

// KinojiEntry.mState: not drawn; the handler waits for the creator state and the entry's frame count, then starts the
// jump.
#define KINOJI_ENTRY_STATE_INACTIVE 0
// KinojiEntry.mState: moves x toward the table row's target while the vertical motion runs.
#define KINOJI_ENTRY_STATE_JUMP_TO_TARGET 1
// KinojiEntry.mState: runs one of the random motion kinds.
#define KINOJI_ENTRY_STATE_RANDOM_MOTION 2
// KinojiEntry.mState: motion kinds 4 and 5; kind 5 moves toward the point (0xc0000, -0x8a000).
#define KINOJI_ENTRY_STATE_TOWARD_POINT 3
ProcessKindRecord gKinojiRecord = {{CreateKinoji, PROCESS_KIND_KINOJI, 0x12d}, LoadKinojiFiles};

const KinojiEntryTableRow gKinojiEntryTable[5] = {
    {0xa4, 0, -0x80, 0xa8, 0, -0x8d, 0x1e, 0}, {0xd2, 0, -0x80, 0xc5, 0, -0x8c, 0x23, 0},
    {0xaa, 0, -0x87, 0xa8, 0, -0x92, 0x19, 0}, {0x93, 0, -0x83, 0x96, 0, -0x90, 0x14, 0},
    {0xaa, 0, -0x80, 0xae, 0, -0x92, 0x14, 0},
};

Kinoji *gKinoji;

KinojiEntryFn gKinojiEntryStateHandlers[4] = {
    &KinojiEntry::StartJumpAfterFrames,
    &KinojiEntry::AdvanceJumpToTarget,
    &KinojiEntry::AdvanceRandomMotion,
    &KinojiEntry::AdvanceTowardPoint,
};

void AddSineScaledToValue(s32 *value, s32 factor, s16 angle) {
    s32 sineValue = FX_SinIdx((u16) angle);
    *value = *value + MUL_FIXED12_ROUNDED(sineValue, factor);
}

void AddCosineScaledToValue(s32 *value, s32 factor, s16 angle) {
    s32 cosineValue = FX_CosIdx((u16) angle);
    *value = *value + MUL_FIXED12_ROUNDED(cosineValue, factor);
}

Process *CreateKinoji(void) {
    return new Kinoji();
}

Kinoji::Kinoji() {
    mCreator = NULL;
}

Kinoji::~Kinoji() {}

KinojiEntry::KinojiEntry() {
    mState = KINOJI_ENTRY_STATE_INACTIVE;
}

KinojiEntry::~KinojiEntry() {}

s32 Kinoji::TryInitOnCreate() {
    if (!TryCreateFittedHeap(0x80, gProcessHeap)) {
        return FALSE;
    }
    gKinoji = this;
    ResetTitleKinoji(this);
    return TRUE;
}

BOOL Kinoji::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *modelFile = FindSlotFileData(FILE_ENEMY_KINOJI_NSBMD);
    NNSG3dResFileHeader *animationFile = FindSlotFileData(FILE_ENEMY_KINOJI_NSBCA);
    return mKinojiNsbmdAndNsbca.TryInitModelAndAnm(modelFile, animationFile, 0, 0, 0) != 0;
}

s32 Kinoji::Release() {
    gKinoji = NULL;
    return TRUE;
}

s32 Kinoji::DrawObject() {
    if (mCreator->mChildrenHidden != 0) {
        return TRUE;
    }
    for (s32 entryIndex = 0; entryIndex < 5; entryIndex++) {
        if (mEntries[entryIndex].mState != KINOJI_ENTRY_STATE_INACTIVE) {
            Vector scaleVector(mEntries[entryIndex].mScale, mEntries[entryIndex].mScale, mEntries[entryIndex].mScale);
            WriteTranslationMatrix(&gScratchMatrix, mEntries[entryIndex].mPos.x, mEntries[entryIndex].mPos.y,
                                   mEntries[entryIndex].mPos.z);
            ConcatRotationMatrixZ(&gScratchMatrix, mEntries[entryIndex].mAngleZ);
            ConcatRotationMatrixY(&gScratchMatrix, mEntries[entryIndex].mAngle);
            mKinojiNsbmdAndNsbca.DrawWithMatrixAndScale(&gScratchMatrix, &scaleVector);
        }
    }
    return TRUE;
}

s32 Kinoji::AdvanceOnExecute() {
    if (mCreator->mSkipUpdate != 0) {
        return TRUE;
    }
    for (s32 entryIndex = 0; entryIndex < 5; entryIndex++) {
        mEntries[entryIndex].AdvanceState();
    }
    mKinojiNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
    return TRUE;
}

void ResetTitleKinoji(Kinoji *kinoji) {
    kinoji->mKinojiNsbmdAndNsbca.StartAnimation(0, 0, 0x800, 0);
    for (s32 entryIndex = 0; entryIndex < 5; entryIndex++) {
        kinoji->mEntries[entryIndex].InitFromTable(entryIndex);
    }
}

BOOL LoadKinojiFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_KINOJI_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_KINOJI_NSBCA, 0);
    return TRUE;
}

void KinojiEntry::AdvanceState() {
    if (gKinojiEntryStateHandlers[mState]) {
        (this->*gKinojiEntryStateHandlers[mState])();
    }
}

void KinojiEntry::StartJumpAfterFrames() {
    if (gKinoji->mCreator->mState != TITLE_SEQUENCE_KOOPAJR_AFTER_FRAMES) {
        return;
    }
    mWaitFrames = mWaitFrames + 1;
    if (mWaitFrames <= mTableIndex * 15 + 8) {
        return;
    }
    mState = KINOJI_ENTRY_STATE_JUMP_TO_TARGET;
    mMotionQuadraticCoefficient = 0x10;
    mWaitFrames = 0;
    StartMotion(KINOJI_ENTRY_MOTION_KIND_COSINE_X, 0x87);
    const KinojiEntryTableRow *tableRow = &gKinojiEntryTable[mTableIndex];
    mLandingY = tableRow->mLandingY << 12;
}

void KinojiEntry::AdvanceJumpToTarget() {
    const KinojiEntryTableRow *tableRow = &gKinojiEntryTable[mTableIndex];
    ApproachTargetValueByFractionNoMin(&mPos.x, tableRow->mTargetX << 12, 0xa000, 0x4cd);
    if (AdvanceVerticalMotion()) {
        mState = KINOJI_ENTRY_STATE_RANDOM_MOTION;
        mMotionQuadraticCoefficient = 0x29;
        mWaitFrames = 0;
        StartMotion(KINOJI_ENTRY_MOTION_KIND_VERTICAL_ONLY, 0x11f);
        mWaitLimit = AdvanceRandomAndSetCaller() >> 16 & 0xff;
    }
    ApproachTargetValue(&mScale, 0x11f, 0x29);
    mMotionFrames = mMotionFrames + 1;
}

void KinojiEntry::AdvanceRandomMotion() {
    switch (mMotionKind) {
        case KINOJI_ENTRY_MOTION_KIND_VERTICAL_ONLY:
            if (AdvanceVerticalMotion() && mMotionFrames > KINOJI_ENTRY_VERTICAL_ONLY_FRAMES) {
                StartRandomMotion(KINOJI_ENTRY_MOTION_KIND_SINE_X_COSINE_Y, KINOJI_ENTRY_MOTION_KIND_SINE_X, 0, 1);
            }
            break;
        case KINOJI_ENTRY_MOTION_KIND_COSINE_X:
            AddCosineScaledToValue(&mPos.x, 0x4cd, mAngle);
            if (AdvanceVerticalMotion() && mMotionFrames > KINOJI_ENTRY_COSINE_X_FRAMES) {
                StartRandomMotion(KINOJI_ENTRY_MOTION_KIND_SINE_X_COSINE_Y, KINOJI_ENTRY_MOTION_KIND_SINE_X, 0, 1);
            }
            break;
        case KINOJI_ENTRY_MOTION_KIND_SINE_X_COSINE_Y: {
            s32 distancePerCall = mDirectionSign * 0x4cd;
            AddSineScaledToValue(&mPos.x, distancePerCall, mAngle);
            AddCosineScaledToValue(&mPos.y, distancePerCall, mAngle);
            ClampPosYToArea();
            if (mMotionFrames > KINOJI_ENTRY_SINE_X_COSINE_Y_FRAMES) {
                StartRandomMotion(KINOJI_ENTRY_MOTION_KIND_VERTICAL_ONLY, KINOJI_ENTRY_MOTION_KIND_COSINE_X, 0x11f, 0);
            }
            break;
        }
        case KINOJI_ENTRY_MOTION_KIND_SINE_X:
            AddSineScaledToValue(&mPos.x, mDirectionSign << 11, mAngle);
            ClampPosYToArea();
            if (mMotionFrames > KINOJI_ENTRY_SINE_X_FRAMES) {
                StartRandomMotion(KINOJI_ENTRY_MOTION_KIND_VERTICAL_ONLY, KINOJI_ENTRY_MOTION_KIND_COSINE_X, 0x171, 0);
            }
            break;
    }
    ClampPosX();
    if (gKinoji->mCreator->mState >= TITLE_SEQUENCE_WINDOW_DISABLED) {
        if (mWaitFrames > mWaitLimit && mMotionFrames == 0) {
            mWaitFrames = 0;
            mState = KINOJI_ENTRY_STATE_TOWARD_POINT;
            mMotionKind = KINOJI_ENTRY_MOTION_KIND_SINE_X_SWAY;
            mAngle = ANGLE_QUARTER_TURN;
            mWaitLimit = (AdvanceRandomAndSetCaller() >> 16 & 0xff) + 0x3c;
            mDirectionSign = mDirectionSign == 1 ? -1 : 1;
            gKinoji->mKinojiNsbmdAndNsbca.mFrameIndexCounter.mSpeedPerCall = 0x2000;
        }
        mWaitFrames = mWaitFrames + 1;
    }
    mAngle = mAngle + 0x666;
    mMotionFrames = mMotionFrames + 1;
}

void KinojiEntry::AdvanceTowardPoint() {
    if (mMotionKind == KINOJI_ENTRY_MOTION_KIND_SINE_X_SWAY) {
        if (ApproachTargetAngle(&mAngle, 0x1000, 0x222)) {
            if (ApproachTargetAngle(&mAngleZ, mAngleZTarget, 0x500)) {
                mAngleZTarget *= -1;
            }
            if (mWaitFrames > mWaitLimit) {
                s32 entryIndex;
                KinojiEntry *entryPtr = gKinoji->mEntries;
                for (entryIndex = 0; entryIndex < 5; entryIndex++, entryPtr++) {
                    if (entryPtr->mState == KINOJI_ENTRY_STATE_RANDOM_MOTION) {
                        return;
                    }
                }
                mWaitFrames = 0;
                mMotionKind = KINOJI_ENTRY_MOTION_KIND_TOWARD_POINT;
                gKinoji->mKinojiNsbmdAndNsbca.mFrameIndexCounter.mSpeedPerCall = 0x1000;
                mAngleZ = 0;
            }
            mWaitFrames = mWaitFrames + 1;
        } else {
            AddSineScaledToValue(&mPos.x, mDirectionSign * 0x19a, mAngle);
            ClampPosX();
        }
    } else if (mMotionKind == KINOJI_ENTRY_MOTION_KIND_TOWARD_POINT) {
        Vector targetPoint(0xc0000, -0x8a000, 0x1000);
        const KinojiEntryTableRow *tableRow = &gKinojiEntryTable[mTableIndex];
        s32 lengthPerCall = (tableRow->mSpeedPercent << 12) / 100;
        mTargetAngle = ComputeAngleToPoint(&mPos, &targetPoint);
        ApproachTargetAngle(&mAngle, mTargetAngle, 0x222);
        s32 reachedBits = 0x11;
        if (mPos.x < 0xbb000 || mPos.x > 0xc5000) {
            AddSineScaledToValue(&mPos.x, lengthPerCall, mAngle);
            reachedBits = reachedBits & 0x10;
        }
        if (mPos.y < -0x8a000) {
            reachedBits = reachedBits & 1;
            mPos.y = mPos.y + 0x19a;
        }
        if (reachedBits == 0x11) {
            mState = KINOJI_ENTRY_STATE_INACTIVE;
            mWaitFrames = 0;
            mMotionFrames = 0;
        }
    }
    ClampPosYToArea();
}

s16 KinojiEntry::ComputeAngleToPoint(Vector *fromPoint, Vector *toPoint) {
    return ComputeAngleFromComponents(toPoint->x - fromPoint->x, toPoint->y - fromPoint->y);
}

BOOL KinojiEntry::AdvanceVerticalMotion() {
    s32 offsetY =
        mMotionLinearCoefficient * mMotionFrames - (mMotionQuadraticCoefficient * (mMotionFrames * mMotionFrames) >> 1);
    mPos.y = mPos.y + offsetY;
    if (offsetY < 0 && mPos.y < mLandingY) {
        mPos.y = mLandingY;
        return TRUE;
    }
    return FALSE;
}

void KinojiEntry::StartMotion(s32 motionKind, s32 linearCoefficient) {
    mMotionKind = motionKind;
    mMotionFrames = 0;
    mMotionLinearCoefficient = linearCoefficient;
    mLandingY = mPos.y;
}

void KinojiEntry::StartRandomMotion(s32 motionKind, s32 otherMotionKind, s32 linearCoefficient, u8 pickDirection) {
    if ((AdvanceRandomAndSetCaller() >> 16 & 1) == 0) {
        motionKind = otherMotionKind;
    }
    StartMotion(motionKind, linearCoefficient);
    if (pickDirection == 0) {
        return;
    }
    mDirectionSign = (AdvanceRandomAndSetCaller() >> 16 & 1) != 0 ? 1 : -1;
}

void KinojiEntry::ClampPosX() {
    if (mPos.x < 0x78000) {
        mPos.x = 0x78000;
        return;
    }
    if (mPos.x > 0xc3000) {
        mPos.x = 0xc3000;
    }
}

void KinojiEntry::ClampPosYToArea() {
    s32 posY = mPos.y;
    if (posY < -0x92000) {
        mPos.y = -0x92000;
        return;
    }
    s32 offsetX = mPos.x - 0xbb000;
    s32 offsetY = posY + 0x17f000;
    s32 maxOffsetYSquared = 0xec64000 - MUL_FIXED12_ROUNDED(offsetX, offsetX);
    if (MUL_FIXED12_ROUNDED(offsetY, offsetY) <= maxOffsetYSquared) {
        return;
    }
    mPos.y = FX_Sqrt(maxOffsetYSquared) - 0x17f000;
}

void KinojiEntry::InitFromTable(s32 tableIndex) {
    u32 startY;
    mState = KINOJI_ENTRY_STATE_INACTIVE;
    const KinojiEntryTableRow *tableRow = &gKinojiEntryTable[tableIndex];
    startY = tableRow->mStartY;
    mPos.x = tableRow->mStartX << 12;
    mPos.y = startY << 12;
    mPos.z = -0x64000;
    mScale = 0x66;
    mWaitFrames = 0;
    mMotionFrames = 0;
    mTableIndex = tableIndex;
    mMotionKind = KINOJI_ENTRY_MOTION_KIND_COSINE_X;
    mDirectionSign = 1;
    mAngleZ = 0;
    mAngleZTarget = ANGLE_EIGHTH_TURN;
}
