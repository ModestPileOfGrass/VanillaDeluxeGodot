#include "coop.h"  // PORT: coop
#include "ov054/checkpoint_flag.h"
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
#include "ov054/ef_water.h"
#include "ov054/w_yougan.h"
#include "ov054/common.h"
#include "ov000/reactive_object.h"
#include "ov054/file_table_slot_image_oam_entries.h"
#include "autoload_3/scratch_matrix.h"
#include "autoload_3/course_and_remembered_game_state.h"
#include "main/display_and_geometry_init.h"
#include "main/remembered_game_state.h"
#include "main/file_slot_loading.h"
#include "ov000/tile_contact_find.h"
#include "ov000/sub_screen.h"
#include "ov000/sub_screen_panel.h"
#include "ov000/sub_screen_panel_entries.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "main/sound_ids.h"

ProcessKindRecord gCheckpointFlagOffsetXRecord = {{CreateCheckpointFlag, 0x9e, 0xba}, LoadSFlagNsbmdAndNsbca};
ProcessKindRecord gCheckpointFlagOffsetYRecord = {{CreateCheckpointFlagOffsetY, 0x9f, 0xbb}, LoadSFlagNsbmdAndNsbca};

Process *CreateCheckpointFlag(void) {
    return new CheckpointFlag;
}

Process *CreateCheckpointFlagOffsetY(void) {
    return new CheckpointFlag;
}

CheckpointFlagFlight::CheckpointFlagFlight() {
    mScale.x = 0x600;
    mScale.y = 0x600;
    mScale.z = 0x600;
    mAngleZ = 0;
    mIsVisible = 0;
    mFollowTimer = 0x30;
    mIsShrinking = 0;
    mViewPos.z = 0x200000;
    mModel = NULL;
}

BOOL CheckpointFlagFlight::AdvanceFlight() {
    SlotPlayer *player = ((SlotPlayer *) coop_near_player());  // PORT: coop, was GetObjectBySlot(0)
    Vector target;
    mModel->mFrameIndexCounter.AdvanceFrame();
    if (mFollowTimer != 0) {
        mFollowTimer -= 1;
        s32 scale = mScale.x;
        if (mIsShrinking != 0) {
            scale -= 0x80;
            if (scale < 0xc00) {
                scale = 0xc00;
            }
        } else {
            scale += 0xe0;
            if (scale > 0x1000) {
                mIsShrinking += 1;
                scale = 0x1000;
            }
        }
        mScale.x = scale;
        mScale.y = scale;
        mScale.z = scale;
        mViewPos.x = (player->mPos.x & gWrapMask) - 0x10000 - gViewLeft[0];
        {
            Vector nodePosRaised = GetSlotPlayerNodePosRaised(player);
            mViewPos.y = nodePosRaised.y + 0x8000 + gViewTop[0];
        }
        target.x = ComputeSavedProgressX() << 12;
        target.y = -(gViewHeight[0] + 0x20000);
        target.z = 0x200000;
        mPath.StartPath(&target, &mViewPos, 0x60000, 0x40);
        return FALSE;
    }
    if (mPath.AdvancePath(&mViewPos) != 0) {
        return TRUE;
    }
    return FALSE;
}

void CheckpointFlagFlight::DrawModel() {
    Vector pos(mViewPos);
    if (mIsVisible != 0) {
        pos.x += gViewLeft[0];
        pos.y -= gViewTop[0];
        if ((mFollowTimer & 0x8000) == 0) {
            u16 angle = mAngleZ;
            Rotation rotation;
            rotation.mAngleX = 0;
            rotation.mAngleY = 0;
            rotation.mAngleZ = angle;
            CallWrapPositionFunc(&pos, &rotation, 1);
            WriteTranslationMatrix(&gScratchMatrix, pos.x, pos.y, pos.z);
            ConcatRotationsYXZ(&gScratchMatrix, rotation.mAngleX, rotation.mAngleY, rotation.mAngleZ);
            mModel->mDrawMatrix = gScratchMatrix;
            mModel->DrawWithScale(&mScale);
        }
    }
}

BOOL LoadSFlagNsbmdAndNsbca(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_S_FLAG_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_S_FLAG_NSBCA, 0);
    return TRUE;
}

BOOL CheckpointFlag::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *modelFileData = FindSlotFileData(FILE_ENEMY_S_FLAG_NSBMD);
    NNSG3dResFileHeader *animationFileData = FindSlotFileData(FILE_ENEMY_S_FLAG_NSBCA);
    return mSFlagNsbmdAndNsbca.TryInitModelAndAnm(modelFileData, animationFileData, 0, 0, 0) != 0;
}

BOOL CheckpointFlag::IsPlayerOnOtherSide() {
    BOOL isDeathKind = ((SlotPlayer *) coop_near_player())->mKind == SLOT_PLAYER_KIND_DEATH;  // PORT: coop, was GetObjectBySlot(0)
    if (isDeathKind != 0) {
        return FALSE;
    }
    u8 side;
    if (mKindNumber == PROCESS_KIND_CHECKPOINT_FLAG_OFFSET_X) {
        side = GetNearestVerticalSignBit(this, &mPos);
    } else {
        side = GetNearestHorizontalSignBit(this, &mPos);
    }
    return side != mInitialSide;
}

s32 CheckpointFlag::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x80, gProcessHeap) == 0) {
        return FALSE;
    }
    mPathProgressTracker.InitForOwner(this);
    if (gIsRememberedGameStateSet != 0 || IsRememberedCourseCurrent() != 0) {
        if (gLastEntryFlagsPointer != NULL) {
            *gLastEntryFlagsPointer |= 1;
        }
        mPathProgressTracker.RefreshProgressFromPosition();
        return FALSE;
    }
    if (mKindNumber == PROCESS_KIND_CHECKPOINT_FLAG_OFFSET_X) {
        mInitialSide = GetNearestVerticalSignBit(this, &mPos);
        if ((mCreationParam & 1) != 0) {
            mPos.x += 0x8000;
        }
    } else {
        mInitialSide = GetNearestHorizontalSignBit(this, &mPos);
        if ((mCreationParam & 1) != 0) {
            mPos.y += 0x8000;
        }
    }
    mIsReached = 0;
    mFlight.mModel = &mSFlagNsbmdAndNsbca;
    return TRUE;
}

BOOL CheckpointFlag::AdvanceNormalState() {
    if (mIsReached == 0) {
        if (IsPlayerOnOtherSide() != 0) {
            SlotPlayer *slotPlayer = ((SlotPlayer *) coop_near_player());  // PORT: coop, was GetObjectBySlot(0)
            SetRememberedCourseAndLowBits();
            mPathProgressTracker.RefreshProgressFromPosition();
            mFlight.mIsVisible = 1;
            StartSoundId(SE_SYS_MID_POINT, &slotPlayer->mPos);
            mIsReached = 1;
            mAlwaysInView = 1;
            mDefeated = 1;
        } else {
            RequestEndIfOutOfBounds(0);
        }
    } else if (mFlight.AdvanceFlight() != 0) {
        RequestEndAndAdjustEntry(1);
        return TRUE;
    }
    return TRUE;
}

s32 CheckpointFlag::DrawObject() {
    mFlight.DrawModel();
    return TRUE;
}

void CheckpointFlag::NotifyEndRequested() {}

s32 CheckpointFlag::Release() {
    if (mDefeated != 0) {
        gIsCheckpointFlagDefeated = 1;
    }
    return TRUE;
}

