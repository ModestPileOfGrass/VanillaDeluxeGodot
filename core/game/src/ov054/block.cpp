#include "ov054/block.h"
#include "main/smoothed_value.h"
#include "ov010/bulge_curve_strip.h"
#include "main/common.h"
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
#include "ov054/file_table_slot_image_oam_entries.h"
#include "main/display_and_geometry_init.h"
#include "main/main_oam_entries.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "ov000/tile_contact_find.h"
#include "ov000/tile_map_view_ov000.h"
#include "ov010/common.h"
#include "itcm/tile_contact_itcm.h"
#include "ov010/model_projectile.h"
#include "ov010/transient.h"
#include "angle.h"
#include "timing.h"
#include "main/sound_ids.h"

// Values of mKind, from the Block, TileBlock, BlueSwitch, BlueTileSwitch, RedSwitch and RedTileSwitch process kinds;
// the tile kinds start at BLOCK_KIND_TILE_BLOCK.
#define BLOCK_KIND_BLOCK 0
#define BLOCK_KIND_BLUE_SWITCH 1
#define BLOCK_KIND_RED_SWITCH 2
#define BLOCK_KIND_TILE_BLOCK 3
#define BLOCK_KIND_BLUE_TILE_SWITCH 4
#define BLOCK_KIND_RED_TILE_SWITCH 5

BlockFn gBlockFallUntilContactFuncEntry = &Block::AdvanceFallUntilContact;
BlockFn gBlockActivateFuncEntry = Block::AdvanceActivateFunc();
BlockFn gBlockEndOrHideFuncEntry = &Block::AdvanceEndOrHide;
BlockFn gBlockUntilTimerEndsFuncEntry = &Block::AdvanceUntilTimerEnds;
BlockFn gBlockHoldThenResetFuncEntry = &Block::AdvanceHoldThenReset;
BlockFn gBlockHideUntilFlagClearFuncEntry = &Block::AdvanceHideUntilFlagClear;
BlockFn gBlockContactResponseFuncEntry = &Block::AdvanceContactResponse;
BlockFn gBlockBumpUpFuncEntry = &Block::AdvanceBumpUp;
BlockFn gBlockBumpDownFuncEntry = &Block::AdvanceBumpDown;
BlockFn gBlockFallUntilGroundedFuncEntry = &Block::AdvanceFallUntilGrounded;
ProcessKindRecord gBlockRecord = {{CreateBlock, 0xf2, 0x60}, NULL};
ProcessKindRecord gTileBlockRecord = {{CreateTileBlock, 0xf3, 0x61}, NULL};
ProcessKindRecord gBlueTileSwitchRecord = {{CreateBlueTileSwitch, 0xf5, 0x63}, NULL};
const ColliderParams gBlockColliderParams = {0, 0x8000, 0x8000, 0x8000, 4, 0, 0xd3, 0, 0, ResolveBlockColliderContact};
const BoundsContactFn gBlockTopCallbackByOrientation[2] = {(BoundsContactFn) ResolveBlockPlayerContact, NULL};
inline BlockFn Block::AdvanceActivateFunc() {
    return &Block::AdvanceActivate;
}
ProcessKindRecord gRedTileSwitchRecord = {{CreateRedTileSwitch, 0xf7, 0x65}, NULL};
const TileBoundsRecord gBlockZeroBoundsRecord = {0, 0, 0};  // PORT: C++ linkage, as in the header
ProcessKindRecord gBlueSwitchRecord = {{CreateBlueSwitch, 0xf4, 0x62}, NULL};
const u16 gBlockTileImageIndices[4] = {0xa, 0xb, 0xc, 0xd};  // PORT: C++ linkage, as in the header
const u16 gHoldTimerStartValues[10] = {0, 0x165, 0x56, 0xab, 0x50, 0x64, 0x78, 0x8c, 0xb4, 0};  // PORT: C++ linkage, as in the header
const u16 gBlockSequenceImageIndices[12] = {0, 1, 2, 0, 3, 4, 5, 0, 6, 7, 8, 0};  // PORT: C++ linkage, as in the header
ProcessKindRecord gRedSwitchRecord = {{CreateRedSwitch, 0xf6, 0x64}, NULL};
const BoundsContactFn gBlockBottomCallbackByOrientation[2] = {NULL, (BoundsContactFn) ResolveBlockPlayerContact};
Process *CreateBlock(void) {
    return new Block;
}

Process *CreateTileBlock(void) {
    return new TileBlock;
}

Process *CreateBlueSwitch(void) {
    return new BlueSwitch;
}

Process *CreateBlueTileSwitch(void) {
    return new BlueTileSwitch;
}

Process *CreateRedSwitch(void) {
    return new RedSwitch;
}

Process *CreateRedTileSwitch(void) {
    return new RedTileSwitch;
}

void ResolveBlockPlayerContact(Block *block, ReactiveObject *other) {
    BOOL isPlayer = other->mGroup == 1;
    if (!isPlayer) {
        return;
    }
    if (block->mCallbackTimer != 0) {
        return;
    }
    s8 slot = other->mOwnerSlot;
    (&block->mTopContactSlotPlayerOne)[slot] = slot;
    block->mHasPlayerContact = 1;
    if (block->mIsUpsideDown == 1) {
        other->mVelocity.y = -0x2000;
    }
}

void ResolveBlockSideContact(Block *block, ReactiveObject *other) {
    s8 slot = other->mOwnerSlot;
    BOOL isPlayer = other->mGroup == 1;
    if (isPlayer) {
        (&block->mSideContactSlotPlayerOne)[slot] = slot;
    }
    BOOL isEnemy = other->mGroup == WORLD_OBJECT_GROUP_REACTIVE_OBJECT;
    if (isEnemy) {
        (&block->mSideContactSlotPlayerOne)[slot] = slot;
    }
}

void ResolveBlockTopContact(Block *block, ColliderObject *other) {
    BOOL isPlayer = other->mGroup == 1;
    if (isPlayer) {
        SlotPlayer *player = (SlotPlayer *) other;
        s8 slot = other->mOwnerSlot;
        (&block->mTopContactSlotPlayerOne)[slot] = slot;
        if ((player->mMotionFlags & PLAYER_FLAG_GROUND_POUND_DIVE) != 0) {
            block->mUnk_5e1 = 2;
        }
    }
    BOOL isEnemy = other->mGroup == WORLD_OBJECT_GROUP_REACTIVE_OBJECT;
    if (!isEnemy) {
        return;
    }
    ReactiveObject *enemy = (ReactiveObject *) other;
    if (enemy->mBehaviorState == BEHAVIOR_STATE_BEING_CARRIED) {
        return;
    }
    if (block->mHasBottomContact == 0) {
        return;
    }
    u16 otherFlags = enemy->mFlags;
    if ((otherFlags & 1) != 0) {
        enemy->mFlags = otherFlags & ~1;
        u8 scoreKind = enemy->mScoreKind;
        u8 chainCount = block->mChainCount;
        if (scoreKind != REACTIVE_OBJECT_SCORE_KIND_NO_SCORE) {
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
    enemy->mPendingReactions |= PENDING_REACTION_HAZARD;
    enemy->mHazardSide = ((enemy->mPos.x - block->mPos.x) & 0x80000000) >> 31;
}

void ResolveBlockBottomContact(Block *block, ReactiveObject *other) {
    BOOL isPlayer = other->mGroup == 1;
    if (isPlayer) {
        s8 slot = other->mOwnerSlot;
        (&block->mBottomContactSlotPlayerOne)[slot] = slot;
        block->mHasBottomContact = 1;
        block->mUnk_5e1 = 1;
    }
}

void ResolveBlockColliderContact(Collider *ownCollider, Collider *otherCollider) {
    ReactiveObject *other = (ReactiveObject *) otherCollider->mOwner;
    Block *block = (Block *) ownCollider->mOwner;
    if (other->mGroup == 1) {
        if (block->mPlayerColliderLatches[other->mOwnerSlot] != 0) {
            return;
        }
        if (block->mIsUpsideDown != 1) {
            block->mPlayerColliderLatches[other->mOwnerSlot] = 1;
            block->mHasColliderContact = 1;
            return;
        }
        block->mPlayerColliderLatches[other->mOwnerSlot] = 1;
        other->mVelocity.y = -0x3000;
    } else if (other->mGroup == WORLD_OBJECT_GROUP_REACTIVE_OBJECT) {
        u16 kindNumber = other->mKindNumber;
        if (kindNumber == PROCESS_KIND_MORAY_BIG) {
            return;
        }
        if (kindNumber == 0x4b) {
            return;
        }
        if (kindNumber == PROCESS_KIND_PUKUPUKU) {
            return;
        }
        if (kindNumber == 0x1d) {
            return;
        }
        if (kindNumber == 0x1e) {
            return;
        }
        if (block->mIsUpsideDown == 1) {
            other->mVelocity.y = -0x2000;
        } else {
            other->mVelocity.y = 0x2000;
        }
    }
}

void Block::StartTopPlayersJump() {
    if (mTopContactSlotPlayerOne != -1 && mPlayerColliderLatches[0] != 0) {
        (GetObjectBySlot(mTopContactSlotPlayerOne))->TryJumpWithSpeedIgnoreJumpKey(0x6000, 0, 1, 1, 0);
    }
    if (mTopContactSlotPlayerTwo != -1 && mPlayerColliderLatches[1] != 0) {
        (GetObjectBySlot(mTopContactSlotPlayerTwo))->TryJumpWithSpeedIgnoreJumpKey(0x6000, 0, 1, 1, 0);
    }
}

void Block::StartBumpOrFlip() {
    s32 bumpKind = 0;
    s8 contactSlot = -1;
    mStaysTileForm = 0;
    if (mBottomContactSlotPlayerOne != -1) {
        contactSlot = mBottomContactSlotPlayerOne;
        bumpKind = 1;
    }
    if (mBottomContactSlotPlayerTwo != -1) {
        contactSlot = mBottomContactSlotPlayerTwo;
        bumpKind = 1;
    }
    if (mTopContactSlotPlayerOne != -1) {
        contactSlot = mTopContactSlotPlayerOne;
        bumpKind = 2;
    }
    if (mTopContactSlotPlayerTwo != -1) {
        contactSlot = mTopContactSlotPlayerTwo;
        bumpKind = 2;
    }
    if (mSideContactSlotPlayerOne != -1) {
        contactSlot = mSideContactSlotPlayerOne;
        bumpKind = 1;
    }
    if (mSideContactSlotPlayerTwo != -1) {
        contactSlot = mSideContactSlotPlayerTwo;
        bumpKind = 1;
    }
    if ((mBounds.mContactFlags & 0x1000000) != 0) {
        if (bumpKind == 1) {
            if (mIsFlippable != 0) {
                mStaysTileForm = 1;
            }
            SetCurrentFunc(&gBlockBumpUpFuncEntry);
        } else if (bumpKind == 2) {
            if (mIsFlippable != 0) {
                mStaysTileForm = 1;
            }
            SetCurrentFunc(&gBlockBumpDownFuncEntry);
        }
        return;
    }
    if ((mBounds.mContactFlags & 0x10000000) == 0 && (mBounds.mContactFlags & BOUNDS_CONTACT_FLAG_BUMP_HIT) == 0) {
        return;
    }
    if (mIsFlippable != 0) {
        if (bumpKind == 1) {
            mIsUpsideDown = 1;
            mRotation.mAngleZ = -ANGLE_HALF_TURN;
            mCallbackTimer = 4;
            StartObjectForm(0x8000);
            SetCurrentFunc(&gBlockFallUntilContactFuncEntry);
            Vector emitterPos = mPos;
            emitterPos.y += 0x4000;
            if ((mBounds.mContactFlags & BOUNDS_CONTACT_FLAG_BUMP_HIT) != 0) {
                mBounds.RemoveFromList();
            } else {
                AddTransientToPool(22, &emitterPos, 0, 0, contactSlot, 2);
            }
        } else if (bumpKind == 2) {
            mIsUpsideDown = 0;
            mRotation.mAngleZ = 0;
            mCallbackTimer = 4;
            StartObjectForm(0);
            SetCurrentFunc(&gBlockFallUntilContactFuncEntry);
            if ((mBounds.mContactFlags & BOUNDS_CONTACT_FLAG_BUMP_HIT) != 0) {
                mBounds.RemoveFromList();
            } else {
                AddTransientToPool(22, &mPos, 0, 0, contactSlot, 3);
            }
        }
    } else if (bumpKind == 1) {
        SetCurrentFunc(&gBlockBumpUpFuncEntry);
        if ((mBounds.mContactFlags & BOUNDS_CONTACT_FLAG_BUMP_HIT) != 0) {
            mBounds.RemoveFromList();
        }
    } else if (bumpKind == 2) {
        SetCurrentFunc(&gBlockBumpDownFuncEntry);
        if ((mBounds.mContactFlags & BOUNDS_CONTACT_FLAG_BUMP_HIT) != 0) {
            mBounds.RemoveFromList();
        }
    }
}

s32 Block::ReactToHazard() {
    if (mHasGravity != 0) {
        mVelocity.y = 0x2000;
    }
}

BOOL Block::SetCurrentFunc(BlockFn *newFuncEntry) {
    if (mCurrentFuncEntry != newFuncEntry) {
        if (mCurrentFuncEntry != NULL) {
            mCurrentFuncStep = -1;
            (this->*(*mCurrentFuncEntry))();
        }
        mCurrentFuncEntry = newFuncEntry;
        mCurrentFuncStep = 0;
        (this->*(*mCurrentFuncEntry))();
    }
    return TRUE;
}

void Block::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFuncEntry == NULL) {
        SetCurrentFunc(&gBlockFallUntilContactFuncEntry);
    }
    (this->*(*mCurrentFuncEntry))();
}

void Block::SetupBounds() {
    mBoundsRecord.mLeft = -0x8000;
    mBoundsRecord.mRight = 0x8000;
    mBoundsRecord.mTop = 0x10000;
    mBoundsRecord.mBottom = 0;
    mBounds.InitFromRecord(this, &mBoundsRecord, 0, 0, &mBoundsScale);
    mBounds.AddToList();
}

void Block::EnterActivateStateAfterTwoContacts() {
    if (mHasPlayerContact != 0) {
        mContactFrames = mContactFrames + 1;
        if (mContactFrames >= 2) {
            SetCurrentFunc(&gBlockActivateFuncEntry);
        }
    } else {
        mContactFrames = 0;
    }
}

void Block::EnterActivateStateIfContact() {
    if (mHasPlayerContact == 0) {
        return;
    }
    SetCurrentFunc(&gBlockActivateFuncEntry);
}

void Block::AdvanceFall() {
    if (mIsUpsideDown != 0) {
        return;
    }
    if (mHasGravity == 0) {
        return;
    }
    AdvanceVelocityY();
    AdvancePositionByAngle();
    if (mMainTileContact.RefreshTopContactWithLine() != 0) {
        mVelocity.y = 0;
    }
}

BOOL Block::AdvanceFallUntilContact() {
    s8 step = mCurrentFuncStep;
    if (step == 0) {
        mCurrentFuncStep = step + 1;
        if (mHasGravity != 0) {
            mVerticalAcceleration = -0x300;
            mVelocity.x = 0;
            mVelocity.y = 0;
            mMainTileContact.SetBoundsFromObject(this, &gBlockZeroBoundsRecord, NULL, NULL, NULL);
        }
    } else if (step != -1) {
        u32 upsideDown = mIsUpsideDown;
        if (upsideDown == 0) {
            EnterActivateStateAfterTwoContacts();
            if (mHasGravity != 0) {
                AdvanceVelocityY();
                AdvancePositionByAngle();
                if (mMainTileContact.RefreshTopContactWithLine() != 0) {
                    mVelocity.y = 0;
                }
            }
        } else if (upsideDown == 1) {
            EnterActivateStateIfContact();
        }
    }
    return TRUE;
}

BOOL Block::AdvanceActivate() {
    s8 step = mCurrentFuncStep;
    if (step == 0) {
        mCurrentFuncStep = step + 1;
        mSequenceIndex = 1;
        mSequenceTimer = 2;
        StartSoundId(SE_OBJ_STEP_ON_SWITCH, &mPos);
        if (mIsUpsideDown == 0) {
            mBoundsRecord.mTop = 0x4000;
        } else if (mIsUpsideDown == 1) {
            mBoundsRecord.mBottom = 0xc000;
        }
        mBounds.InitFromRecord(this, &mBoundsRecord, 0, 0, &mBoundsScale);
        mContactFrames = 0;
    } else if (step != -1) {
        AdvanceFall();
        if (mSequenceTimer != 0) {
            mSequenceTimer -= 1;
        }
        if (mSequenceTimer == 0) {
            mSequenceIndex += 1;
            if (mSequenceIndex >= 2) {
                mSequenceIndex = 2;
            }
        }
        if (mSequenceIndex == 2) {
            u8 timerStarted = 0;
            if (mIsRepeatable == 0) {
                SetPointValue(mPointValuePos.mX, mPointValuePos.mY, 1);
            }
            Vector emitterPos = mPos;
            if (mIsUpsideDown == 1) {
                emitterPos.y += 0x8000;
                CreateEmitterAt(0xfe, &emitterPos);
                CreateEmitterAt(0x100, &emitterPos);
            } else {
                emitterPos.y += 0x8000;
                CreateEmitterAt(0xfd, &emitterPos);
                CreateEmitterAt(0xff, &emitterPos);
            }
            if (mGlobalTimerId != 0) {
                gGlobalTimerId = mGlobalTimerId;
                gGlobalTimerRemaining = mDurationTens * 10;
                if (mDurationTens == 0) {
                    gGlobalTimerCycle = 0xffff;
                } else {
                    timerStarted = 1;
                    gGlobalTimerCycle = 0;
                }
            }
            if (mFirstFlagHandle != 0) {
                if (mIsFlagInverted != 0) {
                    WriteFlagAndFlagTimer(mFlagIndex, (u8) mDurationTens, 0, 0, mHasTickSound);
                } else {
                    WriteFlagAndFlagTimer(mFlagIndex, (u8) mDurationTens, 1, 0, mHasTickSound);
                }
                if (mDurationTens != 0) {
                    timerStarted = 1;
                }
            }
            if ((gCourseSetupFlags & 0x40) != 0) {
                timerStarted = 0;
            }
            if (timerStarted != 0) {
                SetSoundRequest(0x12);
            }
            if (mDurationTens == 0) {
                SetCurrentFunc(&gBlockEndOrHideFuncEntry);
            } else if (mIsRepeatable == 0) {
                SetCurrentFunc(&gBlockEndOrHideFuncEntry);
            } else {
                SetCurrentFunc(&gBlockUntilTimerEndsFuncEntry);
            }
        }
    }
    return TRUE;
}

BOOL Block::AdvanceEndOrHide() {
    s8 step = mCurrentFuncStep;
    if (step == 0) {
        mCurrentFuncStep = step + 1;
        mFirstTimer = 8;
    } else if (step != -1) {
        AdvanceFall();
        if (mFirstTimer == 0) {
            if (mIsRepeatable != 0) {
                SetCurrentFunc(&gBlockHideUntilFlagClearFuncEntry);
            } else {
                RequestEndAndAdjustEntry(1);
            }
        }
    }
    return TRUE;
}

BOOL Block::AdvanceHideUntilFlagClear() {
    s8 step = mCurrentFuncStep;
    if (step == 0) {
        mCurrentFuncStep = step + 1;
        mVisible = 0;
        mCollider.RemoveFromColliderList();
        mBounds.RemoveFromList();
    } else if (step != -1) {
        if ((mFlagMask & gFlags) == 0) {
            RequestEndAndAdjustEntry(1);
        }
    }
    return TRUE;
}

BOOL Block::AdvanceUntilTimerEnds() {
    s8 step = mCurrentFuncStep;
    if (step == 0) {
        mCurrentFuncStep = step + 1;
        if (mHasGravity != 0) {
            mMainTileContact.SetBoundsFromObject(this, &gBlockZeroBoundsRecord, NULL, NULL, NULL);
        }
    } else if (step != -1) {
        AdvanceFall();
        u8 hasFlag = mFirstFlagHandle;
        if (hasFlag != 0) {
            if (mIsFlagInverted == 0) {
                if ((mFlagMask & gFlags) == 0) {
                    if (hasFlag != 0) {
                        WriteFlagAndFlagTimer(mFlagIndex, 0, 0, 0, 0);
                    }
                    SetCurrentFunc(&gBlockHoldThenResetFuncEntry);
                }
            } else {
                if ((mFlagMask & gFlags) != 0) {
                    if (hasFlag != 0) {
                        WriteFlagAndFlagTimer(mFlagIndex, 0, 1, 0, 0);
                    }
                    SetCurrentFunc(&gBlockHoldThenResetFuncEntry);
                }
            }
        } else {
            if (gGlobalTimerId == 0) {
                SetCurrentFunc(&gBlockHoldThenResetFuncEntry);
            }
        }
    }
    return TRUE;
}

BOOL Block::AdvanceHoldThenReset() {
    s8 step = mCurrentFuncStep;
    if (step == 0) {
        mCurrentFuncStep = step + 1;
        s32 holdIndex = mHoldIndex;
        if (holdIndex != 0) {
            mHoldTimer = gHoldTimerStartValues[holdIndex];
        } else {
            mCollider.AddToColliderList();
            mSequenceIndex = 1;
            mSequenceTimer = 2;
            mPlayerColliderLatches[0] = 0;
            mPlayerColliderLatches[1] = 0;
            mHoldTimer = 0;
        }
    } else if (step == -1) {
        mCollider.RemoveFromColliderList();
        SetupBounds();
    } else {
        AdvanceFall();
        if (mHoldTimer != 0) {
            mHoldTimer -= 1;
        }
        if (mHoldTimer == 1) {
            mCollider.AddToColliderList();
            mSequenceIndex = 1;
            mSequenceTimer = 2;
            mPlayerColliderLatches[0] = 0;
            mPlayerColliderLatches[1] = 0;
            mHoldTimer = 0;
        }
        if (mHoldTimer == 0) {
            StartTopPlayersJump();
            if (mHasColliderContact == 0) {
                if (mSequenceTimer != 0) {
                    mSequenceTimer -= 1;
                }
                if (mSequenceTimer == 0) {
                    mSequenceIndex = 0;
                }
                if (mSequenceIndex == 0) {
                    SetCurrentFunc(&gBlockFallUntilContactFuncEntry);
                }
            }
        }
    }
    return TRUE;
}

BOOL Block::AdvanceContactResponse() {
    s8 step = mCurrentFuncStep;
    if (step == 0) {
        mCurrentFuncStep = step + 1;
    } else if (step != -1) {
        StartBumpOrFlip();
    }
    return TRUE;
}

void Block::StartObjectForm(s32 heightOffset) {
    mIsTileForm = 0;
    if (mBumpDownward != 0) {
        mPos.x -= 0x1000;
    }
    SetupObjectForm();
    mBounds.AddToList();
    Vector emitterPos(mPos.x, mPos.y + 0x8000 + heightOffset, 0x200000);
    CreateEmitterAt(0x76, &emitterPos);
    CreateEmitterAt(0x77, &emitterPos);
    CreateEmitterAt(0x78, &emitterPos);
    StartSoundId(SE_OBJ_SWITCH_APP, &mPos);
}

BOOL Block::FinishBump() {
    if (mStaysTileForm != 0) {
        return SetCurrentFunc(&gBlockContactResponseFuncEntry);
    }
    gTileMapView->WriteTileValueFromTable((mPos.x - 0x8000) >> 12, -((mPos.y + 0x10000) >> 12), 1, 0);
    if (mBumpDownward != 0) {
        mPos.y -= 0x10000;
    } else {
        mPos.y += 0x10000;
    }
    mPrevPos.x = mPos.x;
    mPrevPos.y = mPos.y;
    mPrevPos.z = mPos.z;
    mUnk_5e6 = ComputeStateDrawFlags(0);
    StartObjectForm(0);
    mIsUpsideDown = 0;
    return SetCurrentFunc(&gBlockFallUntilGroundedFuncEntry);
}

BOOL Block::AdvanceBumpUp() {
    s8 step = mCurrentFuncStep;
    if (step == 0) {
        mVelocity.y = 0x2000;
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mBumpDownward = 0;
    } else if (step != -1) {
        mVelocity.y -= 0x480;
        if (mVelocity.y <= -0x2000) {
            mVelocity.y = -0x2000;
        }
        if (mVelocity.y > 0) {
            mTileImageScale.mX += 0xe0;
            if (mTileImageScale.mX >= 0x1480) {
                mTileImageScale.mX = 0x1480;
            }
        } else {
            mTileImageScale.mX -= 0xe0;
            if (mTileImageScale.mX <= 0x1000) {
                mTileImageScale.mX = 0x1000;
            }
        }
        mTileImageScale.mY = mTileImageScale.mX;
        AdvancePosByVelocity();
        if (mHomeY >= mPos.y) {
            mPos.y = mHomeY;
            mTileImageScale.mX = 0x1000;
            mTileImageScale.mY = 0x1000;
            FinishBump();
        }
    }
    return TRUE;
}

BOOL Block::AdvanceBumpDown() {
    s8 step = mCurrentFuncStep;
    if (step == 0) {
        mVelocity.y = -0x2000;
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mBumpDownward = 1;
    } else if (step != -1) {
        mVelocity.y += 0x480;
        if (mVelocity.y >= 0x2000) {
            mVelocity.y = 0x2000;
        }
        if (mVelocity.y < 0) {
            mTileImageScale.mX += 0xe0;
            if (mTileImageScale.mX >= 0x1480) {
                mTileImageScale.mX = 0x1480;
            }
        } else {
            mTileImageScale.mX -= 0xe0;
            if (mTileImageScale.mX <= 0x1000) {
                mTileImageScale.mX = 0x1000;
            }
        }
        mTileImageScale.mY = mTileImageScale.mX;
        AdvancePosByVelocity();
        if (mHomeY <= mPos.y) {
            mPos.y = mHomeY;
            mTileImageScale.mX = 0x1000;
            mTileImageScale.mY = 0x1000;
            FinishBump();
        }
    }
    return TRUE;
}

BOOL Block::AdvanceFallUntilGrounded() {
    s8 step = mCurrentFuncStep;
    if (step == 0) {
        mCurrentFuncStep = step + 1;
        mVelocity.x = 0;
        mVelocity.y = 0;
        mMainTileContact.SetBoundsFromObject(this, &gBlockZeroBoundsRecord, NULL, NULL, NULL);
    } else if (step != -1) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mIsUpsideDown == 0) {
            EnterActivateStateAfterTwoContacts();
        } else if (mIsUpsideDown == 1) {
            EnterActivateStateIfContact();
        }
        if (mMainTileContact.RefreshTopContactWithLine() != 0) {
            mVelocity.y = 0;
            SetCurrentFunc(&gBlockFallUntilContactFuncEntry);
        }
    }
    return TRUE;
}

void Block::SetupObjectForm() {
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mCenterOffset.x = 0;
    mCenterOffset.y = 0x8000;
    mCenterOffset.z = 0;
    mUnk_578 = 0x8000;
    mCollider.SetupCollider(this, &gBlockColliderParams, 0);
    mColliderOffsetX = 0;
    mColliderOffsetY = 0x8000;
    mColliderHalfWidth = 0x8000;
    mColliderHalfHeight = 0x8000;
    mCollider.mParams.mOffsetX = mColliderOffsetX;
    mCollider.mParams.mOffsetY = mColliderOffsetY;
    mCollider.mParams.mHalfWidth = mColliderHalfWidth;
    mCollider.mParams.mHalfHeight = mColliderHalfHeight;
    mBoundsScale.x = 0x1000;
    mBoundsScale.y = 0x1000;
    mBoundsScale.z = 0x1000;
    mBoundsRecord.mTopContactFunc = gBlockTopCallbackByOrientation[mIsUpsideDown];
    mBoundsRecord.mUndersideContactFunc = gBlockBottomCallbackByOrientation[mIsUpsideDown];
    mBoundsRecord.mSideContactFunc = NULL;
    SetupBounds();
}

void Block::SetupTileForm() {
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mBoundsScale.x = 0x1000;
    mBoundsScale.y = 0x1000;
    mBoundsScale.z = 0x1000;
    mBoundsRecord.mLeft = -0x8000;
    mBoundsRecord.mTop = 0x10000;
    mBoundsRecord.mRight = 0x8000;
    mBoundsRecord.mBottom = 0;
    mBoundsRecord.mTopContactFunc = ResolveBlockTopContact;
    mBoundsRecord.mUndersideContactFunc = (BoundsContactFn) ResolveBlockBottomContact;
    mBoundsRecord.mSideContactFunc = (BoundsContactFn) ResolveBlockSideContact;
    mBounds.InitFromRecord(this, &mBoundsRecord, 0, 0, &mBoundsScale);
    mBounds.mTileValue = TILE_VALUE_STRIKE_ALLOWED;
    mBounds.AddToList();
}

BOOL Block::TryEnterStartState() {
    if (mIsFlagInverted == 0) {
        if ((gCreationFlagMask & gFlags) != 0) {
            if (mDurationTens == 0) {
                return FALSE;
            }
            mSequenceIndex = 2;
            SetCurrentFunc(&gBlockUntilTimerEndsFuncEntry);
        } else {
            SetCurrentFunc(&gBlockFallUntilContactFuncEntry);
        }
    } else {
        s32 flagsAreClear = 0;
        if (gFlags == 0) {
            flagsAreClear = 1;
        }
        if ((gCreationFlagMask & flagsAreClear) != 0) {
            if (mDurationTens == 0) {
                return FALSE;
            }
            mSequenceIndex = 2;
            SetCurrentFunc(&gBlockUntilTimerEndsFuncEntry);
        } else {
            SetCurrentFunc(&gBlockFallUntilContactFuncEntry);
        }
    }
    return TRUE;
}

BOOL Block::StartContactResponse() {
    gTileMapView->WriteTileValueFromTable((mPos.x - 0x8000) >> 12, -((mPos.y + 0x10000) >> 12), 0, 0);
    SetCurrentFunc(&gBlockContactResponseFuncEntry);
    return TRUE;
}

s32 Block::TryInitOnCreate() {
    mKind = BLOCK_KIND_BLOCK;
    mGlobalTimerId = 0;
    mSequenceRow = 2;
    u16 kindNumber = mKindNumber;
    if (kindNumber == 0xf4) {
        mKind = BLOCK_KIND_BLUE_SWITCH;
        mGlobalTimerId = 1;
        mSequenceRow = 0;
    } else if (kindNumber == 0xf6) {
        mKind = BLOCK_KIND_RED_SWITCH;
        mGlobalTimerId = 2;
        mSequenceRow = 1;
    } else if (kindNumber == 0xf3) {
        mKind = BLOCK_KIND_TILE_BLOCK;
    } else if (kindNumber == 0xf5) {
        mKind = BLOCK_KIND_BLUE_TILE_SWITCH;
        mGlobalTimerId = 1;
        mSequenceRow = 0;
    } else if (kindNumber == 0xf7) {
        mKind = BLOCK_KIND_RED_TILE_SWITCH;
        mGlobalTimerId = 2;
        mSequenceRow = 1;
    }
    mIsTileKind = 0;
    mIsTileForm = 0;
    if (mKind >= BLOCK_KIND_TILE_BLOCK) {
        mIsTileKind = 1;
        mIsTileForm = 1;
        mTileImageScale.mX = 0x1000;
        mTileImageScale.mY = 0x1000;
        mHasBottomContact = 0;
        mTopContactSlotPlayerOne = -1;
        mTopContactSlotPlayerTwo = -1;
        mBottomContactSlotPlayerOne = -1;
        mBottomContactSlotPlayerTwo = -1;
        mSideContactSlotPlayerOne = -1;
        mSideContactSlotPlayerTwo = -1;
        mIsUpsideDown = 0;
    }
    mPointValuePos.mX = mPos.x;
    mPointValuePos.mY = mPos.y;
    u32 params = mCreationParam;
    mIsUpsideDown = params & 0xf;
    if (mIsUpsideDown >= 2) {
        mIsUpsideDown = 1;
    }
    mIsFlippable = params & 0xf;
    mUnk_584 = 0;
    u32 halfCellShift = (params >> 4) & 0xf;
    mHoldIndex = 0;
    mIsRepeatable = (params >> 8) & 0xf;
    mIsFlagInverted = (params >> 12) & 0xf;
    mHasGravity = (params >> 28) & 0xf;
    mDurationTens = 0x36;
    mIsPermanent = (params >> 20) & 0xf;
    if (mGlobalTimerId == 0) {
        mHoldIndex = (params >> 24) & 7;
    } else if (mGlobalTimerId == 2) {
        if (((params >> 24) & 0xf) != 0) {
            mGlobalTimerId = 4;
        }
    }
    if (mIsPermanent != 0) {
        mDurationTens = 0;
    }
    if (mKind < BLOCK_KIND_TILE_BLOCK) {
        if (halfCellShift != 0) {
            mPos.x += 0x8000;
        }
    }
    u8 alreadyUsed = 0;
    mContactFrames = 0;
    mHasPlayerContact = 0;
    mPlayerColliderLatches[0] = 0;
    mPlayerColliderLatches[1] = 0;
    mCallbackTimer = 0;
    mPendingReactions = 1;
    mUnk_5e1 = 0;
    mSequenceIndex = 0;
    mSequenceTimer = 0;
    mHasColliderContact = 0;
    if (mIsRepeatable == 0) {
        if (mIsTileKind != 0) {
            if (GetPointValue(mPointValuePos.mX, mPointValuePos.mY) != 0) {
                alreadyUsed++;
            } else if (gCreationFlagHandles.mFlagHandleBytes[0] != 0) {
                if ((gFlags & ((u64) 1 << (gCreationFlagHandles.mFlagHandleBytes[0] - 1))) != 0) {
                    alreadyUsed++;
                }
            }
            if (alreadyUsed != 0) {
                gTileMapView->WriteTileValueFromTable((mPos.x - 0x8000) >> 12, -((mPos.y + 0x10000) >> 12), 1, 0);
                return FALSE;
            }
        } else if (mKind == BLOCK_KIND_BLUE_SWITCH) {
            if (GetPointValue(mPointValuePos.mX, mPointValuePos.mY) != 0) {
                *gLastEntryFlagsPointer |= 1;
                return alreadyUsed;
            }
        }
    }
    if (mGlobalTimerId == 0) {
        if (mIsPermanent != 0) {
            mHasTickSound = 0;
        } else {
            mHasTickSound = 1;
        }
    } else {
        mHasTickSound = 0;
    }
    if (mIsTileKind == 0) {
        if (mIsUpsideDown != 1) {
            mPos.y -= 0x1000;
        } else {
            mRotation.mAngleZ = -ANGLE_HALF_TURN;
            mPos.x -= 0x1000;
            mPos.y += 0x1000;
        }
    }
    if (gCreationFlagHandles.mFlagHandleBytes[0] != 0) {
        mFlagIndex = gCreationFlagHandles.mFlagHandleBytes[0] - 1;
    } else {
        mFlagIndex = 0;
    }
    if (gCreationFlagHandles.mFlagHandleBytes[1] != 0) {
        gCreationFlagMask &= ~((u64) 1 << (gCreationFlagHandles.mFlagHandleBytes[1] - 1));
    }
    if (mIsTileKind == 0) {
        mUnk_5e6 = ComputeStateDrawFlags(0);
        SetupObjectForm();
        mBounds.AddToList();
        return TryEnterStartState();
    }
    mUnk_5e6 = 0x20;
    mHomeY = mPos.y;
    SetupTileForm();
    StartContactResponse();
    return TRUE;
}

BOOL Block::AdvanceNormalState() {
    if (mCallbackTimer != 0) {
        mCallbackTimer -= 1;
    }
    if (mIsTileForm != 0) {
        AdvanceCurrentFuncOrDefault();
        mBounds.RefreshBounds();
        mHasBottomContact = 0;
        mBottomContactSlotPlayerOne = -1;
        mBottomContactSlotPlayerTwo = -1;
        mSideContactSlotPlayerOne = -1;
        mSideContactSlotPlayerTwo = -1;
        mUnk_5e1 = 0;
    } else {
        u8 isActive = 1;
        if (mSecondFlagHandle != 0) {
            mBounds.RemoveFromList();
            if ((gFlags & ((u64) 1 << (mSecondFlagHandle - 1))) == 0) {
                isActive = 0;
                mVisible = 0;
            } else {
                mVisible = 1;
                mBounds.AddToList();
            }
        }
        if (isActive != 0) {
            AdvanceCurrentFuncOrDefault();
            mBounds.RefreshBounds();
        }
        if (mCurrentFuncEntry == &gBlockFallUntilContactFuncEntry) {
            RequestEndIfOutOfBounds(0);
        }
        mHasPlayerContact = 0;
    }
    mTopContactSlotPlayerOne = -1;
    mTopContactSlotPlayerTwo = -1;
    mHasColliderContact = 0;
    return TRUE;
}

s32 Block::DrawObject() {
    if (mIsTileForm != 0) {
        AddMainOamEntriesScrolled(gFileTableSlot9Tables5[gBlockTileImageIndices[gHoldFrameIndex]], mPos.x,
                                  mPos.y + mTileImageScale.mY * 8, 0x10, 0, 0, (&mTileImageScale), 0, NULL, 0);
    } else {
        RotationCenter rotationCenter;
        Rotation rotation = mRotation;
        PlaneVector imageScale(0x1000, 0x1000);
        rotationCenter.mCenterX = 0;
        rotationCenter.mCenterY = -8;
        AddMainOamEntriesScrolled(
            gImageIndexOamEntries[gBlockSequenceImageIndices[(mSequenceRow << 2) + mSequenceIndex]], mPos.x, mPos.y,
            0x10, 0, 0, (&imageScale), rotation.mAngleZ, &rotationCenter, 0);
    }
    return TRUE;
}

s32 Block::Release() {
    mBounds.RemoveFromList();
    return TRUE;
}
