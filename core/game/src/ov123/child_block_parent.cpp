#include "ov123/child_block_parent.h"
#include "ov000/course_scene.h"
#include "ov000/world_object.h"
#include "types.h"
#include "ov000/reactive_object.h"
#include "ov010/slot_player.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/sound_requests.h"
#include "main/file_slot_loading.h"
#include "main/view_bounds_checks.h"
#include "main/kind_overlays.h"
#include "main/display_and_geometry_init.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "ov123/common.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
#include "main/file_slot.h"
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
#include "heap_block_free_and_resize.h"
#include "timing.h"
#include "main/sound_ids.h"
#include "func_step.h"

Process *CreateChildBlockParent(void) {
    return new ChildBlockParent();
}

BOOL LoadKinojiFilesAndObjVramFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_KINOJI_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_KINOJI_NSBCA, 0);
    LoadFileTableToObjVramOnce(23);
    LoadFileTableToObjVramOnce(26);
    LoadFileTableToObjVramOnce(27);
    return TRUE;
}

BOOL ChildBlockParent::SetCurrentFunc(ChildBlockParentFn *newFuncEntry) {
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

void ChildBlockParent::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFuncEntry == NULL) {
        SetCurrentFunc(&gChildMaskRepickFuncEntry);
    }
    (this->*(*mCurrentFuncEntry))();
}

void ChildBlockParent::CreateItemObject() {
    u16 itemIndex = mItemIndex;
    Vector itemPosition = mPos;
    itemPosition.x -= 0x10000;
    itemPosition.y += 0x18000;
    CreateWithStartValues(PROCESS_KIND_CONTENT_CHILD,
                          gContentChildStartValueByItem[itemIndex] | (itemIndex << 8) | 0x20, &itemPosition, NULL, NULL,
                          NULL);
}

void ChildBlockParent::CreateChildBlockAtOffset() {
    Vector blockPosition = mPos;
    blockPosition.x -= 0x20000;
    blockPosition.y += 0x30000;
    CreateWithStartValues(PROCESS_KIND_CHILD_BLOCK, (mKind - 1) << 16, &blockPosition, NULL, NULL, NULL);
}

u8 ChildBlockParent::PickRandomFreeIndex(u32 usedMask) {
    u8 index = ((AdvanceRandomAndSetCaller() & 0x7fff) * 6) >> 15;
    for (s32 tries = 0; tries < 6; tries++) {
        if ((usedMask & (1 << index)) == 0) {
            return index;
        }
        index = index + 1;
        if (index >= 6) {
            index = 0;
        }
    }
    return index;
}

void ChildBlockParent::AdvanceEmittersByAnimationFrame() {
    s32 frame = (mModel.mFrameIndexCounter.mFramePosition + 0x1000) & -0x1000;
    if (frame == 0x64000) {
        CreateEmitterAt(0xd8, &mPos);
        CreateEmitterAt(0, &mPos);
    }
    if (frame >= 0x32000 && frame <= 0x64000) {
        mEmitterHandle = KeepOrAddEmitterEntry(mEmitterHandle, 0xd9, mJointPos, NULL, NULL, NULL, NULL);
    }
}

BOOL ChildBlockParent::AdvanceCreateItemsThenShuffle() {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
        mModel.StartAnimation(0, 0, 0x1000, 0);
        mStep = 0;
        mItemIndex = 0;
        mChildCount = 0;
        mChildDropDoneMask = 0;
        mWaitTimer = 32;
        mIsGatherStarted = 0;
        mCreateStep = 0;
        (GetObjectBySlot(0))->StartGoalJumpSurpriseOrFacingZero(0);
    } else if (funcStep != FUNC_STEP_EXIT) {
        if (mWaitTimer != 0) {
            mWaitTimer = mWaitTimer - 1;
        }
        if (mStep == 0) {
            if (mWaitTimer == 0) {
                mModel.StartAnimation(1, 0x40000000, 0x1000, 0);
                mStep = 1;
            }
        } else if (mStep == 1) {
            AdvanceEmittersByAnimationFrame();
            if (mCreateStep == 0) {
                if (((mModel.mFrameIndexCounter.mFramePosition + 0x1000) & -0x1000) == 0x63000) {
                    StartSoundId(SE_OBJ_STICK, &mPos);
                    mCreateStep = 1;
                    CreateItemObject();
                    mItemIndex = mItemIndex + 1;
                    CreateItemObject();
                    mItemIndex = mItemIndex + 1;
                }
            } else if (mCreateStep == 1) {
                CreateItemObject();
                mItemIndex = mItemIndex + 1;
                CreateItemObject();
                mItemIndex = mItemIndex + 1;
                if (mItemIndex >= 6) {
                    mCreateStep = 2;
                }
            }
            if (mModel.mFrameIndexCounter.IsAtEnd() != 0 && mCreateStep == 2) {
                mModel.StartAnimation(0, 0, 0x1000, 0);
                mStep = 2;
                mItemIndex = 0;
                mWaitTimer = FRAMES_PER_SECOND;
            }
        } else if (mStep == 2) {
            if (mWaitTimer == 0) {
                mChildCount = mItemIndex + 1;
                mWaitTimer = 16;
                mItemIndex = mItemIndex + 1;
                if (mItemIndex == 5) {
                    mWaitTimer = 32;
                }
                if (mItemIndex >= 6) {
                    mStep = 3;
                    mWaitTimer = 32;
                }
            }
        } else if (mStep == 3) {
            if (mWaitTimer == 0) {
                mStep = 4;
                StartSoundId(SE_OBJ_BLOCK_SHUFFLE, &mPos);
                mIsGatherStarted = 1;
                mWaitTimer = 48;
            }
        } else if (mStep == 4) {
            if (mWaitTimer == 0) {
                mIsSpreadStarted = 1;
                mStep = 5;
                mWaitTimer = 80;
                StartSoundId(SE_OBJ_BLOCK_SET, &mPos);
            }
        } else if (mStep == 5) {
            if (mWaitTimer == 0) {
                StartDefaultActionWithGroundMove(GetObjectBySlot(0));
                SetCurrentFunc(&gChildMaskRepickFuncEntry);
                mIsBumpReady = 1;
            }
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL ChildBlockParent::AdvanceChildMaskAndRepick() {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
    } else if (funcStep != FUNC_STEP_EXIT) {
        s32 allButSecondMask = (1 << mSecondSpecialIndex) ^ -1;
        s32 otherBlocksMask = allButSecondMask & 0x3f;
        if (otherBlocksMask == (mChildMask & allButSecondMask)) {
            if (mIsFinished == 0) {
                mIsFinished = 1;
                mSoundPending = 1;
                SetSoundRequest(29);
            }
            if (otherBlocksMask == (mChildArrivedMask & allButSecondMask)) {
                SetCurrentFunc(&gUntilWaitTimerEndsFuncEntry);
            } else if (CountByRegisteredId(this, PROCESS_KIND_CONTENT_CHILD) == 0) {
                SetCurrentFunc(&gRegisteredIdOrTimeoutFuncEntry);
            }
        }
        if (mIsSecondRepickRequested != 0) {
            mIsSecondRepickRequested = 0;
            u8 secondUsedMask = 0;
            secondUsedMask |= 1 << mFirstSpecialIndex;
            secondUsedMask |= 1 << mThirdSpecialIndex;
            secondUsedMask |= 1 << mSecondSpecialIndex;
            mSecondSpecialIndex = PickRandomFreeIndex(secondUsedMask);
        }
        if (mIsThirdRepickRequested != 0) {
            mIsThirdRepickRequested = 0;
            u8 thirdUsedMask = 0;
            thirdUsedMask |= 1 << mFirstSpecialIndex;
            thirdUsedMask |= 1 << mThirdSpecialIndex;
            thirdUsedMask |= 1 << mSecondSpecialIndex;
            mThirdSpecialIndex = PickRandomFreeIndex(thirdUsedMask);
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL ChildBlockParent::AdvanceUntilWaitTimerEnds() {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
        mWaitTimer = 2 * FRAMES_PER_SECOND;
    } else if (funcStep != FUNC_STEP_EXIT) {
        if (mWaitTimer != 0) {
            mWaitTimer = mWaitTimer - 1;
        }
        if (mWaitTimer == 0) {
            mIsReleaseRequested = 1;
            SetCurrentFunc(&gRegisteredIdOrTimeoutFuncEntry);
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL ChildBlockParent::AdvanceUntilRegisteredIdOrTimeout() {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
        mFirstTimer = 3 * FRAMES_PER_SECOND;
        mTimeoutLatch = 0;
        if ((u8) (mKind + 254) <= 1) {
            GetObjectBySlot(gCurrentSlot)->mStatusFlags &= ~PLAYER_FLAG_NO_DOOR_ENTRY;
        }
    } else if (funcStep != FUNC_STEP_EXIT) {
        if (mTimeoutLatch == 0) {
            if (CountByRegisteredId(this, PROCESS_KIND_CONTENT_CHILD) != 0) {
                SetCurrentFunc(&gChildMaskRepickFuncEntry);
            } else if (mFirstTimer == 0) {
                StopSeqAndClearRequest(FRAMES_PER_SECOND / 2);
                RequestFadeOutByFlags(1);
                mTimeoutLatch = 1;
            }
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL ChildBlockParent::AdvanceCreateBlockUntilBumpReady() {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
        mModel.StartAnimation(0, 0, 0x1000, 0);
        mStep = 0;
        mWaitTimer = 32;
        mCreateStep = 0;
        mIsBumpReady = 0;
        (GetObjectBySlot(0))->StartGoalJumpSurpriseOrFacingZero(0);
    } else if (funcStep != FUNC_STEP_EXIT) {
        if (mWaitTimer != 0) {
            mWaitTimer = mWaitTimer - 1;
        }
        if (mStep == 0) {
            if (mWaitTimer == 0) {
                mModel.StartAnimation(1, 0x40000000, 0x1000, 0);
                mStep = 1;
            }
        } else if (mStep == 1) {
            AdvanceEmittersByAnimationFrame();
            if (mCreateStep == 0) {
                if (((mModel.mFrameIndexCounter.mFramePosition + 0x1000) & -0x1000) == 0x63000) {
                    mCreateStep = 1;
                    CreateChildBlockAtOffset();
                    StartSoundId(SE_OBJ_STICK, &mPos);
                }
            }
            if (mModel.mFrameIndexCounter.IsAtEnd() != 0 && mCreateStep == 1) {
                mModel.StartAnimation(0, 0, 0x1000, 0);
                mStep = 2;
                mItemIndex = 0;
            }
        } else if (mStep == 2) {
            if (mIsBumpReady != 0) {
                StartDefaultActionWithGroundMove(GetObjectBySlot(0));
                SetCurrentFunc(&gAdvanceUntilChildMaskSetFuncEntry);
            }
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL ChildBlockParent::AdvanceUntilChildMaskSet() {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
    } else if (funcStep != FUNC_STEP_EXIT) {
        if (mChildMask != 0) {
            SetCurrentFunc(&gRegisteredIdOrTimeoutFuncEntry);
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL ChildBlockParent::AdvanceFrameOnly() {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
    } else if (funcStep != FUNC_STEP_EXIT) {
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL ChildBlockParent::AdvanceUntilNoRegisteredIds() {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
    } else if (funcStep != FUNC_STEP_EXIT) {
        s32 throwingBrosCount = CountByRegisteredId(this, PROCESS_KIND_THROWING_BROS);
        s32 fireBrosCount = CountByRegisteredId(this, PROCESS_KIND_FIRE_BROS);
        s32 boomerangBrosCount = CountByRegisteredId(this, PROCESS_KIND_BOOMERANG_BROS);
        s32 sledgeBrosCount = CountByRegisteredId(this, 0x46);
        s32 donketuCount = CountByRegisteredId(this, 0x5b);
        if (throwingBrosCount + fireBrosCount + boomerangBrosCount + sledgeBrosCount + donketuCount == 0) {
            SetCurrentFunc(&gRequestEndAfterFirstTimerFuncEntry);
        }
    }
    return TRUE;
}

BOOL ChildBlockParent::AdvanceRequestEndAfterFirstTimer() {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
        mFirstTimer = 3 * FRAMES_PER_SECOND;
    } else if (funcStep != FUNC_STEP_EXIT) {
        if (mFirstTimer == 0) {
            RequestEnd();
            StopSeqAndClearRequest(FRAMES_PER_SECOND / 2);
            RequestFadeOutByFlags(2);
        }
    }
    return TRUE;
}

BOOL ChildBlockParent::TryCreateModelsOrLocateTexture() {
    return mModel.TryInitModelAndAnm(FindSlotFileData(FILE_ENEMY_KINOJI_NSBMD),
                                     FindSlotFileData(FILE_ENEMY_KINOJI_NSBCA), 0, 0, 0) != 0;
}

s32 ChildBlockParent::TryInitOnCreate() {
    mKind = mCreationParam & 0xf;
    mEmitterHandle = 0;
    mSoundPending = 0;
    if (mKind != 1) {
        if (TryCreateFittedHeap(0x80, gProcessHeap) == 0) {
            return FALSE;
        }
        mScale.x = 0x1000;
        mScale.y = 0x1000;
        mScale.z = 0x1000;
        mFacing = FACING_LEFT;
        mRotation.mAngleY = 0;
        mChildMask = 0;
    }
    if (mKind == 0) {
        u8 usedMask = 0;
        mFirstSpecialIndex = ((AdvanceRandomAndSetCaller() & 0x7fff) * 6) >> 15;
        mThirdSpecialIndex = ((AdvanceRandomAndSetCaller() & 0x7fff) * 6) >> 15;
        mSecondSpecialIndex = ((AdvanceRandomAndSetCaller() & 0x7fff) * 6) >> 15;
        if (mFirstSpecialIndex == mThirdSpecialIndex) {
            mThirdSpecialIndex++;
            if (mThirdSpecialIndex >= 6) {
                mThirdSpecialIndex = usedMask;
            }
        }
        usedMask |= 1 << mFirstSpecialIndex;
        usedMask |= 1 << mThirdSpecialIndex;
        mSecondSpecialIndex = PickRandomFreeIndex(usedMask);
        mIsThirdRepickRequested = 0;
        mIsSecondRepickRequested = 0;
        mChildArrivedMask = 0;
        mIsReleaseRequested = 0;
        SetCurrentFunc(&gCreateItemsThenShuffleFuncEntry);
        mEndBoundsSize.mX = 32;
        mEndBoundsSize.mY = 32;
        mBoundsOffset.mX = 0;
        mBoundsOffset.mY = 16;
        mViewBoundsSize.mX = 16;
        mViewBoundsSize.mY = 32;
        mAlpha = 255;
        mIsFogEnabled = 0;
        mUnk_49c = -1;
        mPendingReactions = 1;
    } else if ((u8) (mKind + 254) <= 1) {
        SetCurrentFunc(&gCreateBlockUntilBumpReadyFuncEntry);
        mEndBoundsSize.mX = 32;
        mEndBoundsSize.mY = 32;
        mBoundsOffset.mX = 0;
        mBoundsOffset.mY = 16;
        mViewBoundsSize.mX = 16;
        mViewBoundsSize.mY = 32;
        mAlpha = 255;
        mIsFogEnabled = 0;
        mUnk_49c = -1;
        mPendingReactions = 1;
    } else if (mKind == 4) {
        mChildMask = 1;
        SetCurrentFunc(&gFrameOnlyFuncEntry);
        mEndBoundsSize.mX = 32;
        mEndBoundsSize.mY = 32;
        mBoundsOffset.mX = 0;
        mBoundsOffset.mY = 16;
        mViewBoundsSize.mX = 16;
        mViewBoundsSize.mY = 32;
        mAlpha = 255;
        mIsFogEnabled = 0;
        mUnk_49c = -1;
        mPendingReactions = 1;
    } else {
        mVisible = 0;
        SetCurrentFunc(&gUntilNoRegisteredIdsFuncEntry);
    }
    return TRUE;
}

s32 ChildBlockParent::AdvanceOnExecute() {
    if (mSoundPending != 0) {
        if (IsCurrentSeqSlotEmpty() != 0) {
            RequestSoundEndIfLastRequest(29);
            mSoundPending = 0;
        }
    }
    AdvanceCurrentFuncOrDefault();
    return TRUE;
}

void ChildBlockParent::RefreshNodePositionsAfterDraw() {
    mModel.TryGetNodePosition(8, &mJointPos);
}

ChildBlockParentFn gCreateItemsThenShuffleFuncEntry = &ChildBlockParent::AdvanceCreateItemsThenShuffle;
ChildBlockParentFn gChildMaskRepickFuncEntry = &ChildBlockParent::AdvanceChildMaskAndRepick;
ChildBlockParentFn gUntilWaitTimerEndsFuncEntry = &ChildBlockParent::AdvanceUntilWaitTimerEnds;
ChildBlockParentFn gRegisteredIdOrTimeoutFuncEntry = &ChildBlockParent::AdvanceUntilRegisteredIdOrTimeout;
ChildBlockParentFn gCreateBlockUntilBumpReadyFuncEntry = &ChildBlockParent::AdvanceCreateBlockUntilBumpReady;
ChildBlockParentFn gAdvanceUntilChildMaskSetFuncEntry = &ChildBlockParent::AdvanceUntilChildMaskSet;
ChildBlockParentFn gFrameOnlyFuncEntry = &ChildBlockParent::AdvanceFrameOnly;
ChildBlockParentFn gUntilNoRegisteredIdsFuncEntry = &ChildBlockParent::AdvanceUntilNoRegisteredIds;
ChildBlockParentFn gRequestEndAfterFirstTimerFuncEntry = &ChildBlockParent::AdvanceRequestEndAfterFirstTimer;

ProcessKindRecord gKindRecord134 = {{CreateChildBlockParent, 0x86, 0x98}, LoadKinojiFilesAndObjVramFiles};
const u32 gContentChildStartValueByItem[6] = {1, 1, 1, 2, 3, 4};
