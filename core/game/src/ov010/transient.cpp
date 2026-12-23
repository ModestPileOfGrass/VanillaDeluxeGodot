#include "ov010/model_projectile.h"
#include "ov010/transient.h"
#include "types.h"
#include "ov010/common.h"
#include "ov011/file_table_slot_entry_tables.h"
#include "main/sound_requests.h"
#include "main/frame_counter.h"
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
#include "ov010/projectile.h"
#include "ov010/goomba.h"
#include "ov010/frame_cycles.h"
#include "ov000/tile_contact.h"
#include "ov000/tile_contact_find.h"
#include "main/line_attachment.h"
#include "parent_start_and_heap_forwarding.h"
#include "itcm/tile_contact_itcm.h"
#include "ov010/koopa_troopa.h"
#include "main/display_and_geometry_init.h"
#include "main/main_oam_entries.h"
#include "main/kind_overlays.h"
#include "ov010/course_camera.h"
#include "ov010/model_object.h"
#include "ov010/animated_model_object.h"
#include "ov010/bulge_curve_strip.h"
#include "main/model_render.h"
#include "particle_system.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "ov052/slot_value_digit_oam_entries.h"
#include "main/sound_ids.h"

enum {
    HANDLER_ADVANCE_TWO_THOUSAND_POINTS,
    HANDLER_SETUP_FOUR_THOUSAND_POINTS,
    HANDLER_DRAW_ONE_HUNDRED_POINTS,
    HANDLER_ADVANCE_FOUR_THOUSAND_POINTS,
    HANDLER_SETUP_EIGHT_THOUSAND_POINTS,
    HANDLER_DRAW_EIGHT_THOUSAND_POINTS,
    HANDLER_DRAW_SIX_FRAMES,
    HANDLER_ADVANCE_EIGHT_THOUSAND_POINTS,
    HANDLER_SETUP_ONE_UP,
    HANDLER_DRAW_ONE_UP,
    HANDLER_ADVANCE_ONE_UP,
    HANDLER_SETUP_FIRST_PARTS,
    HANDLER_DRAW_KIND_10,
    HANDLER_DRAW_FIVE_FRAMES,
    HANDLER_DRAW_RISE_THEN_TO_COUNT_POSITION,
    HANDLER_ADVANCE_TEN_POINTS,
    HANDLER_ADVANCE_KIND_10,
    HANDLER_SETUP_KIND_11,
    HANDLER_DRAW_KIND_11,
    HANDLER_DRAW_TEN_POINTS,
    HANDLER_SETUP_KIND_12,
    HANDLER_DRAW_KIND_12,
    HANDLER_ADVANCE_KIND_12,
    HANDLER_SETUP_KIND_13,
    HANDLER_DRAW_KIND_13,
    HANDLER_ADVANCE_KIND_13,
    HANDLER_SETUP_KIND_14,
    HANDLER_DRAW_KIND_14,
    HANDLER_ADVANCE_KIND_14,
    HANDLER_SETUP_RISE_THEN_TO_COUNT_POSITION,
    HANDLER_SETUP_TWO_THOUSAND_POINTS,
    HANDLER_ADVANCE_RISE_THEN_TO_COUNT_POSITION,
    HANDLER_SETUP_FALL_ON_SCREEN,
    HANDLER_DRAW_FALL_ON_SCREEN,
    HANDLER_ADVANCE_FALL_ON_SCREEN,
    HANDLER_SETUP_FALL_IN_WORLD,
    HANDLER_DRAW_FALL_IN_WORLD,
    HANDLER_ADVANCE_FALL_IN_WORLD,
    HANDLER_SETUP_ENTRY_TABLE,
    HANDLER_DRAW_TWO_THOUSAND_POINTS,
    HANDLER_ADVANCE_ENTRY_TABLE_THEN_REMOVE,
    HANDLER_DRAW_FOUR_THOUSAND_POINTS,
    HANDLER_DRAW_ENTRY_TABLE,
    HANDLER_ADVANCE_SIX_FRAMES,
    HANDLER_SETUP_SIX_FRAMES,
    HANDLER_SETUP_TEN_POINTS,
    HANDLER_ADVANCE_FIVE_FRAMES,
    HANDLER_ADVANCE_ONE_HUNDRED_POINTS,
    HANDLER_DRAW_FIRST_PARTS,
    HANDLER_ADVANCE_KIND_11,
    HANDLER_SETUP_THROTTLED_PARTS,
    HANDLER_DRAW_THROTTLED_PARTS,
    HANDLER_ADVANCE_THROTTLED_PARTS,
    HANDLER_SETUP_SCATTERED_PARTS,
    HANDLER_DRAW_SCATTERED_PARTS,
    HANDLER_ADVANCE_SCATTERED_PARTS,
    HANDLER_SETUP_RISE_AND_PULSE,
    HANDLER_DRAW_BY_INIT_VALUE,
    HANDLER_ADVANCE_RISE_AND_PULSE,
    HANDLER_ADVANCE_ONE_THOUSAND_POINTS,
    HANDLER_SETUP_FOUR_HUNDRED_POINTS,
    HANDLER_SETUP_FIVE_FRAMES,
    HANDLER_SETUP_KIND_10,
    HANDLER_ADVANCE_FIRST_PARTS,
};

static inline s32 GetViewLeftForSlot(s32 slot) {
    return gViewLeft[slot];
}

static inline Vec3 *GetVectorAsVec3(Vector *vector) {
    return vector;
}

static inline BOOL IsSlotPlayerGiant(SlotPlayer *slotObject) {
    return slotObject->mPower == SLOT_PLAYER_STATE_POWER_GIANT;
}

const s32 gScatterPartVelocityXs[4] = {-0x1000, 0x1000, -0x1000, 0x1000};
TransientPool *gTransientPool;
extern "C" const s32 gThrottledPartRowsGiantFirst[40] = {
    -0x4000, 0,      0x6000, 0x1000, -0x6000, 0x1000, -0x1000, 0x2800, -0x1000, 0x1000,
    0x4000,  0,      0x5000, 0x3000, -0x5000, 0x3000, 0x1000,  0x2800, 0x1000,  0x1000,
    -0x4000, 0x6c00, 0x6000, 0x3000, -0x6000, 0x3000, -0x1800, 0x3000, -0x1800, 0x1800,
    0x4000,  0x6c00, 0x5000, 0x1000, -0x5000, 0x1000, 0x1800,  0x3000, 0x1800,  0x1800};
s16 gThrottledPartsLive;
extern "C" const s32 gThrottledPartRowsGiantSecond[40] = {
    0,       0,      0x6000, 0x1000, -0x6000, 0x1000, -0x1000, 0x2800, -0x1000, 0x1000,
    -0x4000, 0x3600, 0x5000, 0x3000, -0x5000, 0x3000, 0x1000,  0x2800, 0x1000,  0x1000,
    0x4000,  0x3c00, 0x6000, 0x3000, -0x6000, 0x3000, -0x1800, 0x3000, -0x1800, 0x1800,
    0,       0x6c00, 0x5000, 0x1000, -0x5000, 0x1000, 0x1800,  0x3000, 0x1800,  0x1800};
const s32 gCountPositionXs[8] = {0x10000, 0x20000, 0x30000, 0x40000, 0x50000, 0x60000, 0x70000, 0x80000};
TransientPool::TransientPool() {
    gTransientPool = this;
    mActiveCount = 0;
    s8 i = 0;
    for (; i < 32; i++) {
        mTransients[i].mPoolIndex = i;
    }
}

TransientPool::~TransientPool() {
    gTransientPool = NULL;
}

BOOL TransientPool::NopAlwaysTrue() {
    return TRUE;
}

BOOL TransientPool::AddTransient(s32 kind, Vector *pos, u32 unreadValue, s16 direction, s8 slotIndex, u32 initValue) {
    s8 i;
    Transient *transient = mTransients;
    if (mActiveCount >= 32) {
        RemoveTransient(mActiveIndices[0]);
    }
    i = 0;
    for (; i < 32; i++) {
        if (transient->mPresent == 0) {
            transient->SetupAtPosition(kind, pos, unreadValue, direction, slotIndex, initValue);
            if (kind == TRANSIENT_KIND_LIVE_THROTTLED_PARTS) {
                AddLiveThrottledParts();
            }
            mActiveIndices[mActiveCount] = i;
            mActiveCount = mActiveCount + 1;
            return TRUE;
        }
        transient++;
    }
    return FALSE;
}

void TransientPool::DrawTransients() {
    s8 i = 0;
    for (; i < mActiveCount; i++) {
        mTransients[mActiveIndices[i]].Draw();
    }
}

void TransientPool::UpdateTransients() {
    s8 i = 0;
    for (; i < mActiveCount; i++) {
        mTransients[mActiveIndices[i]].AdvanceCurrentFunc();
    }
}

void TransientPool::RemoveTransient(s32 poolIndex) {
    s8 i = 0;
    for (; i < mActiveCount; i++) {
        if (poolIndex == mActiveIndices[i]) {
            mTransients[mActiveIndices[i]].ClearPresent();
            if (mTransients[mActiveIndices[i]].mKind == TRANSIENT_KIND_LIVE_THROTTLED_PARTS) {
                RemoveLiveThrottledParts();
            }
            s8 j = i + 1;
            while (j < mActiveCount) {
                mActiveIndices[i] = mActiveIndices[j];
                i++;
                j++;
            }

            mActiveCount -= 1;
            return;
        }
    }
}

BOOL ForwardToTransientPoolNop(void) {
    return gTransientPool->NopAlwaysTrue();
}

BOOL AddTransientForSlotToPool(s8 kind, Vector *pos, s8 slotIndex) {
    return gTransientPool->AddTransient(kind, pos, 0, 0, slotIndex, 0);
}

void AddTransientToPool(u32 kind, Vector *pos, u32 unreadValue, s16 direction, s8 slotIndex, u32 initValue) {
    gTransientPool->AddTransient(kind, pos, unreadValue, direction, slotIndex, initValue);
}

void DrawTransientPool(void) {
    gTransientPool->DrawTransients();
}

void UpdateTransientPool(void) {
    gTransientPool->UpdateTransients();
}

void RemoveTransientFromPool(s32 poolIndex) {
    gTransientPool->RemoveTransient(poolIndex);
}

TransientPart::TransientPart() {}

Transient::Transient() {
    mPoolIndex = 0;
    mPresent = 0;
    mKind = 0;
    TransientFn noFunc = 0;
    mDrawFunc = noFunc;
    mCurrentFunc = noFunc;
}

Transient::~Transient() {}

TransientPart::~TransientPart() {}

BOOL Transient::SetupAtPosition(s32 kind, Vector *pos, u32 unreadValue, s16 direction, s8 slotIndex, u32 initValue) {
    static TransientKindFuncs kindFuncs[25] = {
        {&Transient::CopySlotValue, HandlerFor(HANDLER_DRAW_ONE_HUNDRED_POINTS),
         HandlerFor(HANDLER_ADVANCE_ONE_HUNDRED_POINTS)},
        {&Transient::CopySlotValue, &Transient::DrawByKind, &Transient::AdvanceUntilTimerOrChange},
        {HandlerFor(HANDLER_SETUP_FOUR_HUNDRED_POINTS), &Transient::DrawByKind, &Transient::AdvanceUntilTimerOrChange},
        {&Transient::CopySlotValue, &Transient::DrawByKind, &Transient::AdvanceUntilTimerOrChange},
        {&Transient::CopySlotValue, &Transient::DrawByKind, HandlerFor(HANDLER_ADVANCE_ONE_THOUSAND_POINTS)},
        {HandlerFor(HANDLER_SETUP_TWO_THOUSAND_POINTS), HandlerFor(HANDLER_DRAW_TWO_THOUSAND_POINTS),
         HandlerFor(HANDLER_ADVANCE_TWO_THOUSAND_POINTS)},
        {HandlerFor(HANDLER_SETUP_FOUR_THOUSAND_POINTS), HandlerFor(HANDLER_DRAW_FOUR_THOUSAND_POINTS),
         HandlerFor(HANDLER_ADVANCE_FOUR_THOUSAND_POINTS)},
        {HandlerFor(HANDLER_SETUP_EIGHT_THOUSAND_POINTS), HandlerFor(HANDLER_DRAW_EIGHT_THOUSAND_POINTS),
         HandlerFor(HANDLER_ADVANCE_EIGHT_THOUSAND_POINTS)},
        {HandlerFor(HANDLER_SETUP_ONE_UP), HandlerFor(HANDLER_DRAW_ONE_UP), HandlerFor(HANDLER_ADVANCE_ONE_UP)},
        {HandlerFor(HANDLER_SETUP_TEN_POINTS), HandlerFor(HANDLER_DRAW_TEN_POINTS),
         HandlerFor(HANDLER_ADVANCE_TEN_POINTS)},
        {HandlerFor(HANDLER_SETUP_KIND_10), HandlerFor(HANDLER_DRAW_KIND_10), HandlerFor(HANDLER_ADVANCE_KIND_10)},
        {HandlerFor(HANDLER_SETUP_KIND_11), HandlerFor(HANDLER_DRAW_KIND_11), HandlerFor(HANDLER_ADVANCE_KIND_11)},
        {HandlerFor(HANDLER_SETUP_KIND_12), HandlerFor(HANDLER_DRAW_KIND_12), HandlerFor(HANDLER_ADVANCE_KIND_12)},
        {HandlerFor(HANDLER_SETUP_KIND_13), HandlerFor(HANDLER_DRAW_KIND_13), HandlerFor(HANDLER_ADVANCE_KIND_13)},
        {HandlerFor(HANDLER_SETUP_KIND_14), HandlerFor(HANDLER_DRAW_KIND_14), HandlerFor(HANDLER_ADVANCE_KIND_14)},
        {HandlerFor(HANDLER_SETUP_RISE_THEN_TO_COUNT_POSITION), HandlerFor(HANDLER_DRAW_RISE_THEN_TO_COUNT_POSITION),
         HandlerFor(HANDLER_ADVANCE_RISE_THEN_TO_COUNT_POSITION)},
        {HandlerFor(HANDLER_SETUP_FALL_ON_SCREEN), HandlerFor(HANDLER_DRAW_FALL_ON_SCREEN),
         HandlerFor(HANDLER_ADVANCE_FALL_ON_SCREEN)},
        {HandlerFor(HANDLER_SETUP_FALL_IN_WORLD), HandlerFor(HANDLER_DRAW_FALL_IN_WORLD),
         HandlerFor(HANDLER_ADVANCE_FALL_IN_WORLD)},
        {HandlerFor(HANDLER_SETUP_ENTRY_TABLE), HandlerFor(HANDLER_DRAW_ENTRY_TABLE),
         HandlerFor(HANDLER_ADVANCE_ENTRY_TABLE_THEN_REMOVE)},
        {HandlerFor(HANDLER_SETUP_SIX_FRAMES), HandlerFor(HANDLER_DRAW_SIX_FRAMES),
         HandlerFor(HANDLER_ADVANCE_SIX_FRAMES)},
        {HandlerFor(HANDLER_SETUP_FIVE_FRAMES), HandlerFor(HANDLER_DRAW_FIVE_FRAMES),
         HandlerFor(HANDLER_ADVANCE_FIVE_FRAMES)},
        {HandlerFor(HANDLER_SETUP_FIRST_PARTS), HandlerFor(HANDLER_DRAW_FIRST_PARTS),
         HandlerFor(HANDLER_ADVANCE_FIRST_PARTS)},
        {HandlerFor(HANDLER_SETUP_THROTTLED_PARTS), HandlerFor(HANDLER_DRAW_THROTTLED_PARTS),
         HandlerFor(HANDLER_ADVANCE_THROTTLED_PARTS)},
        {HandlerFor(HANDLER_SETUP_SCATTERED_PARTS), HandlerFor(HANDLER_DRAW_SCATTERED_PARTS),
         HandlerFor(HANDLER_ADVANCE_SCATTERED_PARTS)},
        {HandlerFor(HANDLER_SETUP_RISE_AND_PULSE), HandlerFor(HANDLER_DRAW_BY_INIT_VALUE),
         HandlerFor(HANDLER_ADVANCE_RISE_AND_PULSE)}};
    mPresent = 1;
    mKind = kind;
    mPos.x = pos->x;
    mPos.y = pos->y;
    mPos.z = pos->z;
    mUnk_7c = unreadValue;
    mDirection = direction;
    mSlotIndex = slotIndex;
    mInitValue = initValue;
    mVelocity.x = 0;
    mVelocity.y = 0;
    mVelocity.z = 0;
    TransientFn noFunc = 0;
    mCurrentFunc = noFunc;
    mDrawFunc = kindFuncs[mKind].mDrawFunc;
    (this->*kindFuncs[mKind].mSetupFunc)();
    SetCurrentFunc(kindFuncs[mKind].mInitialFunc);
    return TRUE;
}

const s32 gScatterPartOffsets[8] = {-0x4000, 0x4000, -0x4000, 0x4000, 0x4000, 0x4000, -0x4000, -0x4000};
inline TransientFn Transient::HandlerFor(s32 use) {
    return use == HANDLER_ADVANCE_FIRST_PARTS ? &Transient::AdvanceFirstParts
           : use == HANDLER_SETUP_KIND_10 ? &Transient::SetupFrameSequence
           : use == HANDLER_SETUP_FIVE_FRAMES ? &Transient::SetupFiveFrames
           : use == HANDLER_SETUP_FOUR_HUNDRED_POINTS ? &Transient::CopySlotValue
           : use == HANDLER_ADVANCE_ONE_THOUSAND_POINTS ? &Transient::AdvanceUntilTimerOrChange
           : use == HANDLER_ADVANCE_RISE_AND_PULSE ? &Transient::AdvanceRiseAndPulse
           : use == HANDLER_DRAW_BY_INIT_VALUE ? &Transient::DrawByInitValue
           : use == HANDLER_SETUP_RISE_AND_PULSE ? &Transient::NopSetupRiseAndPulse
           : use == HANDLER_ADVANCE_SCATTERED_PARTS ? &Transient::AdvanceScatteredParts
           : use == HANDLER_DRAW_SCATTERED_PARTS ? &Transient::DrawScatteredParts
           : use == HANDLER_SETUP_SCATTERED_PARTS ? &Transient::SetupScatteredParts
           : use == HANDLER_ADVANCE_THROTTLED_PARTS ? &Transient::AdvanceThrottledParts
           : use == HANDLER_DRAW_THROTTLED_PARTS ? &Transient::DrawThrottledParts
           : use == HANDLER_SETUP_THROTTLED_PARTS ? &Transient::SetupThrottledParts
           : use == HANDLER_ADVANCE_KIND_11 ? &Transient::AdvanceFrameSequence
           : use == HANDLER_DRAW_FIRST_PARTS ? &Transient::DrawFirstParts
           : use == HANDLER_ADVANCE_ONE_HUNDRED_POINTS ? &Transient::AdvanceUntilTimerOrChange
           : use == HANDLER_ADVANCE_FIVE_FRAMES ? &Transient::AdvanceFramesThenRemove
           : use == HANDLER_SETUP_TEN_POINTS ? &Transient::CopySlotValue
           : use == HANDLER_SETUP_SIX_FRAMES ? &Transient::SetupSixFrames
           : use == HANDLER_ADVANCE_SIX_FRAMES ? &Transient::AdvanceFramesThenRemove
           : use == HANDLER_DRAW_ENTRY_TABLE ? &Transient::DrawEntryTable
           : use == HANDLER_DRAW_FOUR_THOUSAND_POINTS ? &Transient::DrawByKind
           : use == HANDLER_ADVANCE_ENTRY_TABLE_THEN_REMOVE ? &Transient::AdvanceEntryTableThenRemove
           : use == HANDLER_DRAW_TWO_THOUSAND_POINTS ? &Transient::DrawByKind
           : use == HANDLER_SETUP_ENTRY_TABLE ? &Transient::SetupEntryTable
           : use == HANDLER_ADVANCE_FALL_IN_WORLD ? &Transient::AdvanceFallInWorld
           : use == HANDLER_DRAW_FALL_IN_WORLD ? &Transient::DrawFixedFrame
           : use == HANDLER_SETUP_FALL_IN_WORLD ? &Transient::NopHandler
           : use == HANDLER_ADVANCE_FALL_ON_SCREEN ? &Transient::AdvanceFallOnScreen
           : use == HANDLER_DRAW_FALL_ON_SCREEN ? &Transient::DrawFixedFrame
           : use == HANDLER_SETUP_FALL_ON_SCREEN ? &Transient::NopHandler
           : use == HANDLER_ADVANCE_RISE_THEN_TO_COUNT_POSITION ? &Transient::AdvanceRiseThenToCountPosition
           : use == HANDLER_SETUP_TWO_THOUSAND_POINTS ? &Transient::CopySlotValue
           : use == HANDLER_SETUP_RISE_THEN_TO_COUNT_POSITION ? &Transient::NopHandler
           : use == HANDLER_ADVANCE_KIND_14 ? &Transient::AdvanceFrameSequence
           : use == HANDLER_DRAW_KIND_14 ? &Transient::DrawSequenceFrame
           : use == HANDLER_SETUP_KIND_14 ? &Transient::SetupFrameSequence
           : use == HANDLER_ADVANCE_KIND_13 ? &Transient::AdvanceFrameSequence
           : use == HANDLER_DRAW_KIND_13 ? &Transient::DrawSequenceFrame
           : use == HANDLER_SETUP_KIND_13 ? &Transient::SetupFrameSequence
           : use == HANDLER_ADVANCE_KIND_12 ? &Transient::AdvanceFrameSequence
           : use == HANDLER_DRAW_KIND_12 ? &Transient::DrawSequenceFrame
           : use == HANDLER_SETUP_KIND_12 ? &Transient::SetupFrameSequence
           : use == HANDLER_DRAW_TEN_POINTS ? &Transient::DrawByKind
           : use == HANDLER_DRAW_KIND_11 ? &Transient::DrawSequenceFrame
           : use == HANDLER_SETUP_KIND_11 ? &Transient::SetupFrameSequence
           : use == HANDLER_ADVANCE_KIND_10 ? &Transient::AdvanceFrameSequence
           : use == HANDLER_ADVANCE_TEN_POINTS ? &Transient::AdvanceUntilTimerOrChange
           : use == HANDLER_DRAW_RISE_THEN_TO_COUNT_POSITION ? &Transient::DrawFixedFrame
           : use == HANDLER_DRAW_FIVE_FRAMES ? &Transient::DrawFiveFrames
           : use == HANDLER_DRAW_KIND_10 ? &Transient::DrawSequenceFrame
           : use == HANDLER_SETUP_FIRST_PARTS ? &Transient::SetupFirstParts
           : use == HANDLER_ADVANCE_ONE_UP ? &Transient::AdvanceUntilTimerOrChange
           : use == HANDLER_DRAW_ONE_UP ? &Transient::DrawByKind
           : use == HANDLER_SETUP_ONE_UP ? &Transient::CopySlotValue
           : use == HANDLER_ADVANCE_EIGHT_THOUSAND_POINTS ? &Transient::AdvanceUntilTimerOrChange
           : use == HANDLER_DRAW_SIX_FRAMES ? &Transient::DrawSixFrames
           : use == HANDLER_DRAW_EIGHT_THOUSAND_POINTS ? &Transient::DrawByKind
           : use == HANDLER_SETUP_EIGHT_THOUSAND_POINTS ? &Transient::CopySlotValue
           : use == HANDLER_ADVANCE_FOUR_THOUSAND_POINTS ? &Transient::AdvanceUntilTimerOrChange
           : use == HANDLER_DRAW_ONE_HUNDRED_POINTS ? &Transient::DrawByKind
           : use == HANDLER_ADVANCE_TWO_THOUSAND_POINTS ? &Transient::AdvanceUntilTimerOrChange
           : &Transient::CopySlotValue;
}
void Transient::SetCurrentFunc(TransientFn func) {
    if (mCurrentFunc == func) {
        return;
    }
    if (mCurrentFunc != 0) {
        mCurrentFuncStep = -1;
        (this->*mCurrentFunc)();
    }
    mCurrentFunc = func;
    mCurrentFuncStep = 0;
    (this->*mCurrentFunc)();
}

void Transient::ClearPresent() {
    mPresent = 0;
}

void Transient::Draw() {
    if (mDrawFunc != NULL) {
        (this->*mDrawFunc)();
    }
}

void Transient::AdvanceCurrentFunc() {
    if (mCurrentFunc != 0) {
        (this->*mCurrentFunc)();
    }
}

void Transient::UpdatePos() {
    VEC_Add(GetVectorAsVec3(&mPos), &mVelocity, GetVectorAsVec3(&mPos));
}

void Transient::AddOffsetToPos(Vector *offset) {
    VEC_Add(GetVectorAsVec3(&mPos), (Vec3 *) &offset->x, GetVectorAsVec3(&mPos));
}

void Transient::UpdateVelocityY() {
    mVelocity.y = mVelocity.y + mVelocityYPerCall;
    if (mVelocity.y < mVelocityLimit.y) {
        mVelocity.y = mVelocityLimit.y;
    }
}

void Transient::CopySlotValue() {
    mUnk_a0 = GetObjectBySlot(mSlotIndex)->mContainingRectId;
}

void Transient::DrawByKind() {
    AddMainOamEntriesScrolled(gHandleOrKindEntries[mKind], mPos.x, mPos.y, 12, 0, 1, NULL, 0, NULL, 0);
}

void Transient::AdvanceUntilTimerOrChange() {
    SlotPlayer *slotObject = GetObjectBySlot(mSlotIndex);
    if (mUnk_a0 != slotObject->mContainingRectId) {
        RemoveTransientFromPool(mPoolIndex);
        return;
    }
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mCounter = 0x28;
        return;
    }
    if (mCurrentFuncStep == -1) {
        return;
    }
    mVelocity.y = mVelocity.y + 0x100;
    if (mVelocity.y > 0xc00) {
        mVelocity.y = 0xc00;
    }
    UpdatePos();
    s32 limitY = -gViewTop[mSlotIndex];
    if (mKind == 8) {
        limitY = limitY - 0x8000;
    } else {
        limitY = limitY - 0x3000;
    }
    if (mPos.y > limitY) {
        mPos.y = limitY;
    }
    if (mCounter != 0) {
        mCounter = mCounter - 1;
    } else {
        RemoveTransientFromPool(mPoolIndex);
    }
}

void Transient::NopSetupRiseAndPulse() {}

void Transient::DrawByInitValue() {
    PlaneVector scale;
    scale.mX = mScale.x;
    scale.mY = mScale.y;
    AddMainOamEntriesScrolled(gFileTableSlot9Tables8[mInitValue], mPos.x, mPos.y + 0x8000, 0, mDrawParam, 3, &scale, 0,
                              NULL, 0);
}

void Transient::AdvanceRiseAndPulse() {
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mVelocity.y = 0x3000;
        mVelocityLimit.y = -0x4000;
        mVelocityYPerCall = -0x300;
        mScale.x = 0x1000;
        mScale.y = 0x1000;
        mUnk_a0 = 0;
        mUnk_a2 = 0;
        mUnk_a4 = 0;
        mDrawParamCycleIndex = 0;
        mUnk_90 = 5;
        mDrawParam = 0;
        return;
    }
    if (mCurrentFuncStep == -1) {
        return;
    }
    if (mUnk_a0 == 0) {
        UpdateVelocityY();
        UpdatePos();
        if (mVelocity.y <= -0x1800) {
            mCounter = 8;
            mUnk_a0 = 1;
        }
    } else if (mUnk_a0 == 1) {
        if (mCounter != 0) {
            mCounter = mCounter - 1;
        }
        if (mCounter == 0) {
            if (mInitValue == 7) {
                mUnk_a0 = 2;
            } else {
                RemoveTransientFromPool(mPoolIndex);
            }
        }
    }
    if (mInitValue != 7) {
        return;
    }
    if (mUnk_a2 == 0) {
        mScale.x = mScale.x + 0x80;
        if (mScale.x >= 0x1800) {
            mScale.x = 0x1800;
            mUnk_a2 = 1;
        }
    } else {
        mScale.x = mScale.x - 0x80;
        if (mScale.x <= 0x1000) {
            mScale.x = 0x1000;
            mUnk_a2 = 0;
            mUnk_a4 = mUnk_a4 + 1;
            if (mUnk_a4 >= 4) {
                RemoveTransientFromPool(mPoolIndex);
            }
        }
    }
    mScale.y = mScale.x;
    if (mUnk_90 != 0) {
        mUnk_90 = mUnk_90 - 1;
    }
    if (mUnk_90 != 0) {
        return;
    }
    mUnk_90 = 5;
    mDrawParamCycleIndex = mDrawParamCycleIndex + 1;
    if (mDrawParamCycleIndex >= 4) {
        mDrawParamCycleIndex = 0;
    }
    mDrawParam = gDrawParamCycle[mDrawParamCycleIndex];
}

void Transient::SetupFrameSequence() {
    mUnk_a0 = 0;
    mUnk_a2 = 0;
    mUnk_a4 = mKind - 10;
    mDrawParamCycleIndex = 0;
}

void Transient::DrawSequenceFrame() {
    AddMainOamEntriesScrolled(gFileTableSlot9Tables0[mUnk_a2], mPos.x, mPos.y, 0, 0, 0, NULL, 0, NULL, 0);
}

void Transient::AdvanceFrameSequence() {
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mCounter = 0;
    } else if (mCurrentFuncStep != -1) {
        mCounter = mCounter + 1;
        if (mCounter >= gSequenceStepFrameCounts[mUnk_a4]) {
            mCounter = 0;
            mUnk_a0 = mUnk_a0 + 1;
            if (mUnk_a0 >= gSequenceStepCounts[mUnk_a4]) {
                RemoveTransientFromPool(mPoolIndex);
                return;
            }
        }
        mUnk_a2 = gSequenceFrameIndices[(u8) (mUnk_a4 << 3) + mUnk_a0];
    }
}

void Transient::NopHandler() {}

void Transient::DrawFixedFrame() {
    AddMainOamEntriesScrolled(gTransientFixedFrameEntry0, mPos.x, mPos.y, 12, 0, 1, NULL, 0, NULL, 0);
}

void Transient::AdvanceRiseThenToCountPosition() {
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mVelocity.y = 0x2800;
        mCounter = 0x28;
        mUnk_a0 = 0;
    } else if (mCurrentFuncStep != -1) {
        mVelocity.y = mVelocity.y - 0x100;
        if (mVelocity.y < 0) {
            mVelocity.y = 0;
        }
        if (mCounter == 0) {
            SetCurrentFunc(&Transient::AdvanceToCountPosition);
        } else {
            mCounter = mCounter - 1;
            UpdatePos();
            mUnk_a0 = mUnk_a0 + 1;
        }
    }
}

const s32 gFallInWorldVelocityXs[2] = {0x1800, -0x1800};
void Transient::AdvanceToCountPosition() {
    s32 relativeVertical;
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        s32 newCount = GetClaimedCountPositions(mSlotIndex) + 1;
        if (newCount >= 8) {
            newCount = 8;
        }
        SetClaimedCountPositions(mSlotIndex, newCount);
    } else if (mCurrentFuncStep != -1) {
        s32 count = GetClaimedCountPositions(mSlotIndex);
        Vector relativePosition;
        Vector destination;
        s32 currentSlot = gCurrentSlot;
        s32 viewLeft = GetViewLeftForSlot(currentSlot);
        s32 viewVerticalOffset = gViewTop[currentSlot];
        s32 viewTop = -viewVerticalOffset;
        destination.x = gCountPositionXs[count - 1];
        destination.y = 0x20000;
        destination.z = 0;
        relativeVertical = viewTop - mPos.y;
        relativePosition.x = mPos.x - viewLeft;
        relativePosition.y = relativeVertical;
        relativePosition.z = 0;
        if (ApproachTargetVectorByDistance(&relativePosition, &destination, 0x8000) == 1) {
            if (GetReachedCountPositions(mSlotIndex) < count) {
                SetReachedCountPositions(mSlotIndex, count);
            }
            StartSoundId(SE_SYS_ONE_UP, &mPos);
            RemoveTransientFromPool(mPoolIndex);
            return;
        }
        mPos.x = relativePosition.x + viewLeft;
        mPos.y = viewTop - relativePosition.y;
        mUnk_a0 = mUnk_a0 + 1;
    }
}

void Transient::AdvanceFallOnScreen() {
    s32 currentSlot = gCurrentSlot;
    s32 viewTop;
    s32 viewLeft = gViewLeft[currentSlot];
    viewTop = -gViewTop[currentSlot];
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mUnk_a0 = 0;
        mVelocity.x = 0x1800;
        mVelocity.y = 0;
        mVelocity.z = 0;
        mVelocityLimit.x = 0x4000;
        mVelocityLimit.y = -0x8000;
        mVelocityLimit.z = 0;
        mVelocityYPerCall = 0x300;
        mScreenPosX = mPos.x;
        mScreenPosY = mPos.y;
        mPos.x = viewLeft + mScreenPosX;
        mPos.y = viewTop - mScreenPosY;
    } else if (mCurrentFuncStep != -1) {
        UpdateVelocityY();
        mScreenPosX = mScreenPosX + mVelocity.x;
        mScreenPosY = mScreenPosY + mVelocity.y;
        mUnk_a0 = mUnk_a0 + 1;
        mPos.x = viewLeft + mScreenPosX;
        mPos.y = viewTop - mScreenPosY;
        if (mScreenPosY >= 0xe0000) {
            RemoveTransientFromPool(mPoolIndex);
        }
    }
}

void Transient::AdvanceFallInWorld() {
    s32 unusedHorizontal;
    s32 unusedVertical;
    if (mCurrentFuncStep == 0) {
        SlotPlayer *nearestObject = gNearestFinder(mPos.x >> 12, mPos.y >> 12, &unusedHorizontal, &unusedVertical);
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mUnk_a0 = 0;
        mVelocity.x = gFallInWorldVelocityXs[nearestObject->mFacing ^ 1];
        mVelocity.y = 0;
        mVelocity.z = 0;
        mVelocityLimit.x = 0x4000;
        mVelocityLimit.y = -0x8000;
        mVelocityLimit.z = 0;
        mVelocityYPerCall = -0x300;
    } else if (mCurrentFuncStep != -1) {
        UpdateVelocityY();
        UpdatePos();
        mUnk_a0 = mUnk_a0 + 1;
        s32 viewVerticalOffset = gViewTop[gCurrentSlot];
        if (-(viewVerticalOffset + mPos.y) >= 0xe0000) {
            RemoveTransientFromPool(mPoolIndex);
        }
    }
}

void Transient::SetupEntryTable() {
    mEntryTable.SetupEntryTable(gProjectileTransientEntryTables, 1, 2, 0x1000, 0);
}

void Transient::DrawEntryTable() {
    RotationCenter zeroRecord;
    PlaneVector scale;
    zeroRecord.mCenterX = 0;
    zeroRecord.mCenterY = 0;
    scale.mX = 0x1000;
    scale.mY = 0x1000;
    mEntryTable.AddCurrentRowMainOamEntries(mPos.x, mPos.y + 0x4000, mInitValue, 0, 3, &scale, 0, &zeroRecord, 0);
}

void Transient::AdvanceEntryTableThenRemove() {
    if (mEntryTable.AdvanceEntryTable() != 0) {
        RemoveTransientFromPool(mPoolIndex);
    }
}

void Transient::SetupSixFrames() {
    mUnk_a0 = 0;
    mUnk_a2 = 5;
    mCounter = 2;
}

void Transient::DrawSixFrames() {
    AddMainOamEntriesScrolled(gFileTableSlot9Tables2[mUnk_a0], mPos.x, mPos.y, 4, 0, 0, NULL, 0, NULL, 0);
}

void Transient::AdvanceFramesThenRemove() {
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mUnk_a0 = 0;
        mCounter = 2;
    } else if (mCurrentFuncStep != -1) {
        if (DecrementByteUnlessZero(&mCounter) == 0) {
            mUnk_a0 = mUnk_a0 + 1;
            if (mUnk_a0 <= mUnk_a2) {
                mCounter = 2;
            } else {
                mUnk_a0 = mUnk_a2;
                RemoveTransientFromPool(mPoolIndex);
            }
        }
    }
}

void Transient::SetupFiveFrames() {
    mUnk_a0 = 0;
    mUnk_a2 = 4;
    mCounter = 2;
}

void Transient::DrawFiveFrames() {
    AddMainOamEntriesScrolled(gFileTableSlot9Tables3[mUnk_a0], mPos.x, mPos.y, 4, 0, 0, NULL, 0, NULL, 0);
}

void Transient::SetupFirstParts() {
    u32 random = AdvanceRandomAndSetCaller() & 0x7fff;
    const s32 *yRow;
    u32 rowIndex;
    rowIndex = random * 3 >> 15;
    yRow = gFirstPartVelocityYRows[rowIndex];
    Vector partPos(mPos);
    partPos.x = partPos.x - 0xc000;
    s32 i = 0;
    for (; i < 4; i++) {
        s32 velocityX;
        s32 velocityY;
        mFirstParts[i].mPos.x = partPos.x;
        mFirstParts[i].mPos.y = partPos.y;
        mFirstParts[i].mPos.z = partPos.z;
        partPos.x = partPos.x + 0x6c00;
        if (mDirection == 1) {
            rowIndex = random * 3 >> 15;
            yRow = gFirstPartVelocityYRows[rowIndex];
            velocityX = -gFirstPartVelocityXs[3 - i];
            velocityY = yRow[3 - i];
        } else {
            rowIndex = random * 3 >> 15;
            yRow = yRow;
            yRow = gFirstPartVelocityYRows[rowIndex];
            velocityX = gFirstPartVelocityXs[i];
            velocityY = yRow[i];
        }
        mFirstParts[i].mVelocity.x = velocityX;
        mFirstParts[i].mVelocity.y = velocityY;
        mFirstParts[i].mVelocity.z = 0;
        mFirstParts[i].mDrawBits = (AdvanceRandomAndSetCaller() & 0x7fff) * 3 >> 15;
        mFirstParts[i].mDrawFrameIndex = (AdvanceRandomAndSetCaller() & 0x7fff) * 3 >> 15 & 1;
    }

    mVelocityLimit.x = 0;
    mVelocityLimit.y = -0x7fff;
    mVelocityLimit.z = 0;
    mUnk_a0 = 0;
    mVelocityYPerCall = -0x400;
    mCounter = 0x3c;
}

void Transient::DrawFirstParts() {
    u8 drawParams[3] = {0, 2, 0xff};
    u8 drawParam = drawParams[mInitValue & 3];
    PlaneVector scale;
    if ((mInitValue & 0x100) != 0) {
        scale.mX = 0x800;
        scale.mY = 0x800;
    } else {
        scale.mX = 0x1000;
        scale.mY = 0x1000;
    }
    s32 i = 0;
    for (; i < 4; i++) {
        AddMainOamEntriesScrolled(gFirstPartsFrameEntries[mFirstParts[i].mDrawFrameIndex], mFirstParts[i].mPos.x,
                                  mFirstParts[i].mPos.y, 0, drawParam, 1, &scale, 0, NULL, 0);
    }
}

extern "C" const s32 gThrottledPartRowsPlainFirst[40] = {
    -0x4000, 0,      0x2800, 0x800,  -0x2800, 0x800,  -0x1000, 0x2800, -0x1000, 0x1000,
    0x4000,  0,      0x3000, 0x1800, -0x3000, 0x1800, 0x1000,  0x2800, 0x1000,  0x1000,
    -0x4000, 0x6c00, 0x3000, 0x1800, -0x3000, 0x1800, -0x1800, 0x3000, -0x1800, 0x1800,
    0x4000,  0x6c00, 0x2800, 0x800,  -0x2800, 0x800,  0x1800,  0x3000, 0x1800,  0x1800};
const s32 *gThrottledPartTables[4] = {gThrottledPartRowsPlainFirst, gThrottledPartRowsPlainSecond,
                                      gThrottledPartRowsGiantFirst, gThrottledPartRowsGiantSecond};
const u8 gSequenceFrameIndices[40] = {0,    1,    2,    3,    4,    0xff, 0xff, 0xff, 5,    6,    7,    8,   0xff, 0xff,
                                      0xff, 0xff, 9,    10,   0xb,  0xff, 0xff, 0xff, 0xff, 0xff, 0xc,  0xd, 0xe,  0xf,
                                      0xff, 0xff, 0xff, 0xff, 0x10, 0x11, 0x12, 0xff, 0xff, 0xff, 0xff, 0xff};
const u16 gDrawParamCycle[4] = {0, 1, 0xe, 1};
const s32 gFirstPartVelocityXs[4] = {0x2000, 0x2400, 0x2c00, 0x3000};
const s32 gFirstPartVelocityYRows[4][4] = {{0x2d00, 0x3f00, 0x3c00, 0x3e00},
                                           {0x3c00, 0x3800, 0x3b00, 0x2900},
                                           {0x3f00, 0x4500, 0x3c00, 0x3600},
                                           {0x4200, 0x3900, 0x3e00, 0x3800}};
const u8 gSequenceStepFrameCounts[8] = {3, 3, 6, 3, 6, 0, 0, 0};
const s32 gThrottledPartRowsPlainSecond[40] = {0,       0,      0x2800,  0x800,  -0x2800, 0x800,  -0x1000, 0x2800,
                                               -0x1000, 0x1000, -0x4000, 0x3600, 0x3000,  0x1800, -0x3000, 0x1800,
                                               0x1000,  0x2800, 0x1000,  0x1000, 0x4000,  0x3c00, 0x3000,  0x1800,
                                               -0x3000, 0x1800, -0x1800, 0x3000, -0x1800, 0x1800, 0,       0x6c00,
                                               0x2800,  0x800,  -0x2800, 0x800,  0x1800,  0x3000, 0x1800,  0x1800};
const u8 gSequenceStepCounts[8] = {5, 4, 3, 4, 3, 0, 0, 0};
void Transient::AdvanceFirstParts() {
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != -1) {
        mCounter = mCounter - 1;
        if (mCounter == 0) {
            RemoveTransientFromPool(mPoolIndex);
        }
        mUnk_a0 = mUnk_a0 + 1;
        mUnk_a0 = mUnk_a0 & 7;
        s32 i = 0;
        for (; i < 4; i++) {
            mPos.x = mFirstParts[i].mPos.x;
            mPos.y = mFirstParts[i].mPos.y;
            mPos.z = mFirstParts[i].mPos.z;
            mVelocity.x = mFirstParts[i].mVelocity.x;
            mVelocity.y = mFirstParts[i].mVelocity.y;
            mVelocity.z = mFirstParts[i].mVelocity.z;
            UpdateVelocityY();
            UpdatePos();
            mFirstParts[i].mVelocity.x = mVelocity.x;
            mFirstParts[i].mVelocity.y = mVelocity.y;
            mFirstParts[i].mVelocity.z = mVelocity.z;
            mFirstParts[i].mPos.x = mPos.x;
            mFirstParts[i].mPos.y = mPos.y;
            mFirstParts[i].mPos.z = mPos.z;
            if (mUnk_a0 == 0) {
                mFirstParts[i].mDrawFrameIndex = mFirstParts[i].mDrawFrameIndex ^ 1;
            }
        }
    }
}

void Transient::SetupThrottledParts() {
    s8 rowIndex = 0;
    mVelocityYPerCall = -0x300;
    mVelocityLimit.x = 0;
    mVelocityLimit.y = -0x4000;
    mVelocityLimit.z = 0;
    s8 slot = mSlotIndex & 3;
    if (gThrottledPartsLive >= 16) {
        mCounter = 0x40;
        mUnk_90 = 2;
    } else if (gThrottledPartsLive >= 12) {
        mCounter = 0x60;
        mUnk_90 = 3;
    } else {
        mCounter = 0x80;
        mUnk_90 = 4;
    }
    if (slot != 3) {
        if (IsSlotPlayerGiant(GetObjectBySlot(slot)) != 0) {
            rowIndex = 2;
        }
    }
    if ((((AdvanceRandomAndSetCaller() & 0x7fff) << 15) >> 15 & 1) != 0) {
        rowIndex = rowIndex + 1;
    }
    const s32 *row = gThrottledPartTables[rowIndex];
    u32 variant = mInitValue & 3;
    s32 i;
    TransientPart *part = mSecondParts;
    for (i = 0; i < mUnk_90; i++) {
        mPos.z = 0;
        part->mPos.x = mPos.x;
        part->mPos.y = mPos.y;
        part->mPos.z = mPos.z;
        part->mPos.x = part->mPos.x + row[0];
        part->mPos.y = part->mPos.y + row[1];
        if (variant == 0) {
            part->mVelocity.x = row[2];
            part->mVelocity.y = row[3];
        } else if (variant == 1) {
            part->mVelocity.x = row[4];
            part->mVelocity.y = row[5];
        } else if (variant == 2) {
            part->mVelocity.x = row[6];
            part->mVelocity.y = row[7];
        } else if (variant == 3) {
            part->mVelocity.x = row[8];
            part->mVelocity.y = row[9];
        }
        if ((((AdvanceRandomAndSetCaller() & 0x7fff) << 15) >> 15 & 1) != 0) {
            part->mVelocity.x = part->mVelocity.x + ((((AdvanceRandomAndSetCaller() & 0x7fff) << 15) >> 15) & 0x7ff);
        } else {
            part->mVelocity.x = part->mVelocity.x - ((((AdvanceRandomAndSetCaller() & 0x7fff) << 15) >> 15) & 0x7ff);
        }
        u32 randomBits = (AdvanceRandomAndSetCaller() & 0x7fff) << 15;
        part->mVelocity.y = part->mVelocity.y + ((randomBits >> 15) & 0xfff);
        part->mDrawFrameIndex = (i & 1) << 1;
        part++;
        row += 10;
    }
}

void Transient::DrawThrottledParts() {
    u8 variant = mInitValue >> 8 & 0xf;
    s32 i;
    if (variant >= 8) {
        variant = 0;
    }
    Vector partPos;
    Rotation rotation(mRotation);
    TransientPart *part = mSecondParts;
    for (i = 0; i < mUnk_90; i++) {
        partPos = part->mPos;
        CallWrapPositionFunc(&partPos, &rotation, 1);
        AddMainOamEntriesScrolled(gFileTableSlot9Tables6[(u8) (variant << 2) + part->mDrawFrameIndex], partPos.x,
                                  partPos.y, 0, 0, 1, NULL, 0, NULL, 0);
        part++;
    }
}

void Transient::AdvanceThrottledParts() {
    s32 i;
    TransientPart *part;
    if (mCurrentFuncStep == 0) {
        mUnk_a2 = 0;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != -1) {
        mCounter = mCounter - 1;
        if (mCounter == 0) {
            RemoveTransientFromPool(mPoolIndex);
            return;
        }
        mUnk_a2 = mUnk_a2 + 1;
        mUnk_a2 = mUnk_a2 & 7;
        part = mSecondParts;
        for (i = 0; i < mUnk_90; i++) {
            mPos.x = part->mPos.x;
            mPos.y = part->mPos.y;
            mPos.z = part->mPos.z;
            mVelocity.x = part->mVelocity.x;
            mVelocity.y = part->mVelocity.y;
            mVelocity.z = part->mVelocity.z;
            UpdateVelocityY();
            Vector scaledVelocity(mVelocity);
            if ((mInitValue & 0x10) != 0) {
                scaledVelocity.x = scaledVelocity.x >> 8;
                scaledVelocity.y = scaledVelocity.y >> 8;
                scaledVelocity.z = scaledVelocity.z >> 8;
            }
            {
                Vector offset(scaledVelocity.x, scaledVelocity.y, scaledVelocity.z);
                AddOffsetToPos(&offset);
            }
            part->mVelocity.x = mVelocity.x;
            part->mVelocity.y = mVelocity.y;
            part->mVelocity.z = mVelocity.z;
            part->mPos.x = mPos.x;
            part->mPos.y = mPos.y;
            part->mPos.z = mPos.z;
            if (mUnk_a2 == 0) {
                part->mDrawFrameIndex = part->mDrawFrameIndex + 1;
                part->mDrawFrameIndex = part->mDrawFrameIndex & TRANSIENT_PART_DRAW_FRAME_INDEX_MASK;
            }
            part++;
        }
    }
}

void AddLiveThrottledParts(void) {
    gThrottledPartsLive = gThrottledPartsLive + 1;
}

void RemoveLiveThrottledParts(void) {
    gThrottledPartsLive = gThrottledPartsLive - 1;
    if (gThrottledPartsLive < 0) {
        gThrottledPartsLive = 0;
    }
}

void Transient::SetupScatteredParts() {
    s32 i = 0;
    u8 variant = mInitValue & 1;
    mVelocityYPerCall = -0x300;
    mVelocityLimit.x = i;
    mVelocityLimit.y = -0x4000;
    mVelocityLimit.z = i;
    TransientPart *part = mSecondParts;
    for (; i < 4; i++) {
        part->mPos.x = mPos.x;
        part->mPos.y = mPos.y;
        part->mPos.z = mPos.z;
        part->mPos.x = part->mPos.x + (gScatterPartOffsets[i] << variant);
        part->mPos.y = part->mPos.y + (gScatterPartOffsets[i + 4] << variant);
        if (variant != 0) {
            u32 extraPixelsHorizontal = ((AdvanceRandomAndSetCaller() & 0x7fff) * 5) >> 15;
            part->mPos.x = part->mPos.x + (extraPixelsHorizontal << 12);
            u32 extraPixelsVertical = ((AdvanceRandomAndSetCaller() & 0x7fff) * 5) >> 15;
            part->mPos.y = part->mPos.y + (extraPixelsVertical << 12);
        }
        part->mVelocity.x = gScatterPartVelocityXs[i];
        if ((((AdvanceRandomAndSetCaller() & 0x7fff) << 1) >> 15) != 0) {
            u32 addedMultiple = ((AdvanceRandomAndSetCaller() & 0x7fff) * 5) >> 15;
            part->mVelocity.x = part->mVelocity.x + addedMultiple * 0x300;
        } else {
            u32 subtractedMultiple = ((AdvanceRandomAndSetCaller() & 0x7fff) * 5) >> 15;
            part->mVelocity.x = part->mVelocity.x - subtractedMultiple * 0x300;
        }
        part->mVelocity.y = ((((AdvanceRandomAndSetCaller() & 0x7fff) * 5) >> 15) << 10) + 0x1000;
        part->mDrawFrameIndex = ((AdvanceRandomAndSetCaller() & 0x7fff) << 2) >> 15;
        part->mDrawBits = i & 1;
        part++;
    }
}

void Transient::DrawScatteredParts() {
    Vector partPos;
    s32 i = 0;
    TransientPart *part = mSecondParts;
    Rotation rotation = mRotation;
    u8 variant = mInitValue & 1;
    for (; i < 4; i++) {
        partPos.x = part->mPos.x;
        partPos.y = part->mPos.y;
        partPos.z = part->mPos.z;
        CallWrapPositionFunc(&partPos, &rotation, 1);
        AddMainOamEntriesScrolled(gScatteredPartEntryTables[variant ^ 1][0][part->mDrawFrameIndex][0], partPos.x,
                                  partPos.y, part->mDrawBits, 0, 0, NULL, 0, NULL, 0);
        part++;
    }
}

void Transient::AdvanceScatteredParts() {
    s32 i;
    TransientPart *part = mSecondParts;
    if (mCurrentFuncStep == 0) {
        mCounter = 0x80;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != -1) {
        mCounter = mCounter - 1;
        if (mCounter == 0) {
            RemoveTransientFromPool(mPoolIndex);
            return;
        }
        for (i = 0; i < 4; i++) {
            mPos.x = part->mPos.x;
            mPos.y = part->mPos.y;
            mPos.z = part->mPos.z;
            mVelocity.x = part->mVelocity.x;
            mVelocity.y = part->mVelocity.y;
            mVelocity.z = part->mVelocity.z;
            UpdateVelocityY();
            UpdatePos();
            part->mVelocity.x = mVelocity.x;
            part->mVelocity.y = mVelocity.y;
            part->mVelocity.z = mVelocity.z;
            part->mPos.x = mPos.x;
            part->mPos.y = mPos.y;
            part->mPos.z = mPos.z;
            if ((mCounter & 3) == 0) {
                part->mDrawFrameIndex = part->mDrawFrameIndex + 1;
                if (part->mDrawFrameIndex == TRANSIENT_PART_DRAW_FRAME_COUNT) {
                    part->mDrawFrameIndex = 0;
                }
            }
            part++;
        }
    }
}
