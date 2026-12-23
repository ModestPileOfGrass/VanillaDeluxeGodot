#include "ov098/m_hole.h"
#include "fixed12.h"
#include "main/sound_requests.h"
#include "ov000/collider.h"
#include "types.h"
#include "main/sub_screen_animation.h"
#include "main/file_slot.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/file_slot_loading.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "neighbor_slope_rules.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "autoload_2/process_create_delete.h"
#include "ov098/common.h"
#include "autoload_3/scratch_matrix.h"
#include "main/line_attachment.h"
#include "main/plane_vector.h"
#include "heap_block_free_and_resize.h"
#include "ov011/slot_player_state.h"
#include "angle.h"
#include "main/sound_ids.h"
#include "func_step.h"

ProcessKindRecord gMHoleRecord = {{CreateMHole, 0xbb, 0xe9}, LoadMHoleNsbmd};

Process *CreateMHole(void) {
    return new MHole();
}

BOOL LoadMHoleNsbmd(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_M_HOLE_NSBMD, 0);
    return TRUE;
}

BOOL MHole::TryCreateModelsOrLocateTexture() {
    return mModel.InitModelRenderObject(FindSlotFileData(FILE_ENEMY_M_HOLE_NSBMD), 0, 0) != 0;
}

BOOL MHole::SetCurrentFunc(MHoleFn newFunc, s32 funcArgument) {
    if (mCurrentFunc != newFunc) {
        if (mCurrentFunc != 0) {
            mCurrentFuncStep = FUNC_STEP_EXIT;
            (this->*mCurrentFunc)(funcArgument);
        }
        mCurrentFunc = newFunc;
        mCurrentFuncStep = FUNC_STEP_ENTER;
        (this->*mCurrentFunc)(funcArgument);
    }
    return TRUE;
}

void MHole::AdvanceCurrentFunc(s32 funcArgument) {
    (this->*mCurrentFunc)(funcArgument);
}

s32 MHole::ComputeContactKind() {
    LineAttachment *contactNode = mBounds.mFirstRider;
    s32 result = 0;
    while (contactNode != NULL) {
        ColliderObject *touching = contactNode->mOwner;
        if (touching->mGroup == 1) {
            SlotPlayerState *player = (SlotPlayerState *) touching;
            if ((player->mMotionFlags & PLAYER_FLAG_GROUND_POUND_DIVE) != 0) {
                return MHOLE_CONTACT_KIND_GROUND_POUND_DIVE;
            }
            result = 1;
        }
        contactNode = contactNode->mNextObject;
    }
    return result;
}

void MHole::StartSoundOnZeroCrossing() {
    s32 currentOffset = mRotation.mAngleX - 0xc000;
    s32 prevOffset = mPrevPitch - 0xc000;
    s32 lowOffset;
    s32 highOffset;
    if ((s16) prevOffset > (s16) currentOffset) {
        lowOffset = (s16) currentOffset;
        highOffset = (s16) prevOffset;
    } else {
        lowOffset = (s16) prevOffset;
        highOffset = (s16) currentOffset;
    }
    if (lowOffset >= 0 || highOffset < 0) {
        if (lowOffset > 0) {
            return;
        }
        if (highOffset <= 0) {
            return;
        }
    }
    StartSoundId(SE_OBJ_MANHOLE_ROLLING, &mPos);
}

BOOL MHole::AdvanceWaveOnContact(s32 funcArgument) {
    s8 stepCopy = mCurrentFuncStep;
    if (stepCopy == FUNC_STEP_ENTER) {
        mCurrentFuncStep = stepCopy + 1;
        mBounds.AddToList();
        mPitchOffset = 0;
        mWaveAngle = 0;
        mWasKindOneContact = 0;
    } else if (stepCopy == FUNC_STEP_EXIT) {
        mBounds.RemoveFromList();
    } else {
        if (mTimer != 0) {
            mTimer = mTimer - 1;
            if (mTimer == 0) {
                mPitchOffset = 0;
            } else {
                u32 amplitude = mWaveAmplitude;
                s32 newAmplitude = amplitude - ((amplitude >> 3) + 16);
                if (newAmplitude < 0) {
                    newAmplitude = 0;
                }
                mWaveAmplitude = newAmplitude;
                u16 waveAngle = mWaveAngle + 0x1000;
                mWaveAngle = waveAngle;
                mPitchOffset = MUL_FIXED12_ROUNDED(newAmplitude, FX_SinCosTable_[(waveAngle >> 4) << 1]);
            }
        }
        mRotation.mAngleX = mPitchOffset + 0xc000;
        if (mHasPositiveContact != 0) {
            SetCurrentFunc(&MHole::AdvanceDecayFromPositiveOffset, 0);
        } else {
            switch (ComputeContactKind()) {
                case 1:
                    if (mWasKindOneContact == 0 && mTimer == 0) {
                        mTimer = 0x10;
                        mWaveAngle = 0;
                        mWaveAmplitude = 0x3000;
                        mPitchOffset = 0;
                        StartSoundId(SE_OBJ_MANHOLE_LAND, &mPos);
                    }
                    mWasKindOneContact = 1;
                    break;
                case MHOLE_CONTACT_KIND_GROUND_POUND_DIVE:
                    SetCurrentFunc(&MHole::AdvanceDecayFromNegativeOffset, 0);
                    break;
                default:
                    mWasKindOneContact = 0;
                    break;
            }
        }
        mBounds.RefreshPointsFromOwner();
    }
    return TRUE;
}

BOOL MHole::AdvanceDecayFromNegativeOffset(s32 funcArgument) {
    s8 stepCopy = mCurrentFuncStep;
    if (stepCopy == FUNC_STEP_ENTER) {
        mCurrentFuncStep = stepCopy + 1;
        mPitchOffset = (mPitchOffset & 0xffff) - 0x70000;
        mPrevPitch = mRotation.mAngleX;
        mTimer = 0x10;
    } else if (stepCopy != FUNC_STEP_EXIT) {
        s32 pitchOffset = mPitchOffset;
        s32 decay = (pitchOffset >> 6) - 0x400;
        if (decay < -0x1000) {
            decay = -0x1000;
        }
        pitchOffset = pitchOffset - decay;
        if (pitchOffset > 0) {
            pitchOffset = 0;
        }
        mPitchOffset = pitchOffset;
        mRotation.mAngleX = pitchOffset + 0xc000;
        StartSoundOnZeroCrossing();
        mPrevPitch = mRotation.mAngleX;
        if (pitchOffset != 0) {
            u8 hasPositiveContact = 0;
            u8 hasFlaggedContact = 0;
            if (mTimer != 0) {
                mTimer = mTimer - 1;
            } else {
                hasPositiveContact = mHasPositiveContact;
                hasFlaggedContact = mHasFlaggedContact;
            }
            if (hasPositiveContact != 0) {
                SetCurrentFunc(&MHole::AdvanceDecayFromPositiveOffset, 0);
            } else if (hasFlaggedContact != 0) {
                mTimer = 0x10;
                mPitchOffset = (pitchOffset & 0xffff) - 0x70000;
            }
        } else {
            mWaveAmplitude = 0x3000;
            mTimer = 0x10;
            SetCurrentFunc(&MHole::AdvanceWaveOnContact, 0);
        }
    }
    return TRUE;
}

BOOL MHole::AdvanceDecayFromPositiveOffset(s32 funcArgument) {
    s8 stepCopy = mCurrentFuncStep;
    if (stepCopy == FUNC_STEP_ENTER) {
        mCurrentFuncStep = stepCopy + 1;
        mPitchOffset = (mPitchOffset & 0xffff) + 0x20000;
        mPrevPitch = mRotation.mAngleX;
        mTimer = 0x10;
    } else if (stepCopy != FUNC_STEP_EXIT) {
        s32 pitchOffset = mPitchOffset;
        s32 decay = (pitchOffset >> 6) + 0x400;
        if (decay > 0xa00) {
            decay = 0xa00;
        }
        pitchOffset = pitchOffset - decay;
        if (pitchOffset < 0) {
            pitchOffset = 0;
        }
        mPitchOffset = pitchOffset;
        mRotation.mAngleX = pitchOffset + 0xc000;
        StartSoundOnZeroCrossing();
        mPrevPitch = mRotation.mAngleX;
        if (pitchOffset != 0) {
            u8 hasPositiveContact = 0;
            u8 hasFlaggedContact = 0;
            if (mTimer != 0) {
                mTimer = mTimer - 1;
            } else {
                hasFlaggedContact = mHasFlaggedContact;
                hasPositiveContact = mHasPositiveContact;
            }
            if (hasFlaggedContact != 0) {
                SetCurrentFunc(&MHole::AdvanceDecayFromNegativeOffset, 0);
            } else if (hasPositiveContact != 0) {
                mTimer = 0x10;
                mPitchOffset = (pitchOffset & 0xffff) + 0x20000;
            }
        } else {
            mWaveAmplitude = 0x3000;
            mTimer = 0x10;
            SetCurrentFunc(&MHole::AdvanceWaveOnContact, 0);
        }
    }
    return TRUE;
}

const ColliderParams gMHoleColliderParams = {0, -0x3000, 0x10000, 0x6000, 4, 0, 3, 0, 0, FlagContact};

s32 MHole::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x40, gProcessHeap) == 0) {
        return FALSE;
    }
    mPendingReactions = 1;
    mEndBoundsSize.mX = 0x20;
    mEndBoundsSize.mY = 0x30;
    mBoundsOffset.mX = 0;
    mBoundsOffset.mY = 0;
    mViewBoundsSize.mX = 0x20;
    mViewBoundsSize.mY = 0x30;
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mRotation.mAngleX = -ANGLE_QUARTER_TURN;
    mBounds.SetupFromArgs(this, 0, 0, 0x3000, 0x10000, -0x10000, 0, 0, NULL);
    mCollider.SetupCollider(this, &gMHoleColliderParams, 0);
    mCollider.AddToColliderList();
    mPitchOffset = 0;
    mWaveAngle = 0;
    mWaveAmplitude = 0;
    mHasPositiveContact = 0;
    mHasFlaggedContact = 0;
    mTimer = 0;
    mWasKindOneContact = 0;
    mVerticalAcceleration = 0;
    mCurrentFunc = 0;
    SetCurrentFunc(&MHole::AdvanceWaveOnContact, 0);
    return TRUE;
}

BOOL MHole::AdvanceNormalState() {
    if (RequestEndIfOutOfBounds(0) != 0) {
        return TRUE;
    }
    AdvanceCurrentFunc(0);
    mHasPositiveContact = 0;
    mHasFlaggedContact = 0;
    return TRUE;
}

s32 MHole::DrawObject() {
    WriteTranslationMatrix(&gScratchMatrix, mPos.x, mPos.y, mPos.z);
    ConcatRotationMatrixX(&gScratchMatrix, mRotation.mAngleX);
    mModel.mDrawMatrix = gScratchMatrix;
    mModel.DrawWithScale(&mScale);
    return TRUE;
}

s32 MHole::Release() {
    mBounds.RemoveFromList();
    return TRUE;
}

void FlagContact(Collider *ownerCollider, Collider *otherCollider) {
    MHole *owner = (MHole *) ownerCollider->mOwner;
    WorldObject *touching = otherCollider->mOwner;
    if (touching->mGroup != 1) {
        return;
    }
    SlotPlayerState *player = (SlotPlayerState *) touching;
    if ((player->mMotionFlags & PLAYER_FLAG_GROUND_POUND_DIVE) != 0) {
        owner->mHasFlaggedContact = 1;
        return;
    }
    if (touching->mVelocity.y > 0) {
        owner->mHasPositiveContact = 1;
    }
}
