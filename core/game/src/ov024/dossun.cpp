#include "ov024/karon.h"
#include "main/sound_requests.h"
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
#include "ov024/dossun.h"
#include "ov024/firebar_1.h"
#include "main/file_slot_loading.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "timing.h"
#include "main/sound_ids.h"

inline ModelObject::~ModelObject() {}

DossunFn gDossunDefaultFuncEntry = &Dossun::AdvanceUntilPlayerNear;
DossunFn gDossunTextureAnimationFuncEntry = &Dossun::AdvanceTextureAnimationState;
DossunFn gDossunDrawOffsetFuncEntry = Dossun::AdvanceDrawOffsetStateFunc();
DossunFn gDossunFallFuncEntry = &Dossun::AdvanceFallState;
DossunFn gDossunLandedFuncEntry = &Dossun::AdvanceLandedState;
const TileBoundsRecord gDossunTopBounds = {1, -0xf000, 0xf000, {0x1000}};
DossunFn gDossunRiseFuncEntry = &Dossun::AdvanceRiseState;
ProcessKindRecord gDossunRecord = {{CreateDossun, 0x25, 0x33}, LoadDossunFiles};
inline DossunFn Dossun::AdvanceDrawOffsetStateFunc() {
    return &Dossun::AdvanceDrawOffsetState;
}
const s32 gNearDistanceXByIsBig[2] = {0x30000, 0x50000};
const TileBoundsRecord gDossunBigUndersideBounds = {1, -0x1f000, 0x1f000, {0x48000}};
const ColliderParams gDossunColliderParams = {0, 0x12000, 0xd000, 0xf000, 4,
                                              0, 0x83,    4,      0,      ResolveEnemyOrPlayerContact};
const ColliderParams gDossunBigColliderParams = {0, 0x23000, 0x18000, 0x1d000, 4,
                                                 0, 0x83,    4,       0,       ResolveEnemyOrPlayerContact};
ProcessKindRecord gDossunBigRecord = {{CreateDossunBig, 0x26, 0x34}, LoadDossunFiles};
const s32 gDrawOffsetXByIndex[2] = {0x2000, 0};
const TileBoundsRecord gDossunUndersideBounds = {1, -0xf000, 0xf000, {0x24000}};
Process *CreateDossun(void) {
    return new Dossun;
}

Process *CreateDossunBig(void) {
    return new DossunBig;
}

BOOL LoadDossunFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_DOSSUN_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_DOSSUN_NSBTP, 0);
    return TRUE;
}

BOOL Dossun::SetCurrentFunc(DossunFn *newFuncEntry) {
    if (mCurrentFuncEntry != newFuncEntry) {
        if (mCurrentFuncEntry != NULL) {
            mCurrentFuncStep = -1;
            (this->*(*mCurrentFuncEntry))();
        }
        mCurrentFuncEntry = newFuncEntry;
        mCurrentFuncStep = 0;
        (this->*(*mCurrentFuncEntry))();
    }
    return TRUE;
}

void Dossun::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFuncEntry == NULL) {
        SetCurrentFunc(&gDossunDefaultFuncEntry);
    }
    (this->*(*mCurrentFuncEntry))();
}

void Dossun::ReactToGiantContact() {
    ReactiveObject::ReactToGiantContact();
    mRotation.mAngleY = 0;
}

void Dossun::ReactToRecordedContact() {
    ReactiveObject::ReactToRecordedContact();
    mRotation.mAngleY = 0;
}

void Dossun::ReactToPlayerAttack() {
    ReactiveObject::ReactToPlayerAttack();
    mRotation.mAngleY = 0;
}

void Dossun::ReactToBlueShellSlide() {
    ReactiveObject::ReactToBlueShellSlide();
    mRotation.mAngleY = 0;
}

s32 Dossun::ReactToHazard() {
    ReactiveObject::ReactToHazard();
    AddScoreAtOffsetUnlessTwoSlots(1, 0, 0x18000, mOwnerSlot);
    mRotation.mAngleY = 0;
    return 0;
}

BOOL Dossun::AdvanceDefeatedFlightState() {
    mRotation.mAngleY = 0;
    AdvanceVelocityY();
    AdvancePosByVelocity();
    RequestEndIfOutOfBounds((u32) ((mFlags & REACTIVE_FLAG_NO_BOUNDS_END) << 15) >> 16);
    return TRUE;
}

BOOL Dossun::AdvanceSoundStartedFlightState() {
    mRotation.mAngleY = 0;
    AdvancePosByVelocity();
    AdvanceVelocityY();
    RequestEndIfOutOfBounds((u32) ((mFlags & REACTIVE_FLAG_NO_BOUNDS_END) << 15) >> 16);
    return TRUE;
}

BOOL Dossun::AdvanceUntilPlayerNear() {
    s8 step = mCurrentFuncStep;
    if (step == 0) {
        mWaitTimer = 0;
        mCurrentFuncStep = mCurrentFuncStep + 1;
        if (mIsBig != 0) {
            mTopBounds.mFlags = 0x16002001;
        }
    } else if (step != -1) {
        u8 timer = mWaitTimer;
        if (timer != 0) {
            mWaitTimer = timer - 1;
        } else if (IsPlayerWithinXYDistance(gNearDistanceXByIsBig[mIsBig], 0x100000) != 0) {
            SetCurrentFunc(&gDossunTextureAnimationFuncEntry);
            mVelocity.y = 0;
        }
    }
    return TRUE;
}

BOOL Dossun::AdvanceTextureAnimationState() {
    s8 step = mCurrentFuncStep;
    if (step == 0) {
        mCurrentFuncStep = step + 1;
        mDossunNsbtp.StartAnimation(0, 0x40000000, 0x800, 0);
    } else if (step != -1) {
        if (mDossunNsbtp.mFrameCounter.IsAtEnd() != 0) {
            SetCurrentFunc(&gDossunDrawOffsetFuncEntry);
        }
        mDossunNsbtp.AdvanceAnimationFrame();
    }
    return TRUE;
}

BOOL Dossun::AdvanceDrawOffsetState() {
    s8 step = mCurrentFuncStep;
    if (step == 0) {
        mCurrentFuncStep = step + 1;
        mDrawOffsetTimer = 8;
        mDrawOffsetIndex = 0;
    } else if (step != -1) {
        if (mDrawOffsetTimer != 0) {
            mDrawOffsetTimer = mDrawOffsetTimer - 1;
            if (mDrawOffsetTimer & 2) {
                mDrawOffsetIndex = mDrawOffsetIndex ^ 1;
                mDrawOffset.mX = gDrawOffsetXByIndex[mDrawOffsetIndex];
            }
        } else {
            mDrawOffset.mX = 0;
            SetCurrentFunc(&gDossunFallFuncEntry);
        }
    }
    return TRUE;
}

void Dossun::CreateEmittersAtPosition() {
    if (mIsBig == 0) {
        CreateEmitterAt(0x1c, &mPos);
        CreateEmitterAt(0x1d, &mPos);
    } else {
        CreateEmitterAt(0x1e, &mPos);
        CreateEmitterAt(0x1f, &mPos);
        CreateEmitterAt(0x20, &mPos);
    }
}

BOOL Dossun::AdvanceFallState() {
    s8 step = mCurrentFuncStep;
    if (step == 0) {
        mCurrentFuncStep = step + 1;
        mVelocity.y = 0;
    } else if (step != -1) {
        AdvanceVelocityY();
        AdvancePosByVelocity();
        u32 topContactBits = mMainTileContact.RefreshTopContactWithLine();
        if (topContactBits != 0) {
            if (mUnk_4e8 != 0) {
                if (topContactBits & TILE_CONTACT_FLAG_LINE_FOUND) {
                    mVelocity.y = 0;
                }
            }
            if (topContactBits & 0x10000000) {
                mTopBounds.mFlags = 1;
                mVelocity.y = 0;
                StartShakeOnMatchingSlots(3, mContainingRectId);
                CreateEmittersAtPosition();
                mMainTileContact.ResetResult();
            } else {
                SetCurrentFunc(&gDossunLandedFuncEntry);
                mWaitTimer = 0x40;
                mVelocity.y = 0;
                if (StartSoundId(SE_EMY_BATTAN_FALLDOWN, &mPos) != 0) {
                    StartShakeOnMatchingSlots(3, mContainingRectId);
                    CreateEmittersAtPosition();
                }
            }
        }
    }
    return TRUE;
}

BOOL Dossun::AdvanceLandedState() {
    s8 step = mCurrentFuncStep;
    if (step == 0) {
        mCurrentFuncStep = step + 1;
    } else if (step != -1) {
        u8 timer = mWaitTimer;
        if (timer != 0) {
            mWaitTimer = timer - 1;
            if (mWaitTimer == 0x20) {
                mDossunNsbtp.mFrameCounter.mSpeedPerCall = -0x800;
            }
        } else {
            SetCurrentFunc(&gDossunRiseFuncEntry);
        }
        mDossunNsbtp.AdvanceAnimationFrame();
    }
    return TRUE;
}

BOOL Dossun::AdvanceRiseState() {
    s8 step = mCurrentFuncStep;
    if (step == 0) {
        mCurrentFuncStep = step + 1;
        mMainTileContact.ResetResult();
    } else if (step != -1) {
        mVelocity.y = 0xe00;
        AdvancePosByVelocity();
        if (mMainTileContact.RefreshContactFlags(0) != 0) {
            SetCurrentFunc(&gDossunDefaultFuncEntry);
            mWaitTimer = 12;
        }
    }
    return TRUE;
}

BOOL Dossun::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *modelFileData = FindSlotFileData(FILE_ENEMY_DOSSUN_NSBMD);
    if (mModel.InitModelRenderObject(modelFileData, 0, 0) == 0) {
        return FALSE;
    }
    NNSG3dResFileHeader *nsbtpFileData = FindSlotFileData(FILE_ENEMY_DOSSUN_NSBTP);
    if (mDossunNsbtp.InitAnimationObjectAndCounter(&mModel.mRenderObject, nsbtpFileData, 0, mModel.mTextureResource) !=
        0) {
        return TRUE;
    }
    return FALSE;
}

s32 Dossun::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x60, gProcessHeap) == 0) {
        return FALSE;
    }
    mPos.y = mPos.y - 0x4000;
    mIsBig = 0;
    mUnk_4e8 = mCreationParam & 0xf;
    if (mKindNumber == PROCESS_KIND_DOSSUN) {
        mCollider.SetupCollider(this, &gDossunColliderParams, 0);
        mMainTileContact.SetBoundsFromObject(this, &gDossunTopBounds, &gDossunUndersideBounds, NULL, NULL);
        mScale.x = 0xb33;
        mScale.y = 0xb33;
        mScale.z = 0xb33;
        mCenterOffset.x = 0;
        mCenterOffset.y = 0x12000;
        mCenterOffset.z = 0;
        mEndBoundsSize.mX = 0x20;
        mEndBoundsSize.mY = 0x40;
        mBoundsOffset.mX = 0;
        mBoundsOffset.mY = 0;
        mViewBoundsSize.mX = 0x20;
        mViewBoundsSize.mY = 0x40;
    } else {
        mIsBig = 1;
        mTopBounds.mFlags = 0x16002001;
        mTopBounds.mFirst = -0x1f000;
        mTopBounds.mSecond = 0x1f000;
        mUnk_4dc = 0x1000;
        mCollider.SetupCollider(this, &gDossunBigColliderParams, 0);
        mMainTileContact.SetBoundsFromObject(this, &mTopBounds, &gDossunBigUndersideBounds, NULL, NULL);
        mScale.x = 0x1666;
        mScale.y = 0x1666;
        mScale.z = 0x1666;
        mCenterOffset.x = 0;
        mCenterOffset.y = 0x24000;
        mCenterOffset.z = 0;
    }
    mCollider.AddToColliderList();
    mAlpha = 0xff;
    mUnk_49c = 0;
    mRotationOffset.mX = 0;
    mRotationOffset.mY = 0;
    mDrawOffset.mX = 0;
    mDrawOffset.mY = 0;
    mTargetVelocity.x = 0;
    mTargetVelocity.y = -0x8000;
    mTargetVelocity.z = 0;
    mVerticalAcceleration = -0x400;
    SetCurrentFunc(&gDossunDefaultFuncEntry);
    return TRUE;
}

BOOL Dossun::AdvanceNormalState() {
    AdvanceCurrentFuncOrDefault();
    RequestEndIfOutOfBounds(0);
    return TRUE;
}

s32 Dossun::Release() {
    return TRUE;
}
