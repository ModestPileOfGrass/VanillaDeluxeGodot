#include "ov070/keronpa.h"
#include "ov070/keronpa_creator.h"
#include "ov070/keronpa_body.h"
#include "ov000/reactive_object.h"
#include "main/file_slot_loading.h"
#include "ov070/common.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
#include "main/file_slot.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "types.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "main/sound_requests.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "heap_block_free_and_resize.h"
#include "fixed_arctangent.h"
#include "autoload_3/scratch_matrix.h"
#include "timing.h"
#include "main/sound_ids.h"

inline KeronpaFn Keronpa::GetAdvanceShootSegmentFromDrawObject() {  // PORT: by value, was a reference to a temporary
    return &Keronpa::AdvanceShootSegment;
}
// Not read. The data order of this file needs this object here; what it held is not known.
static const s32 sUnreadPair[2] = {1, 2};

static inline KeronpaFn GetAdvanceShootSegmentFromAdvanceChase();  // PORT: by value, was a reference to a temporary
static inline KeronpaFn GetAdvanceChaseFromAdvanceShootSegment();  // PORT: by value, was a reference to a temporary
static inline KeronpaFn GetAdvanceShootSegmentFromDrawObject();  // PORT: by value, was a reference to a temporary

ProcessKindRecord gKeronpaRecord = {{CreateKeronpa, 0x6c, 0x7c}, LoadKeronpaAndKeronpaBodyFiles};

Process *CreateKeronpa(void) {
    return new Keronpa;
}

BOOL LoadKeronpaAndKeronpaBodyFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_KERONPA_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_KERONPA_NSBCA, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_KERONPA_BODY_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_KERONPA_BODY_NSBTP, 0);
    LoadKeronpaBodyFiles();
    return TRUE;
}

BOOL Keronpa::TryCreateModelsOrLocateTexture() {
    if (mKeronpaNsbmdAndNsbca.TryInitModelAndAnm(FindSlotFileData(FILE_ENEMY_KERONPA_NSBMD),
                                                 FindSlotFileData(FILE_ENEMY_KERONPA_NSBCA), 0, 0, 0) == 0) {
        return FALSE;
    }
    if (mKeronpaBodyNsbmd.InitModelRenderObject(FindSlotFileData(FILE_ENEMY_KERONPA_BODY_NSBMD), 0, 0) == 0) {
        return FALSE;
    }
    if (((AnimationHolder *) &mKeronpaBodyNsbtp)
            ->InitAnimationObject(&mKeronpaBodyNsbmd.mRenderObject, FindSlotFileData(FILE_ENEMY_KERONPA_BODY_NSBTP), 0,
                                  mKeronpaBodyNsbmd.mTextureResource) == 0) {
        return FALSE;
    }
    mKeronpaBodyNsbtp.mAnimationObject->mFrame = 0;
    return TRUE;
}

BOOL Keronpa::SetCurrentFunc(KeronpaFn newFunc, s32 funcArgument) {
    if (mCurrentFunc != newFunc) {
        if (mCurrentFunc != 0) {
            mCurrentFuncStep = -1;
            (this->*mCurrentFunc)(funcArgument);
        }
        mCurrentFunc = newFunc;
        mCurrentFuncStep = 0;
        (this->*mCurrentFunc)(funcArgument);
    }
    return TRUE;
}

void Keronpa::AdvanceCurrentFunc(s32 funcArgument) {
    (this->*mCurrentFunc)(funcArgument);
}

void Keronpa::InitTrail() {
    PlaneVector *entry = mTrail;
    PlaneVector *trailEnd = entry + 64;
    do {
        s32 verticalPosition = mPos.y;
        entry->mX = mPos.x;
        entry->mY = verticalPosition;
        entry++;
    } while (entry < trailEnd);
}

void Keronpa::WriteOffsetToNearestPlayer(PlaneVector *offset) {
    s32 horizontalOffset;
    s32 verticalOffset;
    if (FindNearestSlotObject(&horizontalOffset, &verticalOffset) == NULL) {
        offset->mX = 0;
        offset->mY = 0;
    } else {
        s32 horizontalCopy = horizontalOffset;
        s32 verticalCopy = verticalOffset;
        offset->mX = horizontalCopy << 12;
        offset->mY = verticalCopy << 12;
    }
}

u16 Keronpa::RefreshAimAngle() {
    PlaneVector offset;
    WriteOffsetToNearestPlayer(&offset);
    u16 angle = FX_Atan2Idx(offset.mY, offset.mX);
    mAimAngle = angle;
    return angle;
}

void Keronpa::UpdateChaseVelocity() {
    mPos += *&mVelocity;
    u16 angle = RefreshAimAngle();
    Vector *prevPos = &mPrevPos;
    mPos.x = prevPos->x;
    mPos.y = prevPos->y;
    mPos.z = prevPos->z;
    s32 tableIndex = angle >> 4;
    s32 nextVelocityHorizontal = mVelocity.x + (FX_SinCosTable_[tableIndex * 2 + 1] >> 5);
    if (nextVelocityHorizontal < -0x1100) {
        nextVelocityHorizontal = -0x1100;
    } else if (nextVelocityHorizontal > 0x1100) {
        nextVelocityHorizontal = 0x1100;
    }
    mVelocity.x = nextVelocityHorizontal;
    mTargetVelocity.x = nextVelocityHorizontal;
    s32 nextVelocityVertical = mVelocity.y + (FX_SinCosTable_[tableIndex * 2] >> 5);
    if (nextVelocityVertical < -0x1100) {
        nextVelocityVertical = -0x1100;
    } else if (nextVelocityVertical > 0x1100) {
        nextVelocityVertical = 0x1100;
    }
    mVelocity.y = nextVelocityVertical;
    mTargetVelocity.y = nextVelocityVertical;
}

BOOL Keronpa::AdvanceChase(s32 funcArgument) {
    s8 step = mCurrentFuncStep;
    if (step == 0) {
        mCurrentFuncStep = step + 1;
    } else if (step != -1) {
        UpdateChaseVelocity();
        AdvancePosByVelocity();
        if (mTimer != 0) {
            mTimer = mTimer - 1;
        }
        if (mTimer == 0) {
            if (mSegmentsRemaining != 0) {
                SetCurrentFunc(GetAdvanceShootSegmentFromAdvanceChase(), 0);
            } else {
                SetCurrentFunc(&Keronpa::AdvanceBurst, 0);
            }
        }
    }
    return TRUE;
}

inline KeronpaFn Keronpa::GetAdvanceChaseFromAdvanceShootSegment() {  // PORT: by value, was a reference to a temporary
    return &Keronpa::AdvanceChase;
}

BOOL Keronpa::AdvanceShootSegment(s32 funcArgument) {
    s8 step = mCurrentFuncStep;
    if (step == 0) {
        mCurrentFuncStep = step + 1;
        RefreshAimAngle();
        mTimer = 0x20;
        mKeronpaNsbmdAndNsbca.StartAnimation(1, 0x40000000, 0x1000, 0);
    } else if (step != -1) {
        mTimer = mTimer - 1;
        if (mTimer == 1) {
            s32 tableIndex = mAimAngle >> 4;
            Vector shotPos(mPos.x + (FX_SinCosTable_[tableIndex * 2 + 1] << 2),
                           mPos.y + (FX_SinCosTable_[tableIndex * 2] << 2), mPos.z + 0x20000);
            KeronpaBody *shotObject =
                (KeronpaBody *) CreateWithStartValues(PROCESS_KIND_KERONPA_BODY, 0, &shotPos, NULL, NULL, NULL);
            if (shotObject != NULL) {
                StartSoundId(SE_EMY_BUBBLE, &mPos);
                shotObject->SetVelocityFactorsFromAngle(mAimAngle);
            }
        } else if (mTimer == 0) {
            mSegmentsRemaining = mSegmentsRemaining - 1;
            mTimer = 0xc0;
            SetCurrentFunc(GetAdvanceChaseFromAdvanceShootSegment(), 0);
        }
    }
    return TRUE;
}

const ColliderParams gKeronpaColliderParams = {0, 0, 0x8000, 0x8000, 5, 0, 0x93, 0x402, 0, ResolveEnemyOrPlayerContact};

BOOL Keronpa::AdvanceBurst(s32 funcArgument) {
    s8 step = mCurrentFuncStep;
    if (step == 0) {
        mCurrentFuncStep = step + 1;
        mTimer = 0x10;
        mCollider.RemoveFromColliderList();
        CreateEmitterAt(0x13, &mPos);
        CreateEmitterAt(0x14, &mPos);
        CreateEmitterAt(0x15, &mPos);
        CreateEmitterAt(0x16, &mPos);
        CreateEmitterAt(0x17, &mPos);
        CreateEmitterAt(0x18, &mPos);
        CreateEmitterAt(0x19, &mPos);
        StartSoundId(SE_EMY_BH_BOMB, &mPos);
        mCollider.mParams.mSecondCategoryMask = 0;
        mCollider.mParams.mHalfWidth = 0x12000;
        mCollider.mParams.mHalfHeight = 0x12000;
        mFlags = 0x67f0;
        mUnk_2c8 = 0;
    } else if (step != -1) {
        mCollider.AddToColliderList();
        mTimer = mTimer - 1;
        if (mTimer == 0) {
            RequestEnd();
        }
    }
    return TRUE;
}

BOOL Keronpa::AdvanceFall(s32 funcArgument) {
    s8 step = mCurrentFuncStep;
    if (step == 0) {
        mCurrentFuncStep = step + 1;
        mCollider.RemoveFromColliderList();
        mVelocity.x = 0;
        mVelocity.y = 0x3000;
        mVelocity.z = 0;
        mTargetVelocity.x = 0;
        mTargetVelocity.y = -0x4000;
        mTargetVelocity.z = 0;
        mVerticalAcceleration = -0x300;
    } else if (step != -1) {
        s32 nextSpacing = mSegmentSpacing - 1;
        if (nextSpacing < 2) {
            nextSpacing = 2;
        }
        mSegmentSpacing = nextSpacing;
        AdvanceVelocityY();
        AdvancePosByVelocity();
    }
    return TRUE;
}

s32 Keronpa::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x80, gProcessHeap) == 0) {
        return FALSE;
    }
    mEndBoundsSize.mX = 0x80;
    mEndBoundsSize.mY = 0x80;
    mBoundsOffset.mX = 0;
    mBoundsOffset.mY = 0;
    mViewBoundsSize.mX = 0x80;
    mViewBoundsSize.mY = 0x80;
    mFlags = 0;
    mUnk_2c8 = 0;
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    RefreshAimAngle();
    mVelocity.x = 0;
    mVelocity.y = 0;
    mVelocity.z = 0;
    mTargetVelocity.x = 0;
    mTargetVelocity.y = 0;
    mTargetVelocity.z = 0;
    mVerticalAcceleration = 0;
    mCollider.SetupCollider(this, &gKeronpaColliderParams, 0);
    mCollider.AddToColliderList();
    mKeronpaNsbmdAndNsbca.StartAnimation(0, 0, 0x1000, 0);
    mSegmentSpacing = 8;
    mTimer = 0x40;
    mCurrentFunc = 0;
    SetCurrentFunc(&Keronpa::AdvanceChase, 0);
    InitTrail();
    mSegmentsRemaining = 4;
    mTrailIndex = 0;
    mBodyPatternFrames = 0;
    return TRUE;
}

BOOL Keronpa::AdvanceNormalState() {
    if (RequestEndIfOutOfBounds(0) != 0) {
        return TRUE;
    }
    AdvanceCurrentFunc(0);
    if (mKeronpaNsbmdAndNsbca.mAnimationIndex == 1 && mKeronpaNsbmdAndNsbca.mFrameIndexCounter.IsAtEnd() != 0) {
        mKeronpaNsbmdAndNsbca.StartAnimation(0, 0, 0x1000, 0);
    }
    mKeronpaNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
    mBodyPatternFrames = mBodyPatternFrames + 1;
    mKeronpaBodyNsbtp.mAnimationObject->mFrame = (mBodyPatternFrames & 7) << 12;
    u8 trailIndex = mTrailIndex;
    mTrailIndex = mTrailIndex + 1;
    PlaneVector *trailEntry = &mTrail[trailIndex & 0x3f];
    s32 verticalPosition = mPos.y;
    trailEntry->mX = mPos.x;
    trailEntry->mY = verticalPosition;
    return TRUE;
}

s32 Keronpa::DrawObject() {
    if (mCurrentFunc == &Keronpa::AdvanceBurst) {
        return TRUE;
    }
    RefreshDrawScale();
    if (mCurrentFunc == &Keronpa::AdvanceChase && mSegmentsRemaining == 0 && mTimer < 0x40 &&
        ((mTimer >> 2) & 1) != 0) {
        return TRUE;
    }
    WriteTranslationMatrix(&gScratchMatrix, mPos.x, mPos.y, mPos.z);
    ConcatRotationMatrixX(&gScratchMatrix, -FX_SinIdx(mAimAngle));
    ConcatRotationMatrixY(&gScratchMatrix, FX_CosIdx(mAimAngle));
    mKeronpaNsbmdAndNsbca.mDrawMatrix = gScratchMatrix;
    mKeronpaNsbmdAndNsbca.DrawWithScale(&mDrawScale);
    s32 segmentCount = mSegmentsRemaining;
    s32 trailIndex = mTrailIndex - 1 - (mSegmentSpacing >> 1);
    s32 depth = mPos.z - 0x20000;
    for (s32 i = 0; i < segmentCount; i++) {
        trailIndex = trailIndex - mSegmentSpacing;
        PlaneVector *trailEntry = &mTrail[trailIndex & 0x3f];
        Vector segmentPos(trailEntry->mX, trailEntry->mY, depth);
        WriteTranslationMatrix(&gScratchMatrix, segmentPos.x, segmentPos.y, segmentPos.z);
        mKeronpaBodyNsbmd.mDrawMatrix = gScratchMatrix;
        static Vector segmentScale(0xb33, 0xb33, 0xb33);
        mKeronpaBodyNsbmd.DrawWithScale(&segmentScale);
        depth = depth - 0x1000;
    }
    if (mCurrentFunc == GetAdvanceShootSegmentFromDrawObject()) {
        s32 tableIndex = mAimAngle >> 4;
        s32 framesUntilShot = mTimer - 1;
        s32 growScale = 0x1000;
        growScale -= (framesUntilShot << 7);
        Vector shotPos(mPos.x + (FX_SinCosTable_[tableIndex * 2 + 1] << 2),
                       mPos.y + (FX_SinCosTable_[tableIndex * 2] << 2), mPos.z + 0x1f000);
        Vector growScaleVector(growScale, growScale, growScale);
        WriteTranslationMatrix(&gScratchMatrix, shotPos.x, shotPos.y, shotPos.z);
        mKeronpaBodyNsbmd.mDrawMatrix = gScratchMatrix;
        mKeronpaBodyNsbmd.DrawWithScale(&growScaleVector);
    }
    return TRUE;
}

inline KeronpaFn Keronpa::GetAdvanceShootSegmentFromAdvanceChase() {  // PORT: by value, was a reference to a temporary
    return &Keronpa::AdvanceShootSegment;
}

void Keronpa::ResolveContactWithPlayer(Collider *collider, SlotPlayer *otherObject) {
    if (mCurrentFunc == &Keronpa::AdvanceBurst) {
        if (otherObject->IsAnyInvulnerableTimerRunning()) {
            return;
        }
        otherObject->TryTakeDamage(this, 0, 0x4000, 0);
        return;
    }
    s32 contactKind = ResolveStompContact(collider, 0x480, 1, 0);
    switch (contactKind) {
        case 0:
            if (otherObject->IsAnyInvulnerableTimerRunning()) {
                return;
            }
            if (GetBlueShellSlideKind(otherObject) == 1) {
                return;
            }
            otherObject->TryTakeDamage(this, 0, 0x4000, 0);
            return;
        case 1:
            RequestStomp(otherObject);
            return;
    }
}

void Keronpa::ReactToStomp() {
    SetCurrentFunc(&Keronpa::AdvanceFall, 0);
}

void Keronpa::ReactToEnemyContact() {
    ReactiveObject::ReactToEnemyContact();
    mBehaviorState = 0;
    SetCurrentFunc(&Keronpa::AdvanceFall, 0);
}

void Keronpa::ReactToProjectile() {
    ReactiveObject::ReactToProjectile();
    mBehaviorState = 0;
    SetCurrentFunc(&Keronpa::AdvanceFall, 0);
}

void Keronpa::ReactToPlayerAttack() {
    ReactiveObject::ReactToPlayerAttack();
    mBehaviorState = 0;
    SetCurrentFunc(&Keronpa::AdvanceFall, 0);
}

void Keronpa::ReactToMovingPlayer() {
    ReactiveObject::ReactToMovingPlayer();
    mBehaviorState = 0;
    SetCurrentFunc(&Keronpa::AdvanceFall, 0);
}

void Keronpa::ReactToBlueShellSlide() {
    ReactiveObject::ReactToBlueShellSlide();
    mBehaviorState = 0;
    SetCurrentFunc(&Keronpa::AdvanceFall, 0);
}

void Keronpa::ReactToGiantContact() {
    ReactiveObject::ReactToGiantContact();
    mBehaviorState = 0;
    SetCurrentFunc(&Keronpa::AdvanceFall, 0);
}
