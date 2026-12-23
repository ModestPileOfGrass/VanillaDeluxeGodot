#include "ov123/child_block.h"
#include "types.h"
#include "ov010/content_object_value_tables.h"
#include "ov010/content_object.h"
#include "main/main_oam_entries.h"
#include "main/sound_requests.h"
#include "ov010/content_block.h"
#include "ov010/bumping_block.h"
#include "ov000/reactive_object.h"
#include "ov000/tile_contact_find.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/file_slot.h"
#include "ov000/course_scene.h"
#include "ov000/sub_screen.h"
#include "ov010/common.h"
#include "main/second_startup_screen.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "main/model_render.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "ov000/sub_screen_panel.h"
#include "ov000/sub_screen_panel_entries.h"
#include "main/save_blocks.h"
#include "main/remembered_game_state.h"
#include "autoload_2/vector_arithmetic.h"
#include "neighbor_slope_rules.h"
#include "ov123/common.h"
#include "ov123/child_block_parent.h"
#include "ov010/slot_player.h"
#include "main/common.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "ov011/common.h"
#include "main/display_and_geometry_init.h"
#include "timing.h"
#include "main/sound_ids.h"

struct ChildBlockStartup {
    ChildBlockStartup();
};

ChildBlockFn gChildBlockOnParentFlagsFuncEntry = &ChildBlock::AdvanceOnParentFlags;
ChildBlockFn gChildBlockNoContactsFuncEntry;
ChildBlockFn gChildBlockUntilParentFlagFuncEntry = &ChildBlock::AdvanceUntilParentFlag;
ChildBlockFn gChildBlockBumpUpFuncEntry = &ChildBlock::AdvanceBumpUp;
ChildBlockFn gChildBlockBumpDownFuncEntry;
ChildBlockFn gChildBlockHopAndSignalFuncEntry = &ChildBlock::AdvanceHopAndSignal;
ChildBlockFn gChildBlockCycleUntilBumpFuncEntry = &ChildBlock::AdvanceCycleUntilBump;
ProcessKindRecord gChildBlockRecord = {{CreateChildBlock, 0x108, 0xb9}, 0};
inline ChildBlockStartup::ChildBlockStartup() {
    gChildBlockMarkOnBumpFuncEntry = &ChildBlock::AdvanceMarkOnBump;
    gChildBlockBumpDownFuncEntry = &ChildBlock::AdvanceBumpDown;
    gChildBlockNoContactsFuncEntry = &ChildBlock::AdvanceNoContacts;
}
const u8 gChildBlockPlainImageIndices[8] = {21, 22, 23, 24, 25, 0, 0, 0};
ChildBlockFn gChildBlockMarkOnBumpFuncEntry;
const u8 gChildBlockAboveImageIndices[4] = {28, 28, 28, 28};
const u8 gChildBlockQuarterImageIndices[4] = {0, 2, 3, 4};

Process *CreateChildBlock(void) {
    return new ChildBlock();
}

BOOL ChildBlock::SetCurrentFunc(ChildBlockFn *newFuncEntry) {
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

void ChildBlock::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFuncEntry == NULL) {
        SetCurrentFunc(&gChildBlockOnParentFlagsFuncEntry);
    }
    (this->*(*mCurrentFuncEntry))();
}

BOOL ChildBlock::TryStartBump() {
    BOOL isStarted = FALSE;
    u32 slotIndex = 0;
    if (mContactKind == 1) {
        SetCurrentFunc(&gChildBlockBumpUpFuncEntry);
        if (mStrikerSlots[1] != -1) {
            slotIndex = 1;
        }
        isStarted = TRUE;
    }
    if (mContactKind == BUMPING_BLOCK_CONTACT_GROUND_POUND_DIVE) {
        SetCurrentFunc(&gChildBlockBumpDownFuncEntry);
        if (mContactSlots[1] != -1) {
            slotIndex = 1;
        }
        isStarted = TRUE;
    }
    if (isStarted == FALSE) {
        return FALSE;
    }
    SlotPlayer *slotPlayer = GetObjectBySlot(slotIndex);
    mSide = ((mPos.x - slotPlayer->mPos.x) & 0x80000000) >> 31;
    return TRUE;
}

BOOL ChildBlock::KnockBackContactSlotsOnStrike() {
    if (mContactKind == 1) {
        KnockBackContactSlots();
    }
    return FALSE;
}

void ChildBlock::CreateChildEmittersObjectAndSound(u8 paramLow) {
    u32 objectParam = paramLow | (mChildIndex << 8);
    Vector objectPos(mPos);
    Vector emitterPos(mPos);
    emitterPos.y += 0x18000;
    CreateEmitterAt(0x76, &emitterPos);
    CreateEmitterAt(0x77, &emitterPos);
    CreateEmitterAt(0x78, &emitterPos);
    CreateWithStartValues(PROCESS_KIND_CONTENT_CHILD, objectParam, &objectPos, NULL, NULL, NULL);
    StartSoundId(SE_OBJ_ITEM_APPEAR, &mPos);
}

void ChildBlock::CreateTripleEmittersObjectAndSound(u8 paramLow) {
    Vector objectPos(mPos);
    Vector emitterPos(mPos);
    emitterPos.y += 0x18000;
    CreateEmitterAt(0x76, &emitterPos);
    CreateEmitterAt(0x77, &emitterPos);
    CreateEmitterAt(0x78, &emitterPos);
    CreateWithStartValues(PROCESS_KIND_CONTENT_CHILD, paramLow | 0x30, &objectPos, NULL, NULL, NULL);
    StartSoundId(SE_OBJ_ITEM_APPEAR, &mPos);
}

void ChildBlock::MarkChildInParentAndCreateObject(u8 unused) {
    ChildBlockParent *parent = mParent;
    if (parent == NULL) {
        return;
    }
    u32 previousMask = parent->mChildMask;
    parent->mChildMask = previousMask | (1 << mChildIndex);
    parent = mParent;
    u8 childIndex = mChildIndex;
    if (childIndex == parent->mSecondSpecialIndex) {
        if (previousMask != 0) {
            CreateChildEmittersObjectAndSound(4);
            mParent->mIsFinished = 1;
        } else {
            parent->mIsSecondRepickRequested = 1;
            CreateChildEmittersObjectAndSound(1);
        }
    } else if (childIndex == parent->mFirstSpecialIndex) {
        CreateChildEmittersObjectAndSound(2);
    } else if (childIndex == parent->mThirdSpecialIndex) {
        if (previousMask != 0) {
            CreateChildEmittersObjectAndSound(3);
        } else {
            parent->mIsThirdRepickRequested = 1;
            CreateChildEmittersObjectAndSound(1);
        }
    } else {
        CreateChildEmittersObjectAndSound(1);
    }
}

BOOL ChildBlock::AdvanceOnParentFlags() {
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != -1) {
        if (mStep == 0) {
            Process *parentProcess = FindNextObjectOfKind(0x86, NULL);
            if (parentProcess != NULL) {
                mParent = (ChildBlockParent *) parentProcess;
                mParent->mChildHomeX[mChildIndex] = mHomePos.x;
                mParent->mChildHomeY[mChildIndex] = mHomePos.y;
                mStep = 1;
            }
        } else if (mStep == 1) {
            if ((1 << mChildIndex) & mParent->mChildDropDoneMask) {
                mStep = 2;
                mIsAlternateImage = FALSE;
                mTargetX = mParent->mChildHomeX[2] + 0x10000;
            }
        } else if (mStep == 2) {
            mBumpScale.mX += 0x100;
            if (mBumpScale.mX >= 0x1400) {
                mBumpScale.mX = 0x1400;
                mStep = 3;
            }
            mBumpScale.mY = mBumpScale.mX;
        } else if (mStep == 3) {
            mBumpScale.mX -= 0x100;
            if (mBumpScale.mX <= 0x1000) {
                mBumpScale.mX = 0x1000;
                mStep = 4;
            }
            mBumpScale.mY = mBumpScale.mX;
        } else if (mStep == 4) {
            if (mParent->mIsGatherStarted != 0) {
                mStep = 5;
            }
        } else if (mStep == 5) {
            Vector velocityToTarget(mTargetX - mPos.x, 0, 0);
            velocityToTarget = NormalizeUnlessZero(velocityToTarget);
            velocityToTarget.MultiplyInPlace(0x4000);
            mVelocity.x = velocityToTarget.x;
            mVelocity.y = 0;
            mVelocity.z = 0;
            AdvancePositionByAngle();
            s32 targetDistance = mTargetX - mPos.x;
            if (targetDistance < 0) {
                targetDistance = -targetDistance;
            }
            if (targetDistance <= 0x4000) {
                mPos.x = mTargetX;
                mStep = 6;
            }
        } else if (mStep == 6) {
            if (mParent->mIsSpreadStarted != 0) {
                mStep = 7;
            }
        } else if (mStep == 7) {
            Vector velocityToHome(mHomePos.x - mPos.x, 0, 0);
            velocityToHome = NormalizeUnlessZero(velocityToHome);
            velocityToHome.MultiplyInPlace(0x4000);
            mVelocity.x = velocityToHome.x;
            mVelocity.y = 0;
            mVelocity.z = 0;
            AdvancePositionByAngle();
            s32 homeDistance = mHomePos.x - mPos.x;
            if (homeDistance < 0) {
                homeDistance = -homeDistance;
            }
            if (homeDistance <= 0x4000) {
                mPos.x = mHomePos.x;
                mStep = 8;
            }
        } else if (mStep == 8) {
            if (mParent->mIsBumpReady != 0) {
                mVelocity.x = 0;
                SetCurrentFunc(&gChildBlockUntilParentFlagFuncEntry);
                mBounds.AddToList();
            }
        }
    }
    return TRUE;
}

BOOL ChildBlock::AdvanceUntilParentFlag() {
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != -1) {
        ChildBlockParent *parent = mParent;
        if (parent->mIsFinished != 0) {
            parent->mChildMask |= 1 << mChildIndex;
            Vector unusedPos(mPos);
            unusedPos.y += 0x8000;
            SetCurrentFunc(&gChildBlockNoContactsFuncEntry);
        } else {
            TryStartBump();
        }
    }
    return TRUE;
}

BOOL ChildBlock::AdvanceHopAndSignal() {
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mTargetVelocity.x = 0;
        mTargetVelocity.y = -0x4000;
        mTargetVelocity.z = 0;
        mVelocity.x = -0x2900;
        mVelocity.y = 0x7000;
        mVelocity.z = 0;
        mVerticalAcceleration = -0x600;
        StartSoundId(SE_OBJ_BLOCK_SET, &mPos);
    } else if (mCurrentFuncStep != -1) {
        if (mStep == 0) {
            AdvanceVelocityY();
            AdvancePositionByAngle();
            if (mVelocity.y < 0 && mPos.y <= mHomePosY) {
                mPos.y = mHomePosY;
                mBounds.AddToList();
                mStep = 1;
            }
        } else if (mStep == 1) {
            mBumpScale.mX += 0x200;
            if (mBumpScale.mX >= 0x1400) {
                mBumpScale.mX = 0x1400;
                mStep = 2;
            }
            mBumpScale.mY = mBumpScale.mX;
        } else if (mStep == 2) {
            mBumpScale.mX -= 0x200;
            if (mBumpScale.mX <= 0x1000) {
                mBumpScale.mX = 0x1000;
                mStep = 3;
            }
            mBumpScale.mY = mBumpScale.mX;
        } else if (mStep == 3) {
            Process *parentProcess = FindNextObjectOfKind(0x86, NULL);
            if (parentProcess != NULL) {
                mParent = (ChildBlockParent *) parentProcess;
                mStep = 4;
                if (mKind == 1) {
                    mWaitTimer = FRAMES_PER_SECOND;
                } else {
                    mWaitTimer = 10;
                }
            }
        } else if (mStep == 4) {
            if (mWaitTimer != 0) {
                mWaitTimer--;
            }
            if (mWaitTimer == 0) {
                mParent->mIsBumpReady = 1;
                SetCurrentFunc(&gChildBlockCycleUntilBumpFuncEntry);
            }
        }
    }
    return TRUE;
}

BOOL ChildBlock::AdvanceCycleUntilBump() {
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mVelocity.x = 0;
        mWaitTimer = 0;
    } else if (mCurrentFuncStep != -1) {
        if (TryStartBump()) {
            mUnk_4d3 = 8;
            SetCurrentCourseFirstEntryFlags();
            GetObjectBySlot(gCurrentSlot)->mStatusFlags |= PLAYER_FLAG_NO_DOOR_ENTRY;
        }
        if (mWaitTimer != 0) {
            mWaitTimer--;
        }
        if (mWaitTimer == 0) {
            mWaitTimer = 9;
            mCycleImageIndex = (mCycleImageIndex + 1) & 3;
            if (mKind == 1) {
                StartSoundId(SE_OBJ_ITEM_SLOT, &mPos);
            }
        }
    }
    return TRUE;
}

BOOL ChildBlock::AdvanceMarkOnBump() {
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != -1) {
        if (mStep == 0) {
            Process *parentProcess = FindNextObjectOfKind(0x86, NULL);
            if (parentProcess != NULL) {
                mParent = (ChildBlockParent *) parentProcess;
                mStep = 1;
                if (mHasCollider != 0) {
                    mBounds.AddToList();
                }
                u8 childIndex = mChildIndex;
                s32 savedIndex = gSaveCache.mUnk_38;
                if (savedIndex >= 5) {
                    savedIndex = 0;
                }
                if (childIndex == savedIndex) {
                    mParent->mChildMask |= 1 << childIndex;
                }
            }
        } else if (TryStartBump()) {
            if (mAboveImageHandle != 0) {
                s32 clampedDifference = ComputeTotalsDifference();
                u8 aboveImageHandle = mAboveImageHandle;
                if (aboveImageHandle == 1) {
                    if (clampedDifference - 20 < 0) {
                        mPendingCode = 1;
                        return TRUE;
                    }
                    mPendingCode = 2;
                    return TRUE;
                } else if (aboveImageHandle == 2) {
                    if (clampedDifference - 20 < 0) {
                        mPendingCode = 1;
                        return TRUE;
                    }
                    mPendingCode = 3;
                    return TRUE;
                } else if (aboveImageHandle == 3) {
                    if (clampedDifference - 20 < 0) {
                        mPendingCode = 1;
                        return TRUE;
                    }
                    mPendingCode = 4;
                    return TRUE;
                } else {
                    if (clampedDifference - 20 < 0) {
                        mPendingCode = 1;
                        return TRUE;
                    }
                    mPendingCode = 5;
                    return TRUE;
                }
            } else {
                mParent->mChildMask = 0;
                mParent->mChildMask |= 1 << mChildIndex;
                mIsAlternateImage = TRUE;
                gSubBg3ScreenIndex = mChildIndex | 0x80;
            }
        } else if (((1 << mChildIndex) & mParent->mChildMask) == 0) {
            mIsAlternateImage = FALSE;
        }
    }
    return TRUE;
}

void ChildBlock::ProcessPendingChoiceAndCode() {
    if (mKind != 3) {
        return;
    }
    if (mPendingChoice != 0 && gMenuChoiceAccepted != 0) {
        if (mPendingChoice == 1) {
            gSaveCache.mProgressFlags |= PROGRESS_FLAG_CHILD_BLOCK_FIRST;
            gSaveCache.mFirstLowBitTotal -= 20;
        } else if (mPendingChoice == 2) {
            gSaveCache.mProgressFlags |= PROGRESS_FLAG_CHILD_BLOCK_SECOND;
            gSaveCache.mFirstLowBitTotal -= 20;
        } else if (mPendingChoice == 3) {
            gSaveCache.mProgressFlags |= PROGRESS_FLAG_CHILD_BLOCK_THIRD;
            gSaveCache.mFirstLowBitTotal -= 20;
        } else {
            gSaveCache.mProgressFlags |= PROGRESS_FLAG_CHILD_BLOCK_FOURTH;
            gSaveCache.mFirstLowBitTotal -= 20;
        }
        mPendingChoice = 0;
        mAboveImageHandle = 0;
        mParent->mChildMask = 0;
        mParent->mChildMask |= 1 << mChildIndex;
        mIsAlternateImage = TRUE;
        gSubBg3ScreenIndex = mChildIndex | 0x80;
        gSceneStateFlags |= 0x10;
    }
    if (mPendingCode == 0) {
        return;
    }
    if (mPendingCode == 1) {
        OpenMenuPageAndWriteNumber(0, 0);
        mPendingCode = 0;
    } else if (mPendingCode == 2) {
        OpenMenuPageAndWriteNumber(0, 1);
        mPendingChoice = 1;
        mPendingCode = 0;
    } else if (mPendingCode == 3) {
        OpenMenuPageAndWriteNumber(1, 1);
        mPendingChoice = 2;
        mPendingCode = 0;
    } else if (mPendingCode == 4) {
        OpenMenuPageAndWriteNumber(2, 1);
        mPendingChoice = 3;
        mPendingCode = 0;
    } else if (mPendingCode == 5) {
        OpenMenuPageAndWriteNumber(3, 1);
        mPendingChoice = 4;
        mPendingCode = 0;
    }
}

BOOL ChildBlock::AdvanceBumpUp() {
    if (mCurrentFuncStep == 0) {
        mVelocity.y = 0x2000;
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mPendingChoice = 0;
    } else if (mCurrentFuncStep != -1) {
        mVelocity.y -= 0x480;
        if (mVelocity.y <= -0x2000) {
            mVelocity.y = -0x2000;
        }
        if (mVelocity.y > 0) {
            mBumpScale.mX += 0xe0;
            if (mBumpScale.mX >= 0x1480) {
                mBumpScale.mX = 0x1480;
            }
        } else {
            ProcessPendingChoiceAndCode();
            mBumpScale.mX -= 0xe0;
            if (mBumpScale.mX <= 0x1000) {
                mBumpScale.mX = 0x1000;
            }
        }
        mBumpScale.mY = mBumpScale.mX;
        AdvancePosByVelocity();
        KnockBackContactSlotsOnStrike();
        if (mHomePosY >= mPos.y) {
            mPos.y = mHomePosY;
            mBumpScale.mX = 0x1000;
            mBumpScale.mY = 0x1000;
            mUnk_4da = 0;
            if (mKind == 0) {
                SetCurrentFunc(&gChildBlockNoContactsFuncEntry);
                MarkChildInParentAndCreateObject(0);
            } else if (mKind == 1) {
                SetCurrentFunc(&gChildBlockNoContactsFuncEntry);
                CreateTripleEmittersObjectAndSound(mCycleImageIndex + 5);
            } else if (mKind == 2) {
                SetCurrentFunc(&gChildBlockNoContactsFuncEntry);
                CreateTripleEmittersObjectAndSound(9);
            } else {
                SetCurrentFunc(&gChildBlockMarkOnBumpFuncEntry);
            }
        }
    }
    return TRUE;
}

BOOL ChildBlock::AdvanceBumpDown() {
    if (mCurrentFuncStep == 0) {
        mVelocity.y = -0x2000;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != -1) {
        mVelocity.y += 0x480;
        if (mVelocity.y >= 0x2000) {
            mVelocity.y = 0x2000;
        }
        if (mVelocity.y < 0) {
            mBumpScale.mX += 0xe0;
            if (mBumpScale.mX >= 0x1480) {
                mBumpScale.mX = 0x1480;
            }
        } else {
            ProcessPendingChoiceAndCode();
            mBumpScale.mX -= 0xe0;
            if (mBumpScale.mX <= 0x1000) {
                mBumpScale.mX = 0x1000;
            }
        }
        mBumpScale.mY = mBumpScale.mX;
        AdvancePosByVelocity();
        if (mHomePosY <= mPos.y) {
            mPos.y = mHomePosY;
            mBumpScale.mX = 0x1000;
            mBumpScale.mY = 0x1000;
            mUnk_4da = 2;
            if (mKind == 0) {
                SetCurrentFunc(&gChildBlockNoContactsFuncEntry);
                MarkChildInParentAndCreateObject(2);
            } else if (mKind == 1) {
                SetCurrentFunc(&gChildBlockNoContactsFuncEntry);
                CreateTripleEmittersObjectAndSound(mCycleImageIndex + 5);
            } else if (mKind == 2) {
                SetCurrentFunc(&gChildBlockNoContactsFuncEntry);
                CreateTripleEmittersObjectAndSound(9);
            } else {
                SetCurrentFunc(&gChildBlockMarkOnBumpFuncEntry);
            }
        }
    }
    return TRUE;
}

BOOL ChildBlock::AdvanceNoContacts() {
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mIsAlternateImage = TRUE;
        mBoundsRecord.mTopContactFunc = NULL;
        mBoundsRecord.mUndersideContactFunc = NULL;
        mBounds.InitFromRecord(this, &mBoundsRecord, 0, 0, &mBoundsScale);
    }
    return TRUE;
}

static ChildBlockStartup sChildBlockStartup;

s32 ChildBlock::TryInitOnCreate() {
    u32 creationValue = mCreationParam;
    mChildIndex = creationValue & 0xf;
    mKind = (creationValue >> 16) & 0xf;
    if ((creationValue >> 28) & 1) {
        mKind = 3;
    }
    mChainCount = 1;
    mPos.x += 0x8000;
    mPos.y -= 0x10000;
    mHomePosY = mPos.y;
    if ((creationValue >> 4) & 1) {
        mPos.x += 0x8000;
    }
    mHomePos.x = mPos.x;
    mHomePos.y = mPos.y;
    mHomePos.z = mPos.z;
    ResetBumpState();
    if (mKind == 0) {
        SetCurrentFunc(&gChildBlockOnParentFlagsFuncEntry);
        mIsAlternateImage = TRUE;
    } else if (mKind == 3) {
        s32 savedIndex = gSaveCache.mUnk_38;
        if (savedIndex >= 5) {
            savedIndex = 0;
        }
        mIsAlternateImage = FALSE;
        mAboveImageHandle = 0;
        mHasCollider = TRUE;
        if (mChildIndex == savedIndex) {
            mIsAlternateImage = TRUE;
        }
        if (mChildIndex == 1) {
            if ((gSaveCache.mProgressFlags & PROGRESS_FLAG_CHILD_BLOCK_FIRST) == 0) {
                mAboveImageHandle = 1;
            }
        } else if (mChildIndex == 2) {
            if ((gSaveCache.mProgressFlags & PROGRESS_FLAG_CHILD_BLOCK_SECOND) == 0) {
                mAboveImageHandle = 2;
            }
        } else if (mChildIndex == 3) {
            if ((gSaveCache.mProgressFlags & PROGRESS_FLAG_CHILD_BLOCK_THIRD) == 0) {
                mAboveImageHandle = 3;
            }
        } else if (mChildIndex == 4) {
            u32 flagsCopy = gSaveCache.mProgressFlags;
            if ((flagsCopy & PROGRESS_FLAG_SECOND_REQUIRED_HIGH_SET) == 0) {
                mHasCollider = FALSE;
            } else if ((flagsCopy & PROGRESS_FLAG_CHILD_BLOCK_FOURTH) == 0) {
                mAboveImageHandle = 4;
            }
        }
        SetCurrentFunc(&gChildBlockMarkOnBumpFuncEntry);
    } else {
        mHomePosY = (mHomePosY + 0x20000) & -0x10000;
        SetCurrentFunc(&gChildBlockHopAndSignalFuncEntry);
        mIsAlternateImage = FALSE;
    }
    mStep = 0;
    mUnk_4d8 = 0;
    mUnk_4da = 0;
    mSide = 0;
    mCycleImageIndex = 0;
    mUnk_4d3 = 0;
    mParent = NULL;
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mBoundsScale.x = mScale.x;
    mBoundsScale.y = mScale.y;
    mBoundsScale.z = mScale.z;
    mBoundsRecord.mTopContactFunc = BumpingBlock::RecordContactSlotAndStrikeObject;
    mBoundsRecord.mUndersideContactFunc = (BoundsContactFn) BumpingBlock::RecordStrikerSlotAndStartBump;
    mBoundsRecord.mSideContactFunc = NULL;
    if (mKind == 0) {
        mBoundsRecord.mLeft = -0x8000;
        mBoundsRecord.mTop = 0x10000;
        mBoundsRecord.mRight = 0x8000;
        mBoundsRecord.mBottom = 0;
    } else if (mKind == 3) {
        mBoundsRecord.mLeft = -0x10000;
        mBoundsRecord.mTop = 0x19000;
        mBoundsRecord.mRight = 0x10000;
        mBoundsRecord.mBottom = -0xa000;
    } else {
        mBoundsRecord.mLeft = -0x14000;
        mBoundsRecord.mTop = 0x1a000;
        mBoundsRecord.mRight = 0x14000;
        mBoundsRecord.mBottom = -0xa000;
    }
    mBounds.InitFromRecord(this, &mBoundsRecord, 0, 0, &mBoundsScale);
    mBounds.mTileValue = 0x5002f;
    return TRUE;
}

s32 ChildBlock::AdvanceOnExecute() {
    AdvanceCurrentFuncOrDefault();
    mBounds.RefreshBounds();
    mContactKind = 0;
    mContactSlots[0] = -1;
    mContactSlots[1] = -1;
    mStrikerSlots[0] = -1;
    mStrikerSlots[1] = -1;
    mSlotContactBlockRemaining[2] = 0;
    return TRUE;
}

s32 ChildBlock::DrawObject() {
    u8 quarterFrame = gQuarterFrameIndex;
    s32 heightOffset = mBumpScale.mY << 3;
    if (mKind == 0) {
        s32 kindZeroImage = 1;
        if (mIsAlternateImage == 0) {
            kindZeroImage = gChildBlockQuarterImageIndices[quarterFrame];
        }
        AddMainOamEntriesScrolled(gChildBlockKindZeroEntries[kindZeroImage], mPos.x, mPos.y + heightOffset, 32, 0, 0,
                                  &mBumpScale, 0, NULL, 0);
    } else if (mKind == 1) {
        if (mIsAlternateImage == 0) {
            AddMainOamEntriesScrolled(gImageEntries[gChildBlockCycleImageIndices[mCycleImageIndex]], mPos.x,
                                      mPos.y + heightOffset, 32, 0, 0, &mBumpScale, 0, NULL, 0);
        }
        AddMainOamEntriesScrolled(gImageEntries[mIsAlternateImage + 10], mPos.x, mPos.y + heightOffset, 32, 0, 0,
                                  &mBumpScale, 0, NULL, 0);
    } else if (mKind == 3) {
        s32 kindThreeImage;
        if (mHasCollider != 0) {
            if (mIsAlternateImage != 0) {
                kindThreeImage = gChildBlockAlternateImageIndices[mChildIndex];
            } else {
                kindThreeImage = gChildBlockPlainImageIndices[mChildIndex];
            }
        } else {
            kindThreeImage = 26;
        }
        AddMainOamEntriesScrolled(gImageEntries[kindThreeImage], mPos.x, mPos.y + heightOffset, 32, 0, 0, &mBumpScale,
                                  0, NULL, 0);
        if (mAboveImageHandle != 0) {
            AddMainOamEntriesScrolled(gImageEntries[gChildBlockAboveImageIndices[mAboveImageHandle - 1]], mPos.x,
                                      mHomePos.y + 0x28000, 32, 0, 0, NULL, 0, NULL, 0);
        }
    } else {
        s32 otherKindImage = quarterFrame + 12;
        if (mIsAlternateImage != 0) {
            otherKindImage = 11;
        }
        AddMainOamEntriesScrolled(gImageEntries[otherKindImage], mPos.x, mPos.y + heightOffset, 32, 0, 0, &mBumpScale,
                                  0, NULL, 0);
    }
    return TRUE;
}

void ChildBlock::NotifyEndRequested() {}

const u8 gChildBlockCycleImageIndices[4] = {5, 6, 7, 8};

s32 ChildBlock::Release() {
    mBounds.RemoveFromList();
    return TRUE;
}

const u8 gChildBlockAlternateImageIndices[8] = {16, 17, 18, 19, 20, 0, 0, 0};
