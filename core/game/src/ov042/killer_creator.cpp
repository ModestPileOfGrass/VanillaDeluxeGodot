#include "ov042/killer_creator.h"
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
#include "main/connection_callback_queue.h"
#include "main/kind_overlays.h"
#include "main/display_and_geometry_init.h"
#include "main/rect_records.h"
#include "ov042/killer_cannon.h"
#include "ov042/killer.h"
#include "ov000/reactive_object.h"
#include "ov000/tile_contact_find.h"
#include "main/model_render.h"
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "timing.h"
#include "main/sound_ids.h"

KillerCreatorFn gAdvanceCreateWhilePlayerInRectFunc = &KillerCreator::AdvanceCreateWhilePlayerInRect;
KillerCreatorFn gAdvanceCreateAtHeadOffsetsFunc = KillerCreator::AdvanceCreateAtHeadOffsetsFunc();
KillerCreatorFn gAdvanceCreateAtTailOffsetsFunc = &KillerCreator::AdvanceCreateAtTailOffsets;
const s32 gViewOffsetYByIndex[8] = {131072, 524288, -65536, 884736, 327680, -65536, 622592, 622592};
inline KillerCreatorFn KillerCreator::AdvanceCreateAtHeadOffsetsFunc() {
    return &KillerCreator::AdvanceCreateAtHeadOffsets;
}
const s32 gViewOffsetXByIndex[8] = {-65536, 1048576, 262144, 786432, 1048576, -65536, -65536, 1048576};
ProcessKindRecord gKillerCreatorRecord = {{CreateKillerCreator, 0x3a, 0x48}, LoadKillerNsbmdWrapper};
Process *CreateKillerCreator(void) {
    return new KillerCreator();
}

BOOL LoadKillerNsbmdWrapper(void) {
    LoadKillerNsbmd();
    return TRUE;
}

BOOL KillerCreator::SetCurrentFunc(KillerCreatorFn *newFuncEntry) {
    if (mCurrentFuncEntry != newFuncEntry) {
        if (mCurrentFuncEntry != NULL) {
            mCurrentFuncStep = -1;
            (this->**mCurrentFuncEntry)();
        }
        mCurrentFuncEntry = newFuncEntry;
        mCurrentFuncStep = 0;
        (this->**mCurrentFuncEntry)();
    }
    return TRUE;
}

void KillerCreator::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFuncEntry == NULL) {
        SetCurrentFunc(&gAdvanceCreateWhilePlayerInRectFunc);
    }
    (this->**mCurrentFuncEntry)();
}

BOOL KillerCreator::TryFindPlayerInXRange() {
    if (GetSlotCount() == 1) {
        SlotPlayer *currentPlayer = GetCurrentSlotObject();
        s32 currentHorizontal = currentPlayer->mPos.x;
        if (mRangeMinX <= currentHorizontal && mRangeMaxX >= currentHorizontal) {
            return TRUE;
        }
        return FALSE;
    }
    SlotPlayer *secondPlayer = GetObjectBySlot(1);
    SlotPlayer *firstPlayer = GetObjectBySlot(0);
    s32 firstHorizontal = firstPlayer->mPos.x;
    if (mRangeMinX <= firstHorizontal && mRangeMaxX >= firstHorizontal) {
        mSlotIndex = firstPlayer->mOwnerSlot;
        return TRUE;
    }
    s32 secondHorizontal = secondPlayer->mPos.x;
    if (mRangeMinX <= secondHorizontal && mRangeMaxX >= secondHorizontal) {
        mSlotIndex = secondPlayer->mOwnerSlot;
        return TRUE;
    }
    return FALSE;
}

BOOL KillerCreator::IsPlayerInsideRect(SlotPlayer *player) {
    s32 rectValues[4];
    FindZoneRectById(mRectId, rectValues);
    s32 rectLeft = rectValues[0];
    s32 rectRight = rectLeft + rectValues[2];
    s32 rectTop = rectValues[1];
    s32 rectBottom = rectTop - rectValues[3];
    Vector *playerPosPtr = &player->mPos;
    if (rectLeft <= playerPosPtr->x && playerPosPtr->x <= rectRight && rectTop >= playerPosPtr->y &&
        playerPosPtr->y >= rectBottom) {
        return TRUE;
    }
    return FALSE;
}

void KillerCreator::CreateObjectAtHeightKind(SlotPlayer *player) {
    Vector createPos;
    createPos.x = 0;
    createPos.y = 0;
    createPos.z = 0x80000;
    s8 slotIndex = player->mOwnerSlot;
    createPos.x = gViewLeft[slotIndex] + gViewWidth[slotIndex] + 0x8000;
    if (mHeightKind == 0) {
        createPos.y = ((((AdvanceRandomAndSetCallerWrapper() >> 18) & 0x7f) + 32) << 12) - gViewTop[slotIndex];
    } else if (mHeightKind == 1) {
        createPos.y = player->mPos.y + player->mCenterOffset.y;
    } else {
        u8 spreadTiles = mSpreadTiles;
        createPos.y = mHomeY + (((spreadTiles * (AdvanceRandomAndSetCaller() & 0x7fff)) >> 15) << 12) - 0x8000;
    }
    CreateWithStartValues(PROCESS_KIND_KILLER, 3, &createPos, NULL, NULL, NULL);
}

BOOL KillerCreator::AdvanceCreateWhilePlayerInRect() {
    s8 step = mCurrentFuncStep;
    if (step == 0) {
        mCurrentFuncStep = step + 1;
        mTimer = 31;
    } else if (step != -1) {
        SlotPlayer *player = GetCurrentSlotObject();
        if (IsPlayerInsideRect(player) != 0) {
            if (mTimer != 0) {
                mTimer = mTimer - 1;
            }
            if (mTimer == FRAMES_PER_SECOND / 2) {
                s8 slotIndex = player->mOwnerSlot;
                Vector soundPos;
                soundPos.x = gViewLeft[slotIndex] + gViewWidth[slotIndex] + 0x40000;
                soundPos.y = player->mPos.y;
                soundPos.z = 0;
                StartSoundId(SE_EMY_KILLER_SHOT, &soundPos);
            }
            if (mTimer == 0) {
                mTimer = ((AdvanceRandomAndSetCallerWrapper() >> 16) & 0x3f) + 240;
                CreateObjectAtHeightKind(player);
            }
        }
    }
    return TRUE;
}

BOOL KillerCreator::AdvanceCreateAtHeadOffsets() {
    s8 step = mCurrentFuncStep;
    if (step == 0) {
        mCurrentFuncStep = step + 1;
        mTimer = 8;
    } else if (step != -1) {
        if (TryFindPlayerInXRange() != 0) {
            if (mTimer != 0) {
                mTimer = mTimer - 1;
            } else {
                mTimer = 160;
                Vector createPos;
                createPos.x = 0;
                createPos.y = 0;
                createPos.z = 0;
                for (u8 i = 0; i < 4; i++) {
                    createPos.x = gViewOffsetXByIndex[i] + gViewLeft[mSlotIndex];
                    createPos.y = -(gViewTop[mSlotIndex] + gViewOffsetYByIndex[i]);
                    createPos.z = 0x80000;
                    CreateWithStartValues(PROCESS_KIND_KILLER, i + 2, &createPos, NULL, NULL, NULL);
                    StartSoundId(SE_EMY_KILLER_SHOT, &createPos);
                }
            }
        }
    }
    return TRUE;
}

BOOL KillerCreator::AdvanceCreateAtTailOffsets() {
    s8 step = mCurrentFuncStep;
    if (step == 0) {
        mCurrentFuncStep = step + 1;
        mTimer = 8;
    } else if (step != -1) {
        if (TryFindPlayerInXRange() != 0) {
            if (mTimer != 0) {
                mTimer = mTimer - 1;
            } else {
                mTimer = 160;
                Vector createPos;
                createPos.x = 0;
                createPos.y = 0;
                createPos.z = 0;
                for (u8 i = 4; i < 8; i++) {
                    createPos.x = gViewOffsetXByIndex[i] + gViewLeft[mSlotIndex];
                    createPos.y = -(gViewTop[mSlotIndex] + gViewOffsetYByIndex[i]);
                    createPos.z = 0x80000;
                    CreateWithStartValues(PROCESS_KIND_KILLER, i + 2, &createPos, NULL, NULL, NULL);
                    StartSoundId(SE_EMY_KILLER_SHOT, &createPos);
                }
            }
        }
    }
    return TRUE;
}

s32 KillerCreator::TryInitOnCreate() {
    mHomeY = mPos.y;
    u32 param = mCreationParam;
    mHeightKind = param & 0xf;
    mSpreadTiles = (param >> 4) & 0xf;
    if (mSpreadTiles == 0) {
        mSpreadTiles = 1;
    }
    mRectId = param >> 8;
    mUnk_40a = (param >> 16) & 0xf;
    mVisible = 0;
    mPendingReactions = 1;
    SetCurrentFunc(&gAdvanceCreateWhilePlayerInRectFunc);
    return 1;
}

void KillerCreator::RequestEndUnlessMatchesSlotObject() {
    if (GetSlotCount() == 1) {
        u8 inputSlotValue = GetObjectBySlot(gOwnParticipantIndex)->mContainingRectId;
        if (inputSlotValue != mContainingRectId) {
            RequestEndAndAdjustEntry(1);
        }
        return;
    }
    u8 firstSlotValue = GetObjectBySlot(0)->mContainingRectId;
    u8 secondSlotValue = GetObjectBySlot(1)->mContainingRectId;
    if (firstSlotValue == mContainingRectId) {
        return;
    }
    if (secondSlotValue == mContainingRectId) {
        return;
    }
    RequestEndAndAdjustEntry(1);
}

s32 KillerCreator::AdvanceOnExecute() {
    AdvanceCurrentFuncOrDefault();
    RequestEndUnlessMatchesSlotObject();
    return 1;
}
