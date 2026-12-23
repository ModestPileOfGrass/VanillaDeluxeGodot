#include "ov129/live_pool.h"
#include "ov129/multi_character.h"
#include "types.h"
#include "ov127/floater.h"
#include "main/file_slot.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov130/model_render_default_scale.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/model_render.h"
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "model_draw_state.h"
#include "main/kind_overlays.h"
#include "main/sub_oam_entries.h"
#include "main/display_and_geometry_init.h"
#include "ov129/common.h"
#include "main/common.h"
#include "ov129/entries_and_counters.h"
#include "autoload_3/scratch_matrix.h"
#include "main/connection_callback_queue.h"
#include "main/main_oam_entries.h"
#include "autoload_2/vector_arithmetic.h"
#include "main/line_attachment.h"
#include "ov127/matrix_entry.h"
#include "ov129/live_scene.h"
#include "fixed_vector_math_2.h"
#include "billboard_opcodes_and_draw_setup.h"
#include "animation_object_calc.h"
#include "fixed_vector_math_3.h"

void LiveItem::AddToOwnerList(LivePool *owner) {
    owner->AddToActiveList(this);
}

void LiveItem::RemoveFromOwnerList() {
    mOwner->RemoveFromActiveList(this);
}

void LivePool::InitSlots(void *storage, s32 stride, s32 count) {
    u8 *slotAddress = (u8 *) storage;
    for (s32 i = 0; i < count; i++) {
        mSlots[i] = (LiveToken *) slotAddress;
        slotAddress += stride;
    }
    mSlotCount = count;
    ClearSlots();
}

void LivePool::StartFirstFreeSlot(LiveItemStartRecord *startRecord) {
    for (s32 i = 0; i < mSlotCount; i++) {
        if (mSlots[i]->mIsActive == 0) {
            mSlots[i]->StartFromRecord(startRecord);
            mSlots[i]->AddToOwnerList(this);
            return;
        }
    }
}

void LivePool::AddToActiveList(LiveItem *object) {
    object->mNext = mActiveList;
    mActiveList = object;
    object->mOwner = this;
}

void LivePool::RemoveFromActiveList(LiveItem *object) {
    LiveItem *previous = mActiveList;
    if (previous == object) {
        mActiveList = object->mNext;
        return;
    }
    LiveItem *current = previous->mNext;
    while (current != NULL) {
        if (current == object) {
            previous->mNext = object->mNext;
            return;
        }
        previous = current;
        current = current->mNext;
    }
}

void LivePool::ClearSlots() {
    for (s32 i = 0; i < mSlotCount; i++) {
        mSlots[i]->mIsActive = 0;
    }
    mActiveList = NULL;
}

void LivePool::UpdateLiveItems() {
    for (LiveItem *liveItem = mActiveList; liveItem != NULL; liveItem = liveItem->mNext) {
        liveItem->UpdateLiveItem();
    }
}

void LivePool::DrawLiveItems() {
    for (LiveItem *liveItem = mActiveList; liveItem != NULL; liveItem = liveItem->mNext) {
        liveItem->DrawLiveItem();
    }
}

void PosIndexLiveItem::StartFromRecord(LiveItemStartRecord *startRecord) {
    PlaneVector startPos;
    startPos.mX = startRecord->mStartPos.mX;
    startPos.mY = startRecord->mStartPos.mY;
    StartAtPosWithIndex(&startPos, startRecord->mPlayerIndex);
}

void LivePool::StartFirstFreeSlotAtPos(PlaneVector *position, s16 playerIndex) {
    LiveItemStartRecord startRecord;
    startRecord.mStartPos.mX = position->mX;
    startRecord.mStartPos.mY = position->mY;
    startRecord.mPlayerIndex = playerIndex;
    StartFirstFreeSlot(&startRecord);
}
