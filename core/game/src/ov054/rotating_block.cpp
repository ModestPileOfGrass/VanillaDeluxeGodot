#include "ov054/rotating_block.h"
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
#include "ov011/file_table_slot_entry_tables.h"
#include "main/main_oam_entries.h"
#include "ov000/tile_map_view_ov000.h"
#include "ov000/tile_contact_find.h"
#include "ov010/common.h"
#include "itcm/tile_contact_itcm.h"
#include "ov010/content_block.h"
#include "ov010/bumping_block.h"
#include "ov054/roulette_block.h"
#include "func_step.h"

const u32 gRotatingBlockAngleLimits[2] = {0x8000, 0x10000};

BoundsRecord gRotatingBlockBoundsRecord = {-0x8000,
                                           0x8000,
                                           0x8000,
                                           -0x8000,
                                           BumpingBlock::RecordContactSlotAndStrikeObject,
                                           (BoundsContactFn) BumpingBlock::RecordStrikerSlotAndStartBump,
                                           (BoundsContactFn) BumpingBlock::RecordSideContact};

const u16 gRotatingBlockBumpBreakVariants[2] = {5, 6};
const s32 gRotatingBlockContentKinds[4] = {0, 1, 3, 3};
const s32 gRotatingBlockImageIndices[3] = {9, 9, 4};

ProcessKindRecord gRotatingBlockRecord = {{CreateRotatingBlock, 0xfb, 0x69}, NULL};
ProcessKindRecord gRotatingBlockSequence0Record = {{CreateRotatingBlockKind252, 0xfc, 0x6b}, NULL};
ProcessKindRecord gRotatingBlockKind253Record = {{CreateRotatingBlockKind253, 0xfd, 0x6c}, NULL};

RotatingBlockFn gRotatingBlockRotateFuncEntry = &RotatingBlock::AdvanceRotating;
RotatingBlockFn gRotatingBlockBumpUpFuncEntry = &RotatingBlock::AdvanceBumpUp;
RotatingBlockFn gRotatingBlockBumpDownFuncEntry = &RotatingBlock::AdvanceBumpDown;

Process *CreateRotatingBlock(void) {
    return new RotatingBlock;
}

Process *CreateRotatingBlockKind252(void) {
    return new RotatingBlockKind252;
}

Process *CreateRotatingBlockKind253(void) {
    return new RotatingBlockKind253;
}

BOOL RotatingBlock::SetCurrentFunc(RotatingBlockFn *newFuncEntry) {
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

void RotatingBlock::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFuncEntry == NULL) {
        SetCurrentFunc(&gRotatingBlockRotateFuncEntry);
    }
    (this->*(*mCurrentFuncEntry))();
}

void RotatingBlock::CreateContent() {
    Vector contentPos(mPos.x, mPos.y - 0x8000, 0);
    CreateContentObjectBySlotSide(&contentPos, gRotatingBlockContentKinds[mContentIndex], mStrikerSlot,
                                  mStrikeKind << 18, 0, 0);
    if (mContentIndex == 3) {
        gTileMapView->MarkTileChanged(mTilePos.mX, mTilePos.mY);
    }
}

void RotatingBlock::DamageSlotPlayer(SlotPlayer *slotPlayer) {
    slotPlayer->TryTakeDamage(this, 0, 0x4000, 0);
}

BOOL RotatingBlock::ResolveContacts() {
    if (mHasGiantContact != 0) {
        s8 giantVariant;
        s8 giantSlot = mGiantSlots[0];
        if (giantSlot != -1) {
            mStrikerSlot = giantSlot;
            giantVariant = mGiantVariants[0];
        }
        giantSlot = mGiantSlots[1];
        if (giantSlot != -1) {
            mStrikerSlot = giantSlot;
            giantVariant = mGiantVariants[1];
        }
        CreateTimedBumpAndAddScore(mPos.x, mPos.y, giantVariant, 0, 1, mStrikerSlot,
                                   gRotatingBlockBumpBreakVariants[mIsStopped]);
        AddGaugeValueClamped(mStrikerSlot, 10);
        this->RequestEnd();
        return FALSE;
    }
    if (mIsStopped != 0) {
        return FALSE;
    }
    if (mBumpActive != 0) {
        s8 strikerSlotEntry = mStrikerSlots[0];
        if (strikerSlotEntry != -1) {
            mStrikerSlot = strikerSlotEntry;
        }
        strikerSlotEntry = mStrikerSlots[1];
        if (strikerSlotEntry != -1) {
            mStrikerSlot = strikerSlotEntry;
        }
        s16 angleZ = mRotation.mAngleZ;
        if (angleZ <= 0x4000 && angleZ >= -0x4000) {
            SetCurrentFunc(&gRotatingBlockBumpUpFuncEntry);
            mStrikeKind = 2;
            if (mContentIndex == 0) {
                CreateContent();
            }
        } else {
            if (mStrikerSlots[0] != -1) {
                DamageSlotPlayer(GetObjectBySlot(mStrikerSlots[0]));
            }
            if (mStrikerSlots[1] != -1) {
                DamageSlotPlayer(GetObjectBySlot(mStrikerSlots[1]));
            }
        }
    }
    if (mContactKind == BUMPING_BLOCK_CONTACT_GROUND_POUND_DIVE) {
        u32 rotationAngle = mRotationAngle;
        if (rotationAngle >= 0x6000 && rotationAngle < 0xa000) {
            mStrikeKind = 3;
            SetCurrentFunc(&gRotatingBlockBumpDownFuncEntry);
            if (mContentIndex == 0) {
                CreateContent();
            }
        }
        if (mStrikerSlots[0] != -1) {
            DamageSlotPlayer(GetObjectBySlot(mStrikerSlots[0]));
        }
        if (mStrikerSlots[1] != -1) {
            DamageSlotPlayer(GetObjectBySlot(mStrikerSlots[1]));
        }
    }
    u32 rotationAngle = mRotationAngle;
    if (rotationAngle <= 0x2000 || rotationAngle >= 0xe000) {
        if (mContactSlots[0] != -1) {
            DamageSlotPlayer(GetObjectBySlot(mContactSlots[0]));
        }
        if (mContactSlots[1] != -1) {
            DamageSlotPlayer(GetObjectBySlot(mContactSlots[1]));
        }
    }
    return FALSE;
}

BOOL RotatingBlock::AdvanceRotating() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
    } else if (step != FUNC_STEP_EXIT) {
        ResolveContacts();
        if (mIsStopped != 0) {
            return TRUE;
        }
        if (mHoldTimer != 0) {
            mHoldTimer = mHoldTimer - 1;
        } else {
            mRotationAngle = mRotationAngle + 0x800;
            u16 limitIndex = mLimitIndex;
            u32 angleLimit = gRotatingBlockAngleLimits[limitIndex];
            if (mRotationAngle >= angleLimit) {
                if (limitIndex == 1) {
                    mRotationAngle = 0;
                } else {
                    mRotationAngle = angleLimit;
                }
                mLimitIndex = (mLimitIndex + 1) & 1;
                mHoldTimer = 0x50;
            }
        }
        if (mIsReversed == 0) {
            mRotation.mAngleZ = mRotationAngle;
        } else {
            mRotation.mAngleZ = -mRotationAngle;
        }
        if (mHoldTimer == 0) {
            s32 contactSlot = -1;
            if (mContactSlots[0] != -1) {
                contactSlot = mContactSlots[0];
            }
            if (mContactSlots[1] != -1) {
                contactSlot = mContactSlots[1];
            }
            if (contactSlot >= 0) {
                SlotPlayer *pushedPlayer = GetObjectBySlot(contactSlot);
                Vector *pushedVelocity = &pushedPlayer->mVelocity;
                s32 pushSpeed;
                if (mIsReversed != 0) {
                    pushSpeed = -0x3000;
                } else {
                    pushSpeed = 0x3000;
                }
                pushedVelocity->x = pushSpeed;
                pushedPlayer->mMoveSpeed = pushSpeed;
                s32 velocityZ = pushedVelocity->z;
                s32 velocityY = pushedVelocity->y;
                s32 velocityX = pushedVelocity->x;
                pushedPlayer->mVelocity.x = velocityX;
                pushedPlayer->mVelocity.y = velocityY;
                pushedPlayer->mVelocity.z = velocityZ;
            }
        }
    }
    return TRUE;
}

BOOL RotatingBlock::AdvanceBumpUp() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mVelocity.y = 0x2800;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != FUNC_STEP_EXIT) {
        mVelocity.y = mVelocity.y - 0x400;
        if (mVelocity.y <= -0x2000) {
            mVelocity.y = -0x2000;
        }
        if (mVelocity.y > 0) {
            mBumpScale.mX = mBumpScale.mX + 0x80;
            if (mBumpScale.mX >= 0x1480) {
                mBumpScale.mX = 0x1480;
            }
        } else {
            mBumpScale.mX = mBumpScale.mX - 0x80;
            if (mBumpScale.mX <= 0x1000) {
                mBumpScale.mX = 0x1000;
            }
        }
        mBumpScale.mY = mBumpScale.mX;
        AdvancePosByVelocity();
        if (mHomePosY >= mPos.y) {
            if (mContentIndex != 0) {
                CreateContent();
            }
            mBumpScale.mX = 0x1000;
            mBumpScale.mY = 0x1000;
            mPos.y = mHomePosY;
            mIsStopped = 1;
            mRotation.mAngleZ = 0;
            mBumpDisabled = 1;
            mEndBoundsSize.mX = 0x1a0;
            mEndBoundsSize.mY = 0x10;
            mBoundsOffset.mX = 0;
            mBoundsOffset.mY = 0x20;
            mViewBoundsSize.mX = 0x40;
            mViewBoundsSize.mY = 0x40;
            *mEntryFlagsPointer |= 2;
            SetCurrentFunc(&gRotatingBlockRotateFuncEntry);
        }
    }
    return TRUE;
}

BOOL RotatingBlock::AdvanceBumpDown() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mVelocity.y = -0x2800;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != FUNC_STEP_EXIT) {
        mVelocity.y = mVelocity.y + 0x400;
        if (mVelocity.y >= 0x2000) {
            mVelocity.y = 0x2000;
        }
        if (mVelocity.y > 0) {
            mBumpScale.mX = mBumpScale.mX + 0x80;
            if (mBumpScale.mX >= 0x1480) {
                mBumpScale.mX = 0x1480;
            }
        } else {
            mBumpScale.mX = mBumpScale.mX - 0x80;
            if (mBumpScale.mX <= 0x1000) {
                mBumpScale.mX = 0x1000;
            }
        }
        mBumpScale.mY = mBumpScale.mX;
        AdvancePosByVelocity();
        if (mHomePosY <= mPos.y) {
            if (mContentIndex != 0) {
                CreateContent();
            }
            mBumpScale.mX = 0x1000;
            mBumpScale.mY = 0x1000;
            mPos.y = mHomePosY;
            mIsStopped = 1;
            mBumpDisabled = 1;
            mRotation.mAngleZ = 0;
            mEndBoundsSize.mX = 0x1a0;
            mEndBoundsSize.mY = 0x10;
            mBoundsOffset.mX = 0;
            mBoundsOffset.mY = 0x20;
            mViewBoundsSize.mX = 0x40;
            mViewBoundsSize.mY = 0x40;
            *mEntryFlagsPointer |= 2;
            SetCurrentFunc(&gRotatingBlockRotateFuncEntry);
        }
    }
    return TRUE;
}

s32 RotatingBlock::TryInitOnCreate() {
    if (mKindNumber == 0xfc) {
        mSequenceIndex = 0;
    } else {
        mSequenceIndex = 1;
    }
    if ((*gLastEntryFlagsPointer & 2) == 0) {
        mIsStopped = 0;
    } else {
        mIsStopped = 1;
        mBumpDisabled = 1;
        mEndBoundsSize.mX = 0x1a0;
        mEndBoundsSize.mY = 0x10;
        mBoundsOffset.mX = 0;
        mBoundsOffset.mY = 0x20;
        mViewBoundsSize.mX = 0x40;
        mViewBoundsSize.mY = 0x40;
    }
    mTilePos.mX = mPos.x >> 12;
    mTilePos.mY = -(mPos.y >> 12);
    if (gTileMapView->IsTileChanged(mTilePos.mX, mTilePos.mY) != 0) {
        mIsStopped = 1;
        mBumpDisabled = 1;
        mEndBoundsSize.mX = 0x1a0;
        mEndBoundsSize.mY = 0x10;
        mBoundsOffset.mX = 0;
        mBoundsOffset.mY = 0x20;
        mViewBoundsSize.mX = 0x40;
        mViewBoundsSize.mY = 0x40;
    }
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    u32 creationValue = mCreationParam;
    mContentIndex = creationValue & 0xf;
    mIsReversed = (creationValue >> 4) & 0xf;
    mBoundsScale.x = mScale.x;
    mBoundsScale.y = mScale.y;
    mBoundsScale.z = mScale.z;
    mBounds.InitFromRecord(this, &gRotatingBlockBoundsRecord, 0, 0, &mBoundsScale);
    mBounds.mTileValue = TILE_VALUE_STRIKE_USES_BREAK_TABLE;
    mBounds.mOptionFlags = BOUNDS_OPTION_FLAG_NO_BUMP;
    mBounds.AddToList();
    mHomePosY = mPos.y;
    mLimitIndex = 0;
    mRotationAngle = 0;
    mHoldTimer = 0;
    ResetBumpState();
    mChainCount = 1;
    SetCurrentFunc(&gRotatingBlockRotateFuncEntry);
    return 1;
}

BOOL RotatingBlock::AdvanceNormalState() {
    AdvanceCurrentFuncOrDefault();
    mBounds.RefreshBounds();
    mBumpActive = 0;
    mStrikerSlots[0] = -1;
    mStrikerSlots[1] = -1;
    mUnk_409[0] = -1;
    mUnk_409[1] = -1;
    mContactSlots[0] = -1;
    mContactSlots[1] = -1;
    mGiantSlots[0] = -1;
    mGiantSlots[1] = -1;
    mContactKind = 0;
    mHasGiantContact = 0;
    RequestEndIfOutOfBounds(0);
    return TRUE;
}

s32 RotatingBlock::DrawObject() {
    u16 imageTableIndex = mSequenceIndex;
    if (mIsStopped != 0) {
        imageTableIndex = 2;
    }
    AddMainOamEntriesScrolled(gFileTableSlot9Tables5[gRotatingBlockImageIndices[imageTableIndex]], mPos.x, mPos.y, 0x20,
                              0, 0, &mBumpScale, mRotation.mAngleZ, NULL, 0);
    return 1;
}

s32 RotatingBlock::Release() {
    mBounds.RemoveFromList();
    return 1;
}
