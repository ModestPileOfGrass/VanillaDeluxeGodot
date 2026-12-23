#include "coop.h"  // PORT: coop
#include "ov048/surface_rebounder.h"
#include "ov048/common.h"
#include "types.h"
#include "main/sound_requests.h"
#include "ov011/slot_player_state.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "main/file_slot.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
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
#include "main/display_and_geometry_init.h"
#include "ov054/file_table_slot_image_oam_entries.h"
#include "main/main_oam_entries.h"
#include "ov000/tile_contact_find.h"
#include "ov000/tile_map_view_ov000.h"
#include "timing.h"
#include "main/sound_ids.h"
#include "func_step.h"

static inline BOOL IsEitherInvulnerableTimerSet(SlotPlayer *slotPlayer) {
    return slotPlayer->mInvulnerableTimer != 0 || slotPlayer->mSecondInvulnerableTimer != 0;
}

SurfaceRebounderFn gSurfaceRebounderDefaultFuncEntry = &SurfaceRebounder::AdvanceReboundState;

Process *CreateSurfaceRebounder(void) {
    return new SurfaceRebounder();
}

BOOL LoadFileTableToObjVramOnceWrapper(void) {
    LoadFileTableToObjVramOnce(0x15);
    return TRUE;
}

BOOL SurfaceRebounder::SetCurrentFunc(SurfaceRebounderFn *newFuncEntry) {
    if (mCurrentFuncEntry != newFuncEntry) {
        if (mCurrentFuncEntry != NULL) {
            mCurrentFuncStep = FUNC_STEP_EXIT;
            (this->*(*mCurrentFuncEntry))();
        }
        mCurrentFuncEntry = newFuncEntry;
        mCurrentFuncStep = FUNC_STEP_ENTER;
        (this->*(*mCurrentFuncEntry))();
    }
    return TRUE;
}

void SurfaceRebounder::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFuncEntry == NULL) {
        SetCurrentFunc(&gSurfaceRebounderDefaultFuncEntry);
    }
    (this->*(*mCurrentFuncEntry))();
}

void SurfaceRebounder::ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject) {
    if (IsEitherInvulnerableTimerSet(reactiveObject)) {
        return;
    }
    if (reactiveObject->TryTakeDamage(this, 0, 0x4000, 0) == 0) {
        return;
    }
    if (coop_rules_slots() == 1) {
        mReflectTimer = 2;
    }
}

void SurfaceRebounder::ReactToBlueShellSlide() {
    GetObjectBySlot(mOwnerSlot)->TryTakeDamage(this, 0, 0x4000, 0);
}

void SurfaceRebounder::AddTrailEntry() {
    for (u8 i = 0; i < 8; i++) {
        if (mTrailIsActive[i] == 0) {
            mTrailIsActive[i] = 1;
            u16 randomValue = AdvanceRandomAndSetCallerWrapper() >> 16 & 7;
            mTrailPositions[i].x = mPos.x - 0x4000 + (randomValue << 12);
            mTrailPositions[i].y = mPos.y + 0x8000;
            mTrailPositions[i].z = mPos.z;
            mTrailFrames[i] = 0;
            mTrailImageIndices[i] = 0;
            return;
        }
    }
}

void SurfaceRebounder::UpdateTrail() {
    for (u8 i = 0; i < 8; i++) {
        if (mTrailIsActive[i] != 0) {
            mTrailFrames[i] = mTrailFrames[i] + 1;
            if (mTrailFrames[i] >= 3) {
                mTrailFrames[i] = 0;
                mTrailImageIndices[i] = mTrailImageIndices[i] + 1;
                if (mTrailImageIndices[i] >= 4) {
                    mTrailIsActive[i] = 0;
                }
            }
        }
    }
}

BOOL SurfaceRebounder::AdvanceDefeatedFlightState() {
    AdvanceVelocityY();
    AdvancePosByVelocity();
    UpdateTrail();
    RequestEndIfOutOfBounds((u32) ((mFlags & REACTIVE_FLAG_NO_BOUNDS_END) << 15) >> 16);
    return TRUE;
}

BOOL SurfaceRebounder::AdvanceSoundStartedFlightState() {
    AdvancePosByVelocity();
    AdvanceVelocityY();
    UpdateTrail();
    RequestEndIfOutOfBounds((u32) ((mFlags & REACTIVE_FLAG_NO_BOUNDS_END) << 15) >> 16);
    return TRUE;
}

BOOL SurfaceRebounder::IsEndPosAtOffset(s32 yOffset) {
    if (GetTileValueAtFixedPos(mPos.x, mPos.y + yOffset) == 0x10000004) {
        return TRUE;
    }
    if (gSurfaceInitValueBySlot[gCurrentSlot] == 2 && gSurfaceHeights[gCurrentSlot] > mPos.y + yOffset) {
        return TRUE;
    }
    return FALSE;
}

void SurfaceRebounder::AddRippleAndEmitterOnCrossing() {
    if (gSurfaceInitValueBySlot[gCurrentSlot] != 2) {
        return;
    }
    s32 surfaceHeight = gSurfaceHeights[gCurrentSlot];
    s32 previousHeight = mPrevPos.y;
    if ((previousHeight <= surfaceHeight && surfaceHeight < mPos.y) ||
        (mPos.y <= surfaceHeight && surfaceHeight < previousHeight)) {
        AddSurfaceRipple(mPos.x, 1);
        Vector surfacePos;
        s32 posZ = mPos.z;
        surfacePos.x = mPos.x;
        surfacePos.y = surfaceHeight;
        surfacePos.z = posZ;
        CreateEmitters161And162At(surfacePos);
    }
}

BOOL SurfaceRebounder::AdvanceReboundState() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mHiddenTimer = 0;
        mVelocity.y = 0;
        mTrailAddTimer = 4;
        mVelocityHoldTimer = 0;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        if (mHiddenTimer == 0) {
            if (mVelocityHoldTimer != 0) {
                mVelocityHoldTimer = mVelocityHoldTimer - 1;
            }
            if (mVelocityHoldTimer == 0) {
                AdvanceVelocityY();
            }
            AdvancePosByVelocity();
            if (IsEndPosAtOffset(0x14000)) {
                s32 distance = mHomeY - mPos.y;
                if (distance < 0) {
                    distance = -distance;
                }
                s32 tableValue = gSurfaceRebounderLaunchValues[(u16) (((u16) (distance >> 16) + 1) & 0x1f)];
                if (tableValue < 0) {
                    mVelocityHoldTimer = tableValue;
                    mVelocity.y = 0x8000;
                } else {
                    mVelocity.y = tableValue;
                }
                mHiddenTimer = ((AdvanceRandomAndSetCallerWrapper() >> 16) & 0x3f) | 0x40;
                mCollider.mParams.mCategoryMask = mCollider.mParams.mCategoryMask & ~0x83;
                mCollider.mParams.mSecondCategoryMask = mCollider.mParams.mSecondCategoryMask & ~4;
                mIsHidden = 1;
                StartSoundId(SE_EMY_BUBBLE_IN, &mPos);
            }
            mImageSequenceIndex = (mImageSequenceIndex + 1) & 7;
            if (mVelocity.y < 0) {
                mImageIndex = gSurfaceRebounderImageIndices[mImageSequenceIndex + 8];
            } else {
                mImageIndex = gSurfaceRebounderImageIndices[mImageSequenceIndex];
            }
            UpdateTrail();
            if (mTrailAddTimer != 0) {
                mTrailAddTimer = mTrailAddTimer - 1;
            } else {
                mTrailAddTimer = 4;
                AddTrailEntry();
            }
        } else {
            UpdateTrail();
            mImageSequenceIndex = 0;
            mImageIndex = gSurfaceRebounderImageIndices[mImageSequenceIndex];
            mTrailAddTimer = 8;
            if (mHiddenTimer == 1) {
                StartSoundId(SE_EMY_BUBBLE, &mPos);
                mIsHidden = 0;
                mCollider.mParams.mCategoryMask = mCollider.mParams.mCategoryMask | 0x83;
                mCollider.mParams.mSecondCategoryMask = mCollider.mParams.mSecondCategoryMask | 4;
            }
        }
        s32 isAtEndPos = 0;
        if (IsEndPosAtOffset(0) != 0) {
            isAtEndPos = 1;
        }
        mOamFlags = gSurfaceRebounderOamFlagsByAtEndPos[isAtEndPos];
        AddRippleAndEmitterOnCrossing();
    }
    return TRUE;
}

s32 SurfaceRebounder::TryInitOnCreate() {
    mPos.z = 0x180000;
    mHomeY = mPos.y;
    mIsHidden = 0;
    mScale.x = 0x3f00;
    mScale.y = 0x3f00;
    mScale.z = 0x3f00;
    mCollider.SetupCollider(this, &gSurfaceRebounderColliderParams, 0);
    mCollider.AddToColliderList();
    mVerticalAcceleration = -0x200;
    mVelocity.x = 0;
    mVelocity.y = 0x4000;
    mVelocity.z = 0;
    mCenterOffset.x = 0;
    mCenterOffset.y = 0x8000;
    mCenterOffset.z = 0;
    mOamFlags = 0;
    for (u8 i = 0; i < 8; i++) {
        mTrailIsActive[i] = 0;
    }
    SetCurrentFunc(&gSurfaceRebounderDefaultFuncEntry);
    return TRUE;
}

BOOL SurfaceRebounder::AdvanceNormalState() {
    if (mHiddenTimer != 0) {
        mHiddenTimer = mHiddenTimer - 1;
    }
    AdvanceCurrentFuncOrDefault();
    RequestEndIfOutOfBounds(0);
    if (mReflectTimer != 0) {
        mReflectTimer = mReflectTimer - 1;
    }
    return TRUE;
}

s32 SurfaceRebounder::DrawObject() {
    u16 oamFlags = mOamFlags;
    if (mReflectTimer != 0 && oamFlags == 0) {
        oamFlags = oamFlags + 16;
    }
    PlaneVector scale;
    scale.mX = 0x1000;
    scale.mY = 0x1000;
    RotationCenter rotationCenter;
    rotationCenter.mCenterX = 0;
    rotationCenter.mCenterY = 0;
    Vector drawPos(mPos.x, mPos.y + 0x8000, 0);
    if (mIsHidden == 0) {
        AddMainOamEntriesScrolled(gFileTableSlot21Tables0[mImageIndex], drawPos.x, drawPos.y, oamFlags & 0xff, 0, 3,
                                  &scale, mRotation.mAngleX, &rotationCenter, 0);
    }
    for (u8 i = 0; i < 8; i++) {
        if (mTrailIsActive[i] != 0) {
            AddMainOamEntriesScrolled(gFileTableSlot21Tables0[mTrailImageIndices[i] + 7], mTrailPositions[i].x,
                                      mTrailPositions[i].y, oamFlags, 0, 3, &scale, mRotation.mAngleX, &rotationCenter,
                                      0);
        }
    }
    return TRUE;
}

ProcessKindRecord gSurfaceRebounderRecord = {{CreateSurfaceRebounder, 0x39, 0x47}, LoadFileTableToObjVramOnceWrapper};

const u16 gSurfaceRebounderOamFlagsByAtEndPos[2] = {0, 0x20};
const ColliderParams gSurfaceRebounderColliderParams = {0, 0x8000, 0x8000, 0x8000, 4,
                                                        0, 0x83,   4,      0,      ResolveEnemyOrPlayerContact};
const u16 gSurfaceRebounderImageIndices[16] = {0, 1, 2, 1, 0, 3, 4, 3, 0, 1, 5, 1, 0, 3, 6, 3};
// Launch values by distance from the home height; a negative entry starts the hold timer and launches with 0x8000.
const s32 gSurfaceRebounderLaunchValues[25] = {0x1000, 0x2400, 0x3000, 0x3800, 0x4000, 0x4800, 0x4e00, 0x5400, 0x5a00,
                                               0x6000, 0x6600, 0x6a00, 0x6e00, 0x7400, 0x7800, 0x7c00, 0x8000, -4,
                                               -8,     -12,    -16,    -20,    -24,    -28,    -32};
