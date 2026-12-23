#include "ov054/view_top_object_creator.h"
#include "main/sound_requests.h"
#include "ov054/common.h"
#include "ov000/reactive_object.h"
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
#include "main/connection_callback_queue.h"
#include "main/kind_overlays.h"
#include "main/display_and_geometry_init.h"
#include "main/rect_records.h"
#include "ov000/course_scene.h"
#include "ov000/world_object.h"
#include "ov054/flag_tile_rect.h"
#include "ov054/coin_creator.h"
#include "ov054/entrance_collider.h"
#include "func_step.h"

ViewTopObjectCreatorFn gViewTopInRectFuncEntry = &ViewTopObjectCreator::AdvanceCreateInRect;
ViewTopObjectCreatorFn gViewTopOnceFuncEntry = &ViewTopObjectCreator::AdvanceCreateOnce;

ProcessKindRecord gViewTopObjectCreatorRecord = {{CreateViewTopObjectCreator, 0x3e, 0x4c},
                                                 ViewTopObjectCreator::NopLoadFiles};

const u16 gViewTopObjectKinds[2] = {0x53, 0x42};
const u16 gViewTopOnceObjectKinds[2] = {0x42, 0x53};
const s32 gViewTopOffsetXByIndex[3] = {-65536, 0, 0x10000};
const s32 gViewTopOffsetXByCount[5] = {-262144, -131072, 0, 0x20000, 0x40000};

Process *CreateViewTopObjectCreator(void) {
    return new ViewTopObjectCreator;
}

BOOL ViewTopObjectCreator::NopLoadFiles() {
    return TRUE;
}

BOOL ViewTopObjectCreator::SetCurrentFunc(ViewTopObjectCreatorFn *newFuncEntry) {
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

void ViewTopObjectCreator::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFuncEntry == NULL) {
        SetCurrentFunc(&gViewTopInRectFuncEntry);
    }
    (this->*(*mCurrentFuncEntry))();
}

BOOL ViewTopObjectCreator::IsInsideRect(SlotPlayer *slotPlayer) {
    s32 rect[4];
    FindZoneRectById(mRectId, rect);
    s32 minX = rect[0];
    s32 maxX = minX + rect[2];
    s32 maxY = rect[1];
    s32 minY = maxY - rect[3];
    Vector *slotPlayerPos = &slotPlayer->mPos;
    if (minX <= slotPlayerPos->x && slotPlayerPos->x <= maxX && maxY >= slotPlayerPos->y && slotPlayerPos->y >= minY) {
        return TRUE;
    }
    return FALSE;
}

s32 ViewTopObjectCreator::GetEmptyChildIndex() {
    for (s32 i = 0; i < 8; i++) {
        if (mChildIds[i] == 0) {
            return i;
        }
    }
    return -1;
}

void ViewTopObjectCreator::CreateObjectAtViewTop(s8 slotIndex) {
    Vector createPos(0, 0, 0x80000);
    s32 createX;
    u32 offsetIndex;
    createPos.y = 0x10000 - gViewTop[slotIndex];
    s32 viewCenterX = gViewLeft[slotIndex] + (gViewWidth[slotIndex] >> 1);
    s32 createParam = 0;
    if (mObjectKinds[slotIndex] == 0x42) {
        createParam = 4;
    }
    if (mObjectKinds[slotIndex] == 0x53) {
        createParam = 1;
    }
    s32 emptyChildIndex = GetEmptyChildIndex();
    if (emptyChildIndex == -1) {
        return;
    }
    u32 scaledRandom = (AdvanceRandomAndSetCaller() & 0x7fff) * 3;
    offsetIndex = scaledRandom >> 15;
    offsetIndex = (s8) offsetIndex;
    createX = viewCenterX + gViewTopOffsetXByCount[mCreateRemaining[slotIndex] - 1];
    createX += gViewTopOffsetXByIndex[offsetIndex];
    createPos.x = createX;
    Process *createdObject = CreateWithStartValues(mObjectKinds[slotIndex], createParam, &createPos, NULL, NULL, NULL);
    if (createdObject != NULL) {
        mChildIds[emptyChildIndex] = createdObject->mId;
    }
}

void ViewTopObjectCreator::StartCreatingFor(SlotPlayer *slotPlayer) {
    s8 slotIndex = slotPlayer->mOwnerSlot;
    if (mCreateRemaining[slotIndex] != 0) {
        return;
    }
    mCreateRemaining[slotIndex] = 5;
    mPlayers[slotIndex] = slotPlayer;
    mObjectKinds[slotIndex] = gViewTopObjectKinds[((AdvanceRandomAndSetCaller() & 0x7fff) * 2) >> 15];
}

BOOL ViewTopObjectCreator::AdvanceCreateInRect() {
    s32 j;
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
    } else if (step != FUNC_STEP_EXIT) {
        if (GetSlotCount() == 1) {
            if ((gGlobalReactionFlags & 0x1e) != 0) {
                SlotPlayer *currentSlotPlayer = GetCurrentSlotObject();
                if (IsInsideRect(currentSlotPlayer) != 0) {
                    StartCreatingFor(currentSlotPlayer);
                }
            }
        } else {
            if ((gGlobalReactionFlags & 0xa) != 0) {
                SlotPlayer *slot0Player = GetObjectBySlot(0);
                if (IsInsideRect(slot0Player) != 0) {
                    StartCreatingFor(slot0Player);
                }
            }
            if ((gGlobalReactionFlags & 0x14) != 0) {
                SlotPlayer *slot1Player = GetObjectBySlot(1);
                if (IsInsideRect(slot1Player) != 0) {
                    StartCreatingFor(slot1Player);
                }
            }
        }
        for (j = 0; j < 8; j++) {
            if (mChildIds[j] != 0) {
                if (FindObjectById(mChildIds[j]) == NULL) {
                    mChildIds[j] = 0;
                }
            }
        }

        for (j = 0; j < 2; j++) {
            if (mCreateRemaining[j] != 0) {
                CreateObjectAtViewTop(j);
                mCreateRemaining[j] = mCreateRemaining[j] - 1;
            }
        }
    }
    return TRUE;
}
BOOL ViewTopObjectCreator::AdvanceCreateOnce() {
    s8 step = mCurrentFuncStep;
    u32 offsetIndex;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        SlotPlayer *currentSlotObject = GetCurrentSlotObject();
        mCreateRemaining[0] = 5;
        mPlayers[0] = currentSlotObject;
        mObjectKinds[0] = gViewTopOnceObjectKinds[mKindIndex];
    } else if (step != FUNC_STEP_EXIT) {
        if (mCreateRemaining[0] != 0) {
            s8 slotIndex = mPlayers[0]->mOwnerSlot;
            Vector createPos(0, 0, 0x80000);
            createPos.y = 0x10000 - gViewTop[slotIndex];
            s32 viewCenterX = gViewLeft[slotIndex] + (gViewWidth[slotIndex] >> 1);
            if (CountByRegisteredId(this, mObjectKinds[0]) < 6) {
                u32 maskedRandom = AdvanceRandomAndSetCaller() & 0x7fff;
                offsetIndex = maskedRandom * 3 >> 15;
                offsetIndex = (s32) offsetIndex;
                createPos.x = viewCenterX + gViewTopOffsetXByCount[mCreateRemaining[0] - 1] +
                              *(gViewTopOffsetXByIndex + offsetIndex);
                if (mObjectKinds[0] == 0x42) {
                    CreateWithStartValues(mObjectKinds[0], 4, &createPos, NULL, NULL, NULL);
                }
                if (mObjectKinds[0] == 0x53) {
                    CreateObjectByKind(0x94, 1, &createPos);
                }
            }
            mCreateRemaining[0] = mCreateRemaining[0] - 1;
        } else {
            this->RequestEnd();
        }
    }
    return TRUE;
}

s32 ViewTopObjectCreator::TryInitOnCreate() {
    s32 i;
    u32 packedValue = mCreationParam;
    mRectId = packedValue >> 8;
    mIsOneShot = (packedValue >> 28) & 0xf;
    mCreateRemaining[0] = 0;
    mCreateRemaining[1] = 0;
    mVisible = 0;
    mPendingReactions = 1;
    for (i = 0; i < 8; i++) {
        mChildIds[i] = 0;
    }
    if (mIsOneShot == 0) {
        SetCurrentFunc(&gViewTopInRectFuncEntry);
    } else {
        mKindIndex = (packedValue >> 24) & 0xf;
        SetCurrentFunc(&gViewTopOnceFuncEntry);
    }
    return 1;
}

void ViewTopObjectCreator::RequestEndIfNoPlayerInZone() {
    if (GetSlotCount() == 1) {
        SlotPlayer *singlePlayer = GetObjectBySlot(gOwnParticipantIndex);
        if (singlePlayer->mContainingRectId == mContainingRectId) {
            return;
        }
        RequestEndAndAdjustEntry(1);
    } else {
        u8 slot0RectId = GetObjectBySlot(0)->mContainingRectId;
        u8 slot1RectId = GetObjectBySlot(1)->mContainingRectId;
        if (slot0RectId == mContainingRectId) {
            return;
        }
        if (slot1RectId == mContainingRectId) {
            return;
        }
        RequestEndAndAdjustEntry(1);
    }
}

s32 ViewTopObjectCreator::AdvanceOnExecute() {
    AdvanceCurrentFuncOrDefault();
    if (mIsOneShot == 0) {
        RequestEndIfNoPlayerInZone();
    }
    return 1;
}
