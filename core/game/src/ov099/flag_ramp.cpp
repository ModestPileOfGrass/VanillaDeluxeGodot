#include "ov099/flag_ramp.h"
#include "types.h"
#include "main/file_slot.h"
#include "ov000/tile_map_view_ov000.h"
#include "main/smoothed_value.h"
#include "ov099/puyo_lift.h"
#include "ov000/reactive_object.h"
#include "ov000/tile_contact_find.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/model_render.h"
#include "timing.h"

ProcessKindRecord gFlagRampRecord = {{CreateFlagRamp, 0xe5, 0xc0}, NopLoadFlagRampFiles};

FlagRampFn gFlagRampHandlersByState[4] = {&FlagRamp::NopEnterUntilFlagSetState, &FlagRamp::EnterRampUpState,
                                          &FlagRamp::NopEnterUntilFlagClearState, &FlagRamp::EnterRampDownState};

FlagRampFn gFlagRampStateFuncTable[4] = {&FlagRamp::AdvanceUntilFlagSet, &FlagRamp::AdvanceRampUpState,
                                         &FlagRamp::AdvanceUntilFlagClear, &FlagRamp::AdvanceRampDownState};

Process *CreateFlagRamp() {
    return new FlagRamp();
}

s32 FlagRamp::TryInitOnCreate() {
    FlagRampCreationView creationValue;
    creationValue.mWord = mCreationParam;
    mFacing = creationValue.mFields.mFacing & 1;
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mUnk_40c = creationValue.mFields.mUnk_18;
    if (mUnk_40c < 1) {
        mUnk_40c = 1;
    }
    if (mUnk_40c > 4) {
        mUnk_40c = 4;
    }
    s32 bitNumber = (u8) creationValue.mFields.mBitNumber;
    if (bitNumber < 1) {
        bitNumber = 1;
    }
    if (bitNumber > 3) {
        bitNumber = 3;
    }
    mBitMask = 1 << bitNumber - 1;
    if ((gFlags & mFlagMask) != 0) {
        mRampLevel = 3;
        SetState(FLAG_RAMP_STATE_UNTIL_FLAG_CLEAR);
        gUnreadFlagRampMask = gUnreadFlagRampMask | mBitMask;
    } else {
        mRampLevel = 0;
        SetState(FLAG_RAMP_STATE_UNTIL_FLAG_SET);
        gUnreadFlagRampMask = gUnreadFlagRampMask & ~mBitMask;
    }
    mPendingReactions = 1;
    return TRUE;
}

s32 FlagRamp::Release() {
    return TRUE;
}

void FlagRamp::NotifyEndRequested() {}

s32 FlagRamp::DrawObject() {
    return TRUE;
}

BOOL FlagRamp::AdvanceNormalState() {
    AdvanceState();
    RequestEndIfOutOfBounds(0);
    return TRUE;
}

void FlagRamp::NopEnterUntilFlagSetState() {}

void FlagRamp::AdvanceUntilFlagSet() {
    if ((gFlags & mFlagMask) == 0) {
        return;
    }
    SetState(FLAG_RAMP_STATE_RAMP_UP);
}

void FlagRamp::EnterRampUpState() {
    gUnreadFlagRampMask = gUnreadFlagRampMask | mBitMask;
    mRampTimer = 1;
}

void FlagRamp::AdvanceRampUpState() {
    mRampTimer = mRampTimer - 1;
    if (mRampTimer != 0) {
        return;
    }
    mRampTimer = 2;
    mRampLevel = mRampLevel + 1;
    if (mRampLevel < 3) {
        return;
    }
    SetState(FLAG_RAMP_STATE_UNTIL_FLAG_CLEAR);
}

void FlagRamp::NopEnterUntilFlagClearState() {}

void FlagRamp::AdvanceUntilFlagClear() {
    if ((gFlags & mFlagMask) != 0) {
        return;
    }
    SetState(FLAG_RAMP_STATE_RAMP_DOWN);
}

void FlagRamp::EnterRampDownState() {
    gUnreadFlagRampMask = gUnreadFlagRampMask & ~mBitMask;
    mRampTimer = 1;
}

void FlagRamp::AdvanceRampDownState() {
    mRampTimer = mRampTimer - 1;
    if (mRampTimer != 0) {
        return;
    }
    mRampTimer = 2;
    mRampLevel = mRampLevel - 1;
    if (mRampLevel != 0) {
        return;
    }
    SetState(FLAG_RAMP_STATE_UNTIL_FLAG_SET);
}

void FlagRamp::SetState(s32 state) {
    mState = state;
    mStateFunc = gFlagRampStateFuncTable[state];
    mEnterPending = 1;
}

void FlagRamp::AdvanceState() {
    if (mEnterPending != 0) {
        (this->*gFlagRampHandlersByState[mState])();
        mEnterPending = 0;
    }
    (this->*mStateFunc)();
}

BOOL NopLoadFlagRampFiles() {
    return TRUE;
}
