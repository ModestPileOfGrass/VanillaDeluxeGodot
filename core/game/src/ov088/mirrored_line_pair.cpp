#include "ov088/mirrored_line_pair.h"
#include "registers.h"
#include "ov000/reactive_object.h"
#include "ov000/collider.h"
#include "types.h"
#include "ov000/tile_contact_find.h"
#include "ov010/rotating_platform.h"
#include "ov010/three_part_quad.h"
#include "ov010/tile_follower_platform_scale.h"
#include "ov010/rotated_strip.h"
#include "ov010/coin.h"
#include "autoload_2/process_create_delete.h"
#include "main/sub_screen_animation.h"
#include "main/file_slot.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/display_and_geometry_init.h"
#include "main/file_slot_loading.h"
#include "main/line_attachment.h"
#include "main/plane_vector.h"
#include "geometry_flush_and_node_opcodes.h"
#include "background_pointer_getters.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "ov088/common.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "main/sound_requests.h"
#include "ov010/tiled_part_quad_bar.h"
#include "main/remembered_game_state.h"
#include "main/smoothed_value.h"
#include "ov012/s_flag.h"
#include "ov012/tile_follower_platform.h"
#include "ov012/yajirusi.h"
#include "ov000/tile_map_view_ov000.h"
#include "main/view_bounds_checks.h"
#include "autoload_3/transition_view_and_toon_state.h"
#include "heap_block_free_and_resize.h"

// Not read. The data order of this file needs this object here; what it held is not known.
static const s16 sUnreadPair[2] = {1, 2};
AngleLineRecord gMirroredLinePairLineRecords[2] = {{-0x10000, 0, 0, 0x10000, 0, 0, 0},
                                                   {0x10000, 0, 0, 0, -0x10000, 0, 0}};
ProcessKindRecord gMirroredLinePairRecord = {{CreateMirroredLinePair, 0xe6, 0xc1}, LoadMirroredLinePairFiles};
MirroredLinePairFn gMirroredLinePairStateEnterFuncs[6] = {
    &MirroredLinePair::EnterHoldAfterAddSpeedState,  &MirroredLinePair::NopStateHandler,
    &MirroredLinePair::EnterSpeedCyclesState,        &MirroredLinePair::EnterHoldAfterSubtractSpeedState,
    &MirroredLinePair::NopEnterAngleTowardZeroState, &MirroredLinePair::EnterAddSpeedToAngleState,
};

MirroredLinePairFn gMirroredLinePairStateAdvanceFuncs[6] = {
    &MirroredLinePair::AdvanceHoldAfterAddSpeed,      &MirroredLinePair::AdvanceAngleTowardLimit,
    &MirroredLinePair::AdvanceSubtractSpeedFromAngle, &MirroredLinePair::AdvanceHoldAfterSubtractSpeed,
    &MirroredLinePair::AdvanceAngleTowardZero,        &MirroredLinePair::AdvanceAddSpeedToAngle,
};

Process *CreateMirroredLinePair(void) {
    return new MirroredLinePair();
}

s32 MirroredLinePair::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x40, gProcessHeap) == 0) {
        return FALSE;
    }
    CreationParamView creationValue;
    creationValue.mWord = mCreationParam;
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mAngleLimit = creationValue.mFields.mUnk_10 << 11;
    if (mAngleLimit == 0) {
        mAngleLimit = 0x3000;
    }
    mRotation.mAngleZ = mAngleLimit;
    mAnglePerCall = creationValue.mFields.mUnk_0c << 6;
    if (mAnglePerCall != 0) {
        mAnglePerCall = 0x40;
    }
    mIsFlagInverted = creationValue.mFields.mUnk_00;
    SetState(LINE_PAIR_HOLD_AFTER_SUBTRACT_SPEED);
    mThreePartQuads[0].SetupWithFlipBits(0);
    mThreePartQuads[1].SetupWithFlipBits(1);
    Vector lineScale(creationValue.mFields.mUnk_1c << 12, 0x1000, 0x1000);
    if (lineScale.x == 0) {
        lineScale.x = 0x1000;
    }
    for (s32 i = 0; i < 2; i++) {
        if (i != 0) {
            gMirroredLinePairLineRecords[i].mAngle = -mRotation.mAngleZ;
        } else {
            gMirroredLinePairLineRecords[i].mAngle = mRotation.mAngleZ;
        }
        mLines[i].SetupFromRecord(this, &gMirroredLinePairLineRecords[i], &lineScale);
        mLines[i].mLineKind = 1;
        mLines[i].AddToList();
    }
    mQuadLength = ((((s64) lineScale.x << 16) + 0x800) >> 12);
    mQuadXOffsets[0] = -mQuadLength;
    mQuadXOffsets[1] = mQuadLength;
    mPendingReactions = 1;
    return TRUE;
}

BOOL MirroredLinePair::TryCreateModelsOrLocateTexture() {
    for (s32 i = 0; i < 2; i++) {
        if (mThreePartQuads[i].TryLocateTextureById(0x4ee) == FALSE) {
            return FALSE;
        }
    }
    return TRUE;
}

s32 MirroredLinePair::Release() {
    return TRUE;
}

void MirroredLinePair::NotifyEndRequested() {}

s32 MirroredLinePair::DrawObject() {
    Vector drawPos = mPos;
    Rotation rotation = mRotation;
    CallWrapPositionFunc(&drawPos, &rotation, 1);
    Vector quadPos;
    Vector origin(0, 0, 0);
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&gViewMatrix);
    for (s32 i = 0; i < 2; i++) {
        quadPos = drawPos;
        quadPos.x = quadPos.x + mQuadXOffsets[i];
        reg_G3_MTX_PUSH = 0;
        mThreePartQuads[i].DrawQuadsOfLength(&quadPos, &origin, mQuadLength, rotation.mAngleZ);
        reg_G3_MTX_POP = 1;
    }
    return TRUE;
}

BOOL MirroredLinePair::AdvanceNormalState() {
    AdvanceState();
    mLines[0].RefreshPointsFromOwner();
    mLines[1].RefreshPointsFromOwner();
    RequestEndIfOutOfBounds(0);
    return TRUE;
}

void MirroredLinePair::EnterHoldAfterAddSpeedState() {
    CreationParamView creationValue;
    creationValue.mWord = mCreationParam;
    mTimer = creationValue.mFields.mUnk_18 * 30;
}

void MirroredLinePair::AdvanceHoldAfterAddSpeed() {
    if (AdvanceTimerOrFlagCondition(1) != FALSE) {
        return;
    }
    SetState(LINE_PAIR_ANGLE_TOWARD_LIMIT);
}

void MirroredLinePair::NopStateHandler() {}

void MirroredLinePair::AdvanceAngleTowardLimit() {
    mRotation.mAngleZ = mRotation.mAngleZ + mAnglePerCall;
    if (mRotation.mAngleZ >= mAngleLimit) {
        SetState(LINE_PAIR_SUBTRACT_SPEED_FROM_ANGLE);
    }
    MarkAttachedAndSetLineAngles();
}

void MirroredLinePair::EnterSpeedCyclesState() {
    mSpeedAmplitude = 0x100;
    mAngleSpeed = mSpeedAmplitude;
    mSpeedReductionPerCall = 0x20;
    mCyclesRemaining = 3;
}

void MirroredLinePair::AdvanceSubtractSpeedFromAngle() {
    mRotation.mAngleZ = mRotation.mAngleZ - mAngleSpeed;
    mAngleSpeed = mAngleSpeed - mSpeedReductionPerCall;
    if (mAngleSpeed < -mSpeedAmplitude) {
        mSpeedAmplitude /= 2;
        mAngleSpeed = mSpeedAmplitude;
        mCyclesRemaining = mCyclesRemaining - 1;
        if (mCyclesRemaining == 0) {
            SetState(LINE_PAIR_HOLD_AFTER_SUBTRACT_SPEED);
        }
    }
    MarkAttachedAndSetLineAngles();
}

void MirroredLinePair::EnterHoldAfterSubtractSpeedState() {
    CreationParamView creationValue;
    creationValue.mWord = mCreationParam;
    mTimer = creationValue.mFields.mUnk_14 * 30;
}

void MirroredLinePair::AdvanceHoldAfterSubtractSpeed() {
    if (AdvanceTimerOrFlagCondition(0) != FALSE) {
        SetState(LINE_PAIR_ANGLE_TOWARD_ZERO);
    }
    MarkAttachedAndSetLineAngles();
}

void MirroredLinePair::NopEnterAngleTowardZeroState() {}

void MirroredLinePair::AdvanceAngleTowardZero() {
    mRotation.mAngleZ = mRotation.mAngleZ - mAnglePerCall;
    if (mRotation.mAngleZ <= 0) {
        SetState(LINE_PAIR_ADD_SPEED_TO_ANGLE);
    }
    MarkAttachedAndSetLineAngles();
}

void MirroredLinePair::EnterAddSpeedToAngleState() {
    mSpeedAmplitude = 0x100;
    mAngleSpeed = mSpeedAmplitude;
    mSpeedReductionPerCall = 0x20;
    mCyclesRemaining = 3;
}

void MirroredLinePair::AdvanceAddSpeedToAngle() {
    mRotation.mAngleZ = mRotation.mAngleZ + mAngleSpeed;
    mAngleSpeed = mAngleSpeed - mSpeedReductionPerCall;
    if (mAngleSpeed < -mSpeedAmplitude) {
        mSpeedAmplitude /= 2;
        mAngleSpeed = mSpeedAmplitude;
        mCyclesRemaining = mCyclesRemaining - 1;
        if (mCyclesRemaining == 0) {
            SetState(LINE_PAIR_HOLD_AFTER_ADD_SPEED);
        }
    }
    MarkAttachedAndSetLineAngles();
}

void MirroredLinePair::SetState(s32 state) {
    mState = state;
    mStateFunc = gMirroredLinePairStateAdvanceFuncs[state];
    mEnterPending = 1;
}

void MirroredLinePair::AdvanceState() {
    if (mEnterPending != 0) {
        (this->*gMirroredLinePairStateEnterFuncs[mState])();
        mEnterPending = 0;
    }
    (this->*mStateFunc)();
}

// Marks the group 1 owners on both lines and stores the object angle and its negative into them.
void MirroredLinePair::MarkAttachedAndSetLineAngles() {
    for (s32 i = 0; i < 2; i++) {
        LineAttachment *attachment = mLines[i].mFirstRider;
        while (attachment != NULL) {
            SlotPlayer *owner = (SlotPlayer *) attachment->mOwner;
            if (owner->mGroup == 1) {
                owner->mMoverPushedSideBits = owner->mMoverPushedSideBits | SLOT_PLAYER_MOVER_PUSHED_SIDE_CEILING;
            }
            attachment = attachment->mNextObject;
        }
    }
    mLines[0].mAngle = mRotation.mAngleZ;
    mLines[1].mAngle = -mRotation.mAngleZ;
}

// Counts mTimer down when mFlagMask is 0, otherwise tests gFlags against mFlagMask.
BOOL MirroredLinePair::AdvanceTimerOrFlagCondition(s32 invertTimerResult) {
    BOOL result = FALSE;
    if (mFlagMask == 0) {
        mTimer = mTimer - 1;
        if (mTimer == 0) {
            result = TRUE;
        }
        if (invertTimerResult != 0) {
            result = result ^ 1;
        }
        return result;
    }
    if (mIsFlagInverted != 0) {
        if ((gFlags & mFlagMask) == 0) {
            return TRUE;
        }
    } else if ((gFlags & mFlagMask) != 0) {
        return TRUE;
    }
    return FALSE;
}

BOOL LoadMirroredLinePairFiles(void) {
    LoadFileById(FILE_ENEMY_D_BRIDGE_NSBTX);
    return TRUE;
}
