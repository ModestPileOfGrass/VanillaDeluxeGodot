#include "ov107/pendulum_chain.h"
#include "main/save_blocks.h"
#include "fixed12.h"
#include "main/slot_players.h"
#include "types.h"
#include "main/file_slot.h"
#include "main/second_startup_screen.h"
#include "ov107/common.h"
#include "autoload_2/process_create_delete.h"
#include "main/slot_input.h"
#include "autoload_2/vector_arithmetic.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/sound_requests.h"
#include "heap_block_free_and_resize.h"
#include "fixed_vector_math_3.h"
#include "main/sound_ids.h"

Process *CreatePendulumChain() {
    return new PendulumChain();
}

void PendulumChain::ResetPointsAndLengths() {
    mRopeDrawer.ResetPointsAndParams(4, 0x8000);
}

void PendulumChain::SetPointOffset(PlaneVector *planeVector, s32 pointIndex) {
    mRopeDrawer.mControlPoints[pointIndex].mX = planeVector->mX;
    mRopeDrawer.mControlPoints[pointIndex].mY = planeVector->mY;
}

void PendulumChain::SetSegmentLength(s32 length, s32 segmentIndex) {
    mRopeDrawer.mSegmentLengths[segmentIndex] = length;
}

void PendulumChain::DrawThroughPoints(Vector *pos, s32 pointCount) {
    mRopeDrawer.FlushAndDraw(pos, pointCount);
}

s32 PendulumChain::TryInitOnCreate() {
    if (!TryCreateFittedHeap(0x40, gProcessHeap)) {
        return FALSE;
    }
    PendulumChainCreationView spawnParams;
    spawnParams.mWord = mCreationParam;
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mRotation.mAngleZ = 0;
    mRiderCount = 0;
    s32 lengthSteps = (u8) spawnParams.mFields.mExtraLengthCount;
    if (lengthSteps > 4) {
        lengthSteps = 4;
    }
    s32 lengthUnits = lengthSteps + 4;
    mTotalLength = lengthUnits << 16;
    mFirstLength = 0x20000;
    mThirdLength = (mTotalLength - 0x20000) / 2;
    mSecondLength = mThirdLength;
    s32 lengthFixed = lengthUnits << 12;
    mPhasePerCall = lengthSteps * 0xffe0 + 0x200;
    mPushGain = FX_Div(0x400000, lengthFixed) >> 12;
    mOpposedPushGain = FX_Div(-0x400000, lengthFixed) >> 12;
    mDecayGain = FX_Div(-0x200000, lengthFixed) >> 12;
    s32 historyIndex;
    for (historyIndex = 0; historyIndex < 32; historyIndex++) {
        mAngleHistory[historyIndex] = 0;
    }
    mHistoryIndex = 0;
    mPastPositivePeak = 0;
    mRiderDriven = 0;
    if ((u8) spawnParams.mFields.mRiderDriven != 0) {
        mRiderDriven = 1;
    }
    if (mRiderDriven == 0) {
        mAmplitude = spawnParams.mFields.mStartAmplitude << 10;
        mPhase = mPhasePerCall * gCourseFrames + (s16) (spawnParams.mFields.mPhaseOffset << 12);
        RefreshAngle();
        for (historyIndex = 0; historyIndex < 32; historyIndex++) {
            mAngleHistory[historyIndex] = mRotation.mAngleZ;
        }
    }
    u8 riderDrivenOrHasStartAmplitude = 1;
    if (mRiderDriven == 0) {
        if ((((s32) (spawnParams.mFields.mStartAmplitude << 26)) >> 16) == 0) {
            riderDrivenOrHasStartAmplitude = 0;
        }
    }
    mSegmentChain.SetupLine(this, mFirstLength, mSecondLength, mThirdLength, 0, 0, 0, 0, NULL, 1,
                            riderDrivenOrHasStartAmplitude);
    mSegmentChain.AddToList();
    mUnk_730 = 0;
    PlaneVector pointOffset;
    ResetPointsAndLengths();
    s32 segmentIndex;
    for (segmentIndex = 0; segmentIndex < 3; segmentIndex++) {
        pointOffset = ComputePairDifference(&mSegmentChain.mPoints[segmentIndex + 1], &mSegmentChain.mPoints[0].mX);
        SetPointOffset(&pointOffset, segmentIndex + 1);
        SetSegmentLength(mSegmentChain.mLengths[segmentIndex], segmentIndex);
    }
    mPendingReactions = 1;
    return TRUE;
}

BOOL PendulumChain::TryCreateModelsOrLocateTexture() {
    return mRopeDrawer.TryLocateTextureById(0x5c2);
}

s32 PendulumChain::Release() {
    mSegmentChain.RemoveFromList();
    return TRUE;
}

void PendulumChain::NotifyEndRequested() {}

s32 PendulumChain::DrawObject() {
    Vector drawPos(mPos);
    Rotation drawRotation = mRotation;
    CallWrapPositionFunc(&drawPos, &drawRotation, 1);
    DrawThroughPoints(&drawPos, 4);
    return TRUE;
}

BOOL PendulumChain::AdvanceNormalState() {
    if (mSegmentChain.mFirstRider == NULL) {
        if (RequestEndIfOutOfBounds(0)) {
            return TRUE;
        }
    }
    mRiderCount = (this->*gPendulumChainHandlersByRiderDriven[mRiderDriven])();
    mAngleHistory[mHistoryIndex] = mRotation.mAngleZ;
    mHistoryIndex++;
    mHistoryIndex &= 0x1f;
    mSegmentChain.mUnk_1e = mPhase;
    mSegmentChain.SetAngles(mRotation.mAngleZ, mAngleHistory[(mHistoryIndex - 12) & 0x1f],
                            mAngleHistory[(mHistoryIndex - 24) & 0x1f]);
    mSegmentChain.UpdateLine();
    BOOL peakReached = FALSE;
    s32 phase = mPhase;
    if (phase > 0) {
        if (mPastPositivePeak == 0) {
            if (phase >= 0x4000) {
                peakReached = TRUE;
                mPastPositivePeak = peakReached;
            }
        }
    } else if (mPastPositivePeak != 0) {
        if (phase >= -0x4000) {
            mPastPositivePeak = peakReached;
            peakReached = TRUE;
        }
    }
    PlaneVector pointOffset;
    s32 segmentIndex;
    for (segmentIndex = 0; segmentIndex < 3; segmentIndex++) {
        pointOffset = ComputePairDifference(&mSegmentChain.mPoints[segmentIndex + 1], &mSegmentChain.mPoints[0].mX);
        SetPointOffset(&pointOffset, segmentIndex + 1);
        SetSegmentLength(mSegmentChain.mLengths[segmentIndex], segmentIndex);
    }
    if (peakReached) {
        s32 soundAmplitude = mAmplitude;
        if (soundAmplitude < 0x800) {
            soundAmplitude = 0x800;
        }
        if (soundAmplitude > 0x2800) {
            soundAmplitude = 0x2800;
        }
        s16 excessAmplitude = soundAmplitude - 0x800;
        s16 volume = (excessAmplitude << 7) / 0x2000;
        if (volume > 127) {
            volume = 127;
        }
        if (volume > 0) {
            Vector soundPos;
            soundPos.x = mSegmentChain.mPoints[1].mX;
            soundPos.y = mSegmentChain.mPoints[1].mY;
            soundPos.z = 0;
            StartSoundIdWithVolume(SE_PLY_TARZAN_ROPE, &soundPos, (u8) volume);
        }
    }
    return TRUE;
}

s32 PendulumChain::AdvanceFixedAmplitude() {
    LineRider *riderPtr = mSegmentChain.mFirstRider;
    s32 deepestRider = 0;
    s32 riderCount = 0;
    if (riderPtr != NULL) {
        for (; riderPtr != NULL; riderPtr = riderPtr->mNext) {
            if ((u32) riderPtr->mObject->mOwnerSlot < 2) {
                riderCount++;
                if (riderPtr->mLineDistance > deepestRider) {
                    deepestRider = riderPtr->mLineDistance;
                }
            }
        }
    }
    UpdateSegmentLengths(deepestRider);
    mPhase += mPhasePerCall;
    RefreshAngle();
    return riderCount;
}

void PendulumChain::RefreshAmplitudeFromRider() {
    s32 angle = mRotation.mAngleZ;
    s32 impulse = MUL_FIXED12_ROUNDED(
        MUL_FIXED12_ROUNDED(mSegmentChain.mRiderMoveSpeed, FX_CosIdx((u16) angle)), 0x500);
    s32 remainingRange = 0x2000;
    remainingRange -= mAmplitude;
    if (remainingRange < 0) {
        return;
    }
    s32 scaledImpulse = MUL_FIXED12_ROUNDED(impulse, remainingRange);
    if (angle < 0) {
        scaledImpulse >>= 1;
        if (scaledImpulse < 0) {
            s32 amplitude = -angle;
            amplitude -= scaledImpulse;
            mAmplitude = amplitude;
            mPhase = ComputeAngleFromSineRatio(angle, mAmplitude);
            mPhase = 0x8000 - mPhase;
        } else {
            s32 amplitude = -angle;
            amplitude += scaledImpulse;
            mAmplitude = amplitude;
            mPhase = ComputeAngleFromSineRatio(angle, mAmplitude);
        }
    } else {
        s32 halfImpulse = scaledImpulse >> 1;
        if (halfImpulse < 0) {
            mAmplitude = angle - halfImpulse;
            mPhase = ComputeAngleFromSineRatio(angle, mAmplitude);
            mPhase = 0x8000 - mPhase;
        } else {
            mAmplitude = angle + halfImpulse;
            mPhase = ComputeAngleFromSineRatio(angle, mAmplitude);
        }
    }
}

s32 PendulumChain::AdvanceRiderDriven() {
    s32 direction;
    s32 riderCount;
    u16 buttonBits;
    s32 deepestRider;
    s16 phaseStep;
    s16 extraStep;
    s8 ownerSlot;
    deepestRider = 0;
    direction = 0;
    riderCount = 0;
    LineRider *riderPtr = mSegmentChain.mFirstRider;
    if (riderPtr != NULL) {
        for (; riderPtr != NULL; riderPtr = riderPtr->mNext) {
            ownerSlot = riderPtr->mObject->mOwnerSlot;
            if ((u32) ownerSlot < 2) {
                if (riderPtr->mLineDistance > deepestRider) {
                    deepestRider = riderPtr->mLineDistance;
                }
                buttonBits = gSlotDownBits[ownerSlot];
                if (buttonBits & 0x20) {
                    direction--;
                } else if (buttonBits & 0x10) {
                    direction++;
                }
                riderCount++;
            }
        }
    }
    UpdateSegmentLengths(deepestRider);
    if (riderCount != 0 && mRiderCount == 0) {
        RefreshAmplitudeFromRider();
    }
    phaseStep = mPhasePerCall;
    mPhase += phaseStep;
    UpdateAmplitude(direction);
    if (mAmplitude < 0x400) {
        mAmplitude = 0x400;
        if (direction != 0) {
            extraStep = phaseStep + (phaseStep >> 1);
            mPhase += extraStep;
        }
    } else if (mAmplitude > 0x3c00) {
        mAmplitude = 0x3c00;
    }
    RefreshAngle();
    return riderCount;
}

void PendulumChain::RefreshAngle() {
    u32 sineValue = FX_SinIdx((u16) mPhase);
    s32 scaledValue = sineValue * mAmplitude;
    mRotation.mAngleZ = scaledValue >> 12;
}

void PendulumChain::UpdateAmplitude(s32 direction) {
    s32 phase = mPhase;
    s32 sineGap = 0x1000 - FX_SinIdx(phase & 0x7fff);
    s32 change;
    if (direction != 0) {
        if ((((s16) (phase + 0x4000)) ^ direction) < 0) {
            change = (sineGap * mOpposedPushGain) >> 12;
        } else {
            change = (sineGap * mPushGain) >> 12;
        }
    } else {
        change = (sineGap * mDecayGain) >> 12;
    }
    mAmplitude += change;
}

void PendulumChain::UpdateSegmentLengths(s32 deepestRider) {
    s32 targetLength = deepestRider + 0x4000;
    if (targetLength > mTotalLength) {
        targetLength = mTotalLength;
    }
    if (targetLength < 0x20000) {
        targetLength = 0x20000;
    }
    ApproachTargetValueByFraction(&mFirstLength, targetLength, 0x100, 0x8000, 16);
    mSecondLength = (mTotalLength - mFirstLength) / 2;
    mThirdLength = mTotalLength - mFirstLength - mSecondLength;
    mSegmentChain.WriteLengths(mFirstLength, mSecondLength, mThirdLength, NULL);
}

BOOL LoadPendulumChainRopeNsbtx() {
    LoadTextureById(0x5c2);
    return TRUE;
}

ProcessKindRecord gPendulumChainRecord = {{CreatePendulumChain, 0xc4, 0xf2}, LoadPendulumChainRopeNsbtx};

PendulumChainFn gPendulumChainHandlersByRiderDriven[2] = {&PendulumChain::AdvanceFixedAmplitude,
                                                          &PendulumChain::AdvanceRiderDriven};
