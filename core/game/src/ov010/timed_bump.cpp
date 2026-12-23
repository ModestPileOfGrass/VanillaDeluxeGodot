#include "ov010/content_object.h"
#include "ov010/content_block.h"
#include "ov010/content_object_value_tables.h"
#include "ov000/reactive_object.h"
#include "main/model_render.h"
#include "types.h"
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/file_slot.h"
#include "ov000/tile_contact.h"
#include "ov000/tile_contact_find.h"
#include "main/line_attachment.h"
#include "parent_start_and_heap_forwarding.h"
#include "itcm/tile_contact_itcm.h"
#include "main/sound_requests.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "ov010/bumping_block.h"
#include "ov010/timed_bump.h"
#include "ov010/attribute_edge_row_marker.h"
#include "ov010/attribute_rect_marker.h"
#include "ov010/attribute_edge_marker.h"
#include "ov010/scroll_zone_marker.h"
#include "ov010/path_scroll_marker.h"
#include "ov010/scroll_edge_marker.h"
#include "ov010/model_projectile.h"
#include "ov010/transient.h"
#include "timing.h"

const TileBoundsRecord gTimedBumpBounds = {0x10080000, 0, 0x11000};

ProcessKindRecord gTimedBumpRecord = {{CreateTimedBump, 0xf1, 0x115}, 0};

Process *CreateTimedBump(void) {
    return new TimedBump();
}

BOOL TimedBump::SetCurrentFunc(TimedBumpFn newFunc, u8 slot) {
    if (mCurrentFuncs[slot] != newFunc) {
        if (mCurrentFuncs[slot] != 0) {
            mCurrentFuncSteps[slot] = -1;
            (this->*mCurrentFuncs[slot])(slot);
        }
        mCurrentFuncs[slot] = newFunc;
        mCurrentFuncSteps[slot] = 0;
        (this->*mCurrentFuncs[slot])(slot);
    }
    return TRUE;
}

void TimedBump::AdvanceCurrentFuncOrDefault(u8 slot) {
    if (mCurrentFuncs[slot] == 0) {
        SetCurrentFunc(&TimedBump::AdvanceBumpUntilTimerEnds, slot);
    }
    (this->*mCurrentFuncs[slot])(slot);
}

s32 TimedBump::ReactToHazard() {}

void TimedBump::JumpOrKnockBackContactSlots() {
    if (mBumpKind == 2) {
        JumpContactSlots();
    } else {
        KnockBackContactSlots();
    }
}

BOOL TimedBump::AdvanceBumpUntilTimerEnds(u8 slot) {
    s8 *stepPointer = &mCurrentFuncSteps[slot];
    if (*stepPointer == 0) {
        mEndTimer = 4;
        *stepPointer = *stepPointer + 1;
        mBumpActive = 1;
    } else if (*stepPointer != -1) {
        mMainTileContact.RefreshContactFlags(0);
        if (mEndTimer != 0) {
            mEndTimer--;
            JumpOrKnockBackContactSlots();
        } else {
            this->RequestEnd();
        }
    }
    return TRUE;
}

s32 TimedBump::TryInitOnCreate() {
    u32 variant;
    u32 initWord = mCreationParam;
    variant = (initWord >> 4) & 3;
    mVariant = variant;
    mBumpKind = (initWord >> 24) & 3;
    mPos.x += 0x8000;
    mPos.y -= 0x10000;
    mMainTileContact.SetBoundsFromObject(this, NULL, &gTimedBumpBounds, NULL, NULL);
    u8 slotIndex = (initWord >> 16) & 3;
    s8 ownerSlot = slotIndex;
    mOwnerSlot = ownerSlot;
    mMainTileContact.mOwnerSlot = ownerSlot;
    BOOL isSlotPowerGiant = FALSE;
    if (slotIndex != 3) {
        BOOL isGiant = GetObjectBySlot(slotIndex)->mPower == SLOT_PLAYER_STATE_POWER_GIANT;
        if (isGiant) {
            isSlotPowerGiant = TRUE;
        }
    }
    u16 giantAndRandomBits = 0;
    if (isSlotPowerGiant) {
        giantAndRandomBits = 2;
    }
    if (AdvanceRandomAndSetCallerWrapper() & 0x80000000) {
        giantAndRandomBits = giantAndRandomBits + 1;
    }
    mUnk_4e0 = giantAndRandomBits;
    mCurrentFuncSlot = 4;
    mInList = 0;
    mChainCount = 1;
    if (((initWord >> 12) & 0xf) == 0) {
        mScale.x = 0x1000;
        mScale.y = 0x1000;
        mScale.z = 0x1000;
        if (mVariant != 3) {
            mBoundsScale.x = mScale.x;
            mBoundsScale.y = mScale.y;
            mBoundsScale.z = mScale.z;
            mBoundsRecord.mTopContactFunc = BumpingBlock::RecordContactSlotAndStrikeObject;
            mBoundsRecord.mUndersideContactFunc = (BoundsContactFn) BumpingBlock::RecordStrikerSlotAndStartBump;
            mBoundsRecord.mSideContactFunc = NULL;
            mBoundsRecord.mLeft = -0x8000;
            mBoundsRecord.mTop = 0x10000;
            mBoundsRecord.mRight = 0x8000;
            mBoundsRecord.mBottom = 0;
            mBounds.InitFromRecord(this, &mBoundsRecord, 0, 0, &mBoundsScale);
            mBounds.mOptionFlags = 1;
            mBounds.AddToList();
            mVelocity.y = 0x1000;
            mInList = 1;
        }
    }
    ResetBumpState();
    SetCurrentFunc(&TimedBump::AdvanceBumpUntilTimerEnds, mCurrentFuncSlot);
    AddTransientToPool(0x16, &mPos, 0, 0, ownerSlot, variant | ((u8) ((initWord >> 20) & 0xf) << 8));
    return 1;
}

s32 TimedBump::AdvanceOnExecute() {
    AdvanceCurrentFuncOrDefault(mCurrentFuncSlot);
    if (mInList != 0) {
        mBounds.RefreshBounds();
    }
    mContactSlots[0] = -1;
    mContactSlots[1] = -1;
    mStrikerSlots[0] = -1;
    mStrikerSlots[1] = -1;
    mUnk_3e0 = 0;
    mUnk_3e1 = 0;
    mSlotContactBlockRemaining[2] = 0;
    return 1;
}

s32 TimedBump::DrawObject() {
    return 1;
}

void TimedBump::NotifyEndRequested() {}

s32 TimedBump::Release() {
    if (mInList != 0) {
        mBounds.RemoveFromList();
    }
    return 1;
}

