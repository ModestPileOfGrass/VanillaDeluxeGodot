#include "ov010/content_object.h"
#include "fixed12.h"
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
#include "main/display_and_geometry_init.h"
#include "ov000/world_object.h"

static inline BOOL IsLinkSessionActive() {
    return gLinkSessionKind != 0;
}

static inline BOOL IsSlotPlayerGroupObject(ColliderObject *reactiveObject) {
    return reactiveObject->mGroup == 1;
}

static inline BOOL IsInReactiveObjectGroup(ColliderObject *reactiveObject) {
    return reactiveObject->mGroup == WORLD_OBJECT_GROUP_REACTIVE_OBJECT;
}

void BumpingBlock::RecordContactSlotAndStrikeObject(BumpingBlock *block, ColliderObject *touchingObject) {
    if (IsSlotPlayerGroupObject(touchingObject)) {
        SlotPlayer *player = (SlotPlayer *) touchingObject;
        s8 power = player->mPower;
        s8 slot = touchingObject->mOwnerSlot;
        if (power == 3) {
            u8 groupBits = gExecuteBlockedMask & 0x24;
            if (groupBits) {
                block->mHasGiantContact = 0;
            } else {
                block->mGiantSlots[slot] = slot;
                block->mGiantVariants[slot] = 3;
                block->mHasGiantContact = 1;
            }
        }
        block->mContactSlots[slot] = slot;
        block->mUnk_416[slot] = 1;
        if (player->mMotionFlags & PLAYER_FLAG_GROUND_POUND_DIVE) {
            block->mContactKind = BUMPING_BLOCK_CONTACT_GROUND_POUND_DIVE;
        }
    }
    if (!IsInReactiveObjectGroup(touchingObject)) {
        return;
    }
    ReactiveObject *reactiveObject = (ReactiveObject *) touchingObject;
    if (reactiveObject->mBehaviorState == BEHAVIOR_STATE_BEING_CARRIED) {
        return;
    }
    if (block->mBumpDisabled != 0) {
        return;
    }
    if (block->mBumpActive == 0) {
        return;
    }
    if (reactiveObject->mFlags & 1) {
        reactiveObject->mFlags = reactiveObject->mFlags & ~1;
        u8 scoreKind = reactiveObject->mScoreKind;
        u8 chainCount = block->mChainCount;
        if (scoreKind != 2) {
            if (scoreKind == 0) {
                block->AddScoreAtOffsetUnlessTwoSlots(chainCount, 0, 0x18000, 0);
            } else {
                block->AddScoreAtOffset(chainCount, 0, 0x18000, 0);
            }
        }
        if (chainCount < 8) {
            chainCount = chainCount + 1;
        }
        block->mChainCount = chainCount;
    }
    reactiveObject->SetOwnerSlot(block->mOwnerSlot);
    reactiveObject->mPendingReactions = reactiveObject->mPendingReactions | PENDING_REACTION_HAZARD;
    reactiveObject->mHazardSide = block->IsRightOfOther(reactiveObject);
    if (reactiveObject->mKindNumber != PROCESS_KIND_CONTENT_OBJECT) {
        return;
    }
    ContentObject *contentObject = (ContentObject *) reactiveObject;
    u16 contentKind = contentObject->mKind;
    if (contentKind == 8 || contentKind == 1) {
        block->mContentStruck = 1;
    }
}

void BumpingBlock::RecordContactSlotAndMarkContent(BumpingBlock *block, ColliderObject *touchingObject) {
    if (IsSlotPlayerGroupObject(touchingObject)) {
        SlotPlayer *player = (SlotPlayer *) touchingObject;
        s8 power = player->mPower;
        s8 slot = touchingObject->mOwnerSlot;
        if (power == 3) {
            u8 groupBits = gExecuteBlockedMask & 0x24;
            if (groupBits) {
                block->mHasGiantContact = 0;
            } else {
                block->mGiantSlots[slot] = slot;
                block->mGiantVariants[slot] = 3;
                block->mHasGiantContact = 1;
            }
        }
        block->mContactSlots[slot] = slot;
        block->mUnk_416[slot] = 1;
        if (player->mMotionFlags & PLAYER_FLAG_GROUND_POUND_DIVE) {
            block->mContactKind = BUMPING_BLOCK_CONTACT_GROUND_POUND_DIVE;
        }
    }
    if (!IsInReactiveObjectGroup(touchingObject)) {
        return;
    }
    ReactiveObject *reactiveObject = (ReactiveObject *) touchingObject;
    if (reactiveObject->mBehaviorState == BEHAVIOR_STATE_BEING_CARRIED) {
        return;
    }
    if (block->mBumpDisabled != 0) {
        return;
    }
    if (block->mBumpActive == 0) {
        return;
    }
    if (reactiveObject->mKindNumber != PROCESS_KIND_CONTENT_OBJECT) {
        return;
    }
    ContentObject *contentObject = (ContentObject *) reactiveObject;
    u16 contentKind = contentObject->mKind;
    if (contentKind == 8 || contentKind == 1) {
        block->mContentStruck = 1;
    }
}

void BumpingBlock::RecordStrikerSlotAndStartBump(BumpingBlock *block, ColliderObject *touchingObject) {
    if (!IsSlotPlayerGroupObject(touchingObject)) {
        return;
    }
    SlotPlayer *player = (SlotPlayer *) touchingObject;
    s8 power = player->mPower;
    s8 slot = touchingObject->mOwnerSlot;
    if (power == 3) {
        u8 groupBits = gExecuteBlockedMask & 0x24;
        if (groupBits) {
            block->mHasGiantContact = 0;
        } else {
            block->mGiantSlots[slot] = slot;
            block->mGiantVariants[slot] = 2;
            block->mHasGiantContact = 1;
        }
    }
    block->mStrikerSlots[slot] = slot;
    block->mBumpActive = 1;
    block->mContactKind = 1;
}

void BumpingBlock::RecordStrikerSlot(BumpingBlock *block, ColliderObject *touchingObject) {
    if (!IsSlotPlayerGroupObject(touchingObject)) {
        return;
    }
    SlotPlayer *player = (SlotPlayer *) touchingObject;
    s8 power = player->mPower;
    s8 slot = touchingObject->mOwnerSlot;
    if (power == 3) {
        u8 groupBits = gExecuteBlockedMask & 0x24;
        if (groupBits) {
            block->mHasGiantContact = 0;
        } else {
            block->mGiantSlots[slot] = slot;
            block->mGiantVariants[slot] = 2;
            block->mHasGiantContact = 1;
        }
    }
    block->mStrikerSlots[slot] = slot;
    block->mContactKind = 1;
}

void BumpingBlock::RecordSideContact(BumpingBlock *block, ColliderObject *touchingObject) {
    if (!IsSlotPlayerGroupObject(touchingObject)) {
        return;
    }
    s32 horizontalGap = touchingObject->mPos.x - block->mPos.x;
    s8 slot = touchingObject->mOwnerSlot;
    u32 leftSide = (horizontalGap & 0x80000000) >> 31;
    block->mUnk_414[slot] = leftSide + 1;
    block->mUnk_409[slot] = slot;
    SlotPlayer *player = (SlotPlayer *) touchingObject;
    if (player->mPower == SLOT_PLAYER_STATE_POWER_GIANT) {
        if (!(u8) (gExecuteBlockedMask & 0x24)) {
            block->mGiantSlots[slot] = slot;
            block->mGiantVariants[slot] = leftSide ^ 1;
            block->mHasGiantContact = 1;
        } else {
            block->mHasGiantContact = 0;
            return;
        }
    }
}

void BumpingBlock::KnockBackSlotPlayer(u32 slot) {
    if (!IsLinkSessionActive()) {
        return;
    }
    SlotPlayer *slotPlayer = GetObjectBySlot(slot);
    u8 sideIndex = (((slotPlayer->mPos.x - mPos.x)) & 0x80000000) >> 31;
    PlaneVector knockBackSpeed;
    knockBackSpeed.mX = gSignByDirection[sideIndex] * 0xc00;
    knockBackSpeed.mY = 0x3000;
    slotPlayer->TryKnockBackHeavy(&knockBackSpeed, 0);
    mSlotLaunched[slot] = 1;
}

void BumpingBlock::KnockBackContactSlots() {
    if (mVelocity.y <= 0) {
        return;
    }
    if (mBumpDisabled != 0) {
        return;
    }
    if (mSlotLaunched[0] == 0 && mContactSlots[0] != -1) {
        KnockBackSlotPlayer(mContactSlots[0]);
    }
    if (mSlotLaunched[1] != 0) {
        return;
    }
    if (mContactSlots[1] == -1) {
        return;
    }
    KnockBackSlotPlayer(mContactSlots[1]);
}

void BumpingBlock::JumpSlotPlayer(u32 slot) {
    SlotPlayer *slotPlayer = GetObjectBySlot(slot);
    s32 jumpSpeed = slotPlayer->mPowerRecord->mJumpSpeed + 0x480;
    if (IsSpeedTableIndexOne(slotPlayer)) {
        jumpSpeed = MUL_FIXED12_ROUNDED(jumpSpeed, 0xd80);
    }
    slotPlayer->TryJumpWithSpeed(jumpSpeed, 0, 1, 1, 0);
    mSlotLaunched[slot] = 1;
}

void BumpingBlock::JumpContactSlots() {
    if (mVelocity.y <= 0) {
        return;
    }
    if (mBumpDisabled != 0) {
        return;
    }
    if (mSlotLaunched[0] == 0 && mContactSlots[0] != -1) {
        JumpSlotPlayer(mContactSlots[0]);
    }
    if (mSlotLaunched[1] != 0) {
        return;
    }
    if (mContactSlots[1] == -1) {
        return;
    }
    JumpSlotPlayer(mContactSlots[1]);
}

void BumpingBlock::ResetBumpState() {
    mBumpScale.mX = BUMPING_BLOCK_BUMP_SCALE_MIN;
    mBumpScale.mY = BUMPING_BLOCK_BUMP_SCALE_MIN;
    mSlotLaunched[0] = 0;
    mSlotLaunched[1] = 0;
    mContactSlots[0] = -1;
    mContactSlots[1] = -1;
    mStrikerSlots[0] = -1;
    mStrikerSlots[1] = -1;
    mUnk_409[0] = -1;
    mUnk_409[1] = -1;
    mGiantSlots[0] = -1;
    mGiantSlots[1] = -1;
    mGiantVariants[0] = 0;
    mGiantVariants[1] = 0;
    mBumpActive = 0;
    mContentStruck = 0;
    mHasGiantContact = 0;
    mContactKind = 0;
    mBumpDisabled = 0;
}
