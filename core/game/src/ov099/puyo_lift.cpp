#include "ov099/puyo_lift.h"
#include "fixed12.h"
#include "ov011/slot_player_state.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/display_and_geometry_init.h"
#include "main/file_slot_loading.h"
#include "main/sub_oam_entries.h"
#include "geometry_flush_and_node_opcodes.h"
#include "autoload_2/approach_target_values.h"
#include "types.h"
#include "background_pointer_getters.h"
#include "registers.h"
#include "ov099/flag_ramp.h"
#include "ov000/reactive_object.h"
#include "ov000/tile_contact_find.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/model_render.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "main/file_slot.h"
#include "main/text_reader_and_canvas.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "autoload_3/transition_view_and_toon_state.h"
#include "heap_block_free_and_resize.h"
#include "fixed_vector_math_3.h"
#include "main/geometry_write.h"
#include "timing.h"

Process *CreatePuyoLift() {
    return new PuyoLift();
}

s32 PuyoLift::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x40, gProcessHeap) == 0) {
        return 0;
    }
    if (mTextureHolder.TryReadImageParam(&mTexImageParam, 0) == 0) {
        return 0;
    }
    mTexImageParam = mTexImageParam | 0x30000;
    if (mTextureHolder.TryReadPaletteBase(&mTexPlttBase, 0) == 0) {
        return 0;
    }
    PuyoLiftCreationView creationValue;
    creationValue.mWord = mCreationParam;
    SetState(creationValue.mFields.mStateBits);
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mBounds.InitWithBounds(this, -0x30000, 0x40000, 0x30000, 0, NULL, NULL, NULL, 0, 0, &mScale);
    mBounds.AddToList();
    mHoldTimer = 4;
    mPendingReactions = 1;
    return 1;
}

BOOL PuyoLift::TryCreateModelsOrLocateTexture() {
    return mTextureHolder.LocateTexture(FindSlotFileData(FILE_ENEMY_PUYO_LIFT_NSBTX)) != 0;
}

s32 PuyoLift::Release() {
    mBounds.RemoveFromList();
    return 1;
}

void PuyoLift::NotifyEndRequested() {}

s32 PuyoLift::DrawObject() {
    NNS_G3dGeFlushBuffer();
    reg_G3_MTX_PUSH = 0;
    G3_LoadMtx43(&gViewMatrix);
    s32 i;
    s32 posX = mPos.x;
    s32 posZ = mPos.z;
    s32 posY = mPos.y;
    reg_G3_MTX_TRANS = posX - 0x30000;
    reg_G3_MTX_TRANS = posY;
    reg_G3_MTX_TRANS = posZ;
    reg_G3_MTX_SCALE = 0x100000;
    reg_G3_MTX_SCALE = 0x100000;
    reg_G3_MTX_SCALE = 0x100000;
    reg_G3_DIF_AMB = 0xc318;
    reg_G3_SPE_EMI = 0;
    reg_G3_TEXIMAGE_PARAM = mTexImageParam;
    reg_G3_TEXPLTT_BASE = mTexPlttBase;
    reg_G3_POLYGON_ATTR = 0x1f00c0;
    reg_G3_BEGIN_VTXS = 3;
    s64 edgeOffsetScale = MUL_FIXED12_ROUNDED(0x1000 - mScale.y, 0x20000);
    s32 tablePos;
    s32 tCoordPos;
    for (i = 0, tablePos = 0, tCoordPos = 0; i < 9; i++) {
        WriteTexCoordFromWide(0, tCoordPos << 8 >> 16);
        s32 tableValue = FX_SinCosTable_[(u16) tablePos >> 4 << 1];
        s32 edgeOffset = MUL_FIXED12_ROUNDED(edgeOffsetScale, tableValue);
        WriteVertexXYZFromWideX(-edgeOffset << 8 >> 16, mSegmentHeight * i, 0);
        WriteTexCoordFromWide(0x600, tCoordPos << 8 >> 16);
        WriteVertexXYZFromWideX(edgeOffset + 0x60000 << 8 >> 16, mSegmentHeight * i, 0);
        tablePos += 0x1000;
        tCoordPos = (s32) (tCoordPos - 0x8000);
    }
    reg_G3_END_VTXS = 0;
    reg_G3_MTX_POP = 1;
    return 1;
}

BOOL PuyoLift::AdvanceNormalState() {
    if (RequestEndIfOutOfBounds(0) == 0) {
        AdvanceState();
        mBounds.InitWithBounds(this, -0x30000, 0x40000, 0x30000, 0, NULL, NULL, NULL, 0, 0, &mScale);
        mSegmentHeight = MUL_FIXED12_ROUNDED(mScale.y, 0x40000) >> 8;
        mSegmentHeight = FX_Div(mSegmentHeight, 0x8000);
    }
    return TRUE;
}

void PuyoLift::AdvanceSquashWhileContactState() {
    s32 target;
    s32 fraction;
    if (mBounds.mAttachedContacts[0] != NULL) {
        target = 0x800;
        fraction = 0x100;
    } else {
        target = 0x1000;
        fraction = 0x400;
    }
    if (mHoldTimer != 0) {
        mHoldTimer = mHoldTimer - 1;
        return;
    }
    if (ApproachTargetValueByFraction(&mScale.y, target, fraction, 0x800, 0x10) == 0) {
        mHoldTimer = 4;
    }
}

void PuyoLift::AdvanceLaunchPulseState() {
    s32 target;
    s32 fraction;
    if (mFacing != FACING_RIGHT) {
        target = 0x1400;
        fraction = 0x400;
        if (mScale.y >= 0x1000) {
            TileContact *contact = mBounds.mAttachedContacts[0];
            while (contact != NULL) {
                ColliderObject *owner = contact->mOwner;
                u8 group = owner->mGroup;
                BOOL isGroupOne = group == 1;
                if (isGroupOne != 0) {
                    SlotPlayer *player = (SlotPlayer *) owner;
                    player->TryJumpWithSpeedAndFlagFastRise(0x4000, 0x18, 1, 1, 0);
                } else {
                    BOOL isGroupTwo = group == 2;
                    if (isGroupTwo != 0) {
                        owner->mVelocity.y = 0x4000;
                    }
                }
                contact = contact->mNextAttached[0];
            }
        }
    } else {
        target = 0x800;
        fraction = 0x100;
    }
    if (mHoldTimer != 0) {
        mHoldTimer = mHoldTimer - 1;
        return;
    }
    if (ApproachTargetValueByFraction(&mScale.y, target, fraction, 0x800, 0x10) != 0) {
        return;
    }
    if (mFacing != FACING_RIGHT) {
        mHoldTimer = 10;
    } else {
        mHoldTimer = FRAMES_PER_SECOND / 2;
    }
    mFacing = mFacing ^ 1;
}

void PuyoLift::SetState(s32 stateNumber) {
    static PuyoLiftStateFn stateFuncs[2] = {&PuyoLift::AdvanceLaunchPulseState,
                                            &PuyoLift::AdvanceSquashWhileContactState};
    mStateNumber = stateNumber;
    mStateFunc = stateFuncs[stateNumber];
}

void PuyoLift::AdvanceState() {
    (this->*mStateFunc)();
}

BOOL LoadPuyoLiftFiles() {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_PUYO_LIFT_NSBTX, 0);
    return TRUE;
}

ProcessKindRecord gPuyoLiftRecord = {{CreatePuyoLift, 0xe9, 0xc4}, LoadPuyoLiftFiles};
