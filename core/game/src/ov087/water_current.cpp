#include "ov087/w_maruta.h"
#include "main/save_blocks.h"
#include "ov000/reactive_object.h"
#include "ov000/collider.h"
#include "types.h"
#include "ov010/slot_player.h"
#include "main/smoothed_value.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/file_slot_loading.h"
#include "main/file_slot.h"
#include "main/view_bounds_checks.h"
#include "main/main_oam_entries.h"
#include "main/kind_overlays.h"
#include "main/display_and_geometry_init.h"
#include "autoload_2/approach_target_values.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "ov087/waterland_uzu.h"
#include "ov087/water_current.h"
#include "main/second_startup_screen.h"
#include "main/model_render.h"
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "ov000/common.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov011/slot_player_state.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "ov011/common.h"
#include "ov054/file_table_slot_image_oam_entries.h"
#include "main/sound_requests.h"
#include "main/sound_ids.h"

static inline BOOL IsPowerEqualToComparedPower(s8 power, s32 comparedPower) {
    return power == comparedPower;
}

Process *CreateFirstWaterCurrent(void) {
    return new WaterCurrent;
}

Process *CreateSecondWaterCurrent(void) {
    return new WaterCurrent;
}

Process *CreateThirdWaterCurrent(void) {
    return new WaterCurrent;
}

Process *CreateWaterCurrent(void) {
    return new WaterCurrent;
}

BOOL LoadWaterCurrentFiles(void) {
    LoadFileTableToObjVramOnce(0x12);
    return TRUE;
}

s32 WaterCurrent::TryInitOnCreate() {
    if (mKindNumber == PROCESS_KIND_FIRST_WATER_CURRENT) {
        mDirectionIndex = 0;
    } else if (mKindNumber == PROCESS_KIND_SECOND_WATER_CURRENT) {
        mDirectionIndex = 1;
    } else if (mKindNumber == PROCESS_KIND_THIRD_WATER_CURRENT) {
        mDirectionIndex = 2;
    } else {
        mDirectionIndex = 3;
    }
    mHasWatchedTile = 0;
    s32 posX = mPos.x;
    s32 posY = mPos.y;
    mWatchedTilePos.mX = posX;
    mWatchedTilePos.mY = posY;
    mWatchedTilePos.mX = mWatchedTilePos.mX - (gScanOffsetsHorizontal[mDirectionIndex] >> 1);
    mWatchedTilePos.mY = mWatchedTilePos.mY - (gScanOffsetsVertical[mDirectionIndex] >> 1);
    s32 scanStep = 0;
    do {
        u32 tileValue = GetTileValueAtFixedPos(mWatchedTilePos.mX, mWatchedTilePos.mY);
        if ((tileValue & 0x1000000) != 0 && (tileValue & 0x10000) != 0 && (tileValue & 0x20) == 0) {
            mHasWatchedTile = 1;
            break;
        }
        scanStep++;
        mWatchedTilePos.mX = mWatchedTilePos.mX + gScanOffsetsHorizontal[mDirectionIndex];
        mWatchedTilePos.mY = mWatchedTilePos.mY + gScanOffsetsVertical[mDirectionIndex];
    } while (scanStep < 8);
    const ColliderParams *directionParams = &gWaterCurrentColliderParams[mDirectionIndex];
    mColliderParams.mOffsetX = directionParams->mOffsetX;
    mColliderParams.mOffsetY = directionParams->mOffsetY;
    mColliderParams.mHalfWidth = directionParams->mHalfWidth;
    mColliderParams.mHalfHeight = directionParams->mHalfHeight;
    mColliderParams.mCategory = directionParams->mCategory;
    mColliderParams.mSecondCategory = directionParams->mSecondCategory;
    mColliderParams.mCategoryMask = directionParams->mCategoryMask;
    mColliderParams.mSecondCategoryMask = directionParams->mSecondCategoryMask;
    mColliderParams.mFlags = directionParams->mFlags;
    mColliderParams.mContactCallback = directionParams->mContactCallback;
    mCollider.SetupCollider(this, &mColliderParams, 0);
    mCollider.AddToColliderList();
    return TRUE;
}

void WaterCurrent::StartParticle() {
    Vector startPos(mPos);
    startPos.x = startPos.x + gParticleStartOffsets[mDirectionIndex][0];
    startPos.y = startPos.y + gParticleStartOffsets[mDirectionIndex][1];
    if ((mDirectionIndex & 2) != 0) {
        u32 randomOffset = ((AdvanceRandomAndSetCaller() & 0x7fff) * 24) >> 15;
        startPos.y = startPos.y + (randomOffset << 12);
    } else {
        u32 randomOffset = ((AdvanceRandomAndSetCaller() & 0x7fff) * 24) >> 15;
        startPos.x = startPos.x + (randomOffset << 12);
    }
    for (s32 i = 0; i < 3; i++) {
        if (mParticles[i].TryStart(startPos.x, startPos.y, mDirectionIndex, 0x28) != 0) {
            break;
        }
    }
}

BOOL WaterCurrent::TryPushPlayer() {
    if ((u16) (mCollider.mContactCategoryBits & 1) == 0) {
        return FALSE;
    }
    SlotPlayer *contactPlayer = GetContactSlotPlayer(&mCollider);
    Vector referencePos = mPos;
    if ((mDirectionIndex & 2) != 0) {
        s32 moveSpeed = contactPlayer->mMoveSpeed;
        s32 magnitude = moveSpeed < 0 ? -moveSpeed : moveSpeed;
        if (magnitude < 0x2000) {
            if ((mDirectionIndex & 1) == 0) {
                referencePos.x = referencePos.x + 0x20000;
            }
            magnitude = contactPlayer->mPos.x + contactPlayer->mCenterOffset.x - referencePos.x;
            if (magnitude < 0) {
                magnitude = -magnitude;
            }
            if ((mDirectionIndex & 1) != 0) {
                moveSpeed = moveSpeed + gPushByDistance[magnitude >> 16];
            } else {
                moveSpeed = moveSpeed - gPushByDistance[magnitude >> 16];
            }
            contactPlayer->mMoveSpeed = moveSpeed;
        }
    } else {
        s32 velocityY = contactPlayer->mVelocity.y;
        s32 pushVelocity = 0;
        u32 contactFlags;
        s32 magnitude = velocityY < 0 ? -velocityY : velocityY;
        if (magnitude <= 0x2000) {
            if ((mDirectionIndex & 1) != 0) {
                referencePos.y = referencePos.y - 0x20000;
            }
            magnitude = contactPlayer->mPos.y + contactPlayer->mCenterOffset.y - referencePos.y;
            if (magnitude < 0) {
                magnitude = -magnitude;
            }
            if (mDirectionIndex != 0) {
                if (velocityY > -0x3b00) {
                    pushVelocity = gPushByDistance[magnitude >> 16];
                }
            } else {
                contactFlags = contactPlayer->mContactFlags;
                if ((contactFlags & 2) == 0) {
                    if (velocityY < 0x3c00) {
                        pushVelocity = -gPushByDistance[magnitude >> 16];
                    }
                }
                if ((contactFlags & 1) != 0) {
                    contactPlayer->TryForceSwim();
                }
                if (IsPowerEqualToComparedPower(contactPlayer->mPower, SLOT_PLAYER_STATE_POWER_GIANT)) {
                    pushVelocity = pushVelocity + 0x40;
                }
            }
            contactPlayer->mVelocity.y = contactPlayer->mVelocity.y + pushVelocity;
        }
    }
    return TRUE;
}

BOOL WaterCurrent::AdvanceNormalState() {
    for (s32 i = 0; i < 3; i++) {
        mParticles[i].Advance();
    }
    if (mHasWatchedTile != 0) {
        if (GetTileValueAtFixedPos(mWatchedTilePos.mX, mWatchedTilePos.mY) == 0) {
            mDefeated = 1;
            RequestEndIfOutOfBounds(0);
            return TRUE;
        }
    }
    if (mFlagMask != 0 && (gFlags & mFlagMask) == 0) {
        RequestEndIfOutOfBounds(0);
        return TRUE;
    }
    StartSoundIdUnlessRunning(SE_AMB_DOKAN_AWA, &mPos);
    mParticleFrames = mParticleFrames + 1;
    if ((mParticleFrames & 0xf) == 0) {
        StartParticle();
    }
    TryPushPlayer();
    RequestEndIfOutOfBounds(0);
    return TRUE;
}

s32 WaterCurrent::DrawObject() {
    for (s32 i = 0; i < 3; i++) {
        mParticles[i].Draw();
    }
    return TRUE;
}

void WaterCurrent::NotifyEndRequested() {}

s32 WaterCurrent::Release() {
    return TRUE;
}

CurrentParticle::CurrentParticle() {
    mIsActive = 0;
}

BOOL CurrentParticle::TryStart(s32 posX, s32 posY, s32 directionIndex, u8 startTimer) {
    if (mIsActive != 0) {
        return FALSE;
    }
    mPos.mX = posX;
    mPos.mY = posY;
    mDirectionIndex = directionIndex;
    mTimer = startTimer;
    mDriftFrames = ((AdvanceRandomAndSetCaller() & 0x7fff) * 49) >> 15;
    mIsDrifting = 0;
    mVelocity.mX = gParticleStartSpeedsHorizontal[directionIndex];
    mVelocity.mY = gParticleStartSpeedsVertical[directionIndex];
    mIsActive = 1;
    return TRUE;
}

void CurrentParticle::Advance() {
    if (mIsActive == 0) {
        return;
    }
    if (mTimer != 0) {
        mTimer = mTimer - 1;
        if (mTimer == 0) {
            mIsActive = 0;
            return;
        }
    }
    if (mIsDrifting != 0) {
        mDriftFrames = mDriftFrames + 1;
        if ((mDriftFrames & 0x30) == 0) {
            return;
        }
        if (mDirectionIndex == 2) {
            mPos.mX = mPos.mX - 0x1000;
        } else if (mDirectionIndex == 3) {
            mPos.mX = mPos.mX + 0x1000;
        } else {
            mPos.mY = mPos.mY + 0x1000;
        }
        return;
    }
    mPos.mX = mPos.mX + mVelocity.mX;
    mPos.mY = mPos.mY + mVelocity.mY;
    if (mDirectionIndex == 0) {
        if (mVelocity.mY >= 0) {
            mVelocity.mY = mVelocity.mY - 0x700;
        } else {
            mIsDrifting = mIsDrifting + 1;
        }
    } else if (mDirectionIndex == 1) {
        if (mVelocity.mY <= 0) {
            mVelocity.mY = mVelocity.mY + 0x700;
        } else {
            mIsDrifting = mIsDrifting + 1;
        }
    } else if (mDirectionIndex == 2) {
        if (mVelocity.mX >= 0) {
            mVelocity.mX = mVelocity.mX - 0x700;
        } else {
            mIsDrifting = mIsDrifting + 1;
        }
    } else {
        if (mVelocity.mX <= 0) {
            mVelocity.mX = mVelocity.mX + 0x700;
        } else {
            mIsDrifting = mIsDrifting + 1;
        }
    }
}

void CurrentParticle::Draw() {
    PlaneVector drawPos;
    if (mIsActive == 0) {
        return;
    }
    drawPos.mX = mPos.mX;
    drawPos.mY = mPos.mY;
    if ((mDirectionIndex & 2) != 0) {
        drawPos.mY = drawPos.mY + (gParticleSwayOffsets[((u32) gCourseFrames & 0xc) >> 2] << 12);
    } else {
        drawPos.mX = drawPos.mX + (gParticleSwayOffsets[((u32) gCourseFrames & 0xc) >> 2] << 12);
    }
    PlaneVector scale(0x1000, 0x1000);
    AddMainOamEntriesScrolled(gCurrentParticleEntryList, drawPos.mX, drawPos.mY, 0x20, 0, 3, &scale, 0, NULL, 0);
}

CurrentParticle::~CurrentParticle() {}
const s8 gParticleSwayOffsets[4] = {0, 1, 0, -1};
const s32 gParticleStartSpeedsVertical[4] = {0x8000, -0x8000, 0, 0};
const s32 gParticleStartSpeedsHorizontal[4] = {0, 0, 0x8000, -0x8000};
const s16 gPushByDistance[8] = {-0x180, -0x180, -0x100, -0x100, -0x80, -0x80, -0x80, -0x80};
const s32 gScanOffsetsHorizontal[4] = {0, 0, 0x10000, -0x10000};
const s32 gScanOffsetsVertical[4] = {0x10000, -0x10000, 0, 0};
const s32 gParticleStartOffsets[4][2] = {{-0xc000, 0x4000}, {-0xc000, -0x4000}, {0x4000, -0xc000}, {-0x4000, -0xc000}};
const ColliderParams gWaterCurrentColliderParams[4] = {
    {0x0, 0x30000, 0xe000, 0x30000, 4, 0, 0x3, 0xfffe, 0x0, 0},
    {0x0, -0x30000, 0xe000, 0x30000, 4, 0, 0x3, 0xfffe, 0x0, 0},
    {0x30000, 0x0, 0x30000, 0xe000, 4, 0, 0x3, 0xfffe, 0x0, 0},
    {-0x30000, 0x0, 0x30000, 0xe000, 4, 0, 0x3, 0xfffe, 0x0, 0},
};

ProcessKindRecord gFourthWaterCurrentRecord = {{CreateWaterCurrent, 0x35, 0x43}, LoadWaterCurrentFiles};

ProcessKindRecord gFirstWaterCurrentRecord = {{CreateFirstWaterCurrent, 0x32, 0x40}, LoadWaterCurrentFiles};

ProcessKindRecord gSecondWaterCurrentRecord = {{CreateSecondWaterCurrent, 0x33, 0x41}, LoadWaterCurrentFiles};

ProcessKindRecord gThirdWaterCurrentRecord = {{CreateThirdWaterCurrent, 0x34, 0x42}, LoadWaterCurrentFiles};
