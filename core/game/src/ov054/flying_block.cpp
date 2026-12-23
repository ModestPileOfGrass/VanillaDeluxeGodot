#include "ov054/flying_block.h"
#include "fixed12.h"
#include "ov054/common.h"
#include "types.h"
#include "main/sound_requests.h"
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
#include "autoload_3/scratch_matrix.h"
#include "main/display_and_geometry_init.h"
#include "ov000/course_scene.h"
#include "main/screen_transition_process.h"
#include "main/frame_counter.h"
#include "main/file_slot_loading.h"
#include "main/emitter_managers.h"
#include "ov000/tile_map_view_ov000.h"
#include "ov000/tile_contact_find.h"
#include "ov010/common.h"
#include "itcm/tile_contact_itcm.h"
#include "ov010/model_projectile.h"
#include "ov010/transient.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "billboard_opcodes_and_draw_setup.h"
#include "model_material_set.h"
#include "ov000/world_object.h"
#include "timing.h"
#include "main/sound_ids.h"
#include "func_step.h"

ProcessKindRecord gFlyingBlockRecord = {{CreateFlyingBlock, 0x104, 0x104}, LoadFlyingBlockFiles};

static inline BOOL IsGiantPowerValue(s8 power) {
    return power == 3;
}

static inline void SetVectorXyzByReference(Vector &outPosition, s32 posX, s32 posY, s32 posZ) {
    outPosition.x = posX;
    outPosition.y = posY;
    outPosition.z = posZ;
}

template <class T> static inline void SetCurrentFuncAdvanceBumpUp(T *block, s32 funcArgument) {
    block->SetCurrentFunc(&T::AdvanceBumpUp, funcArgument);
}

template <class T> static inline FlyingBlockFn GetAdvanceFlyingFuncPtr(T *block) {
    return &T::AdvanceFlying;
}

Process *CreateFlyingBlock(void) {
    return new FlyingBlock();
}

BOOL LoadFlyingBlockFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_PATA_BLOCK_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_PATA_BLOCK_NSBCA, 0);
    AcquireHeapFileInActiveSlots(0xc50b0528, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_I_HATENA_NORMAL_NSBMD, 0);
    return TRUE;
}

BOOL FlyingBlock::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *pataBlockNsbmd = FindSlotFileData(FILE_ENEMY_PATA_BLOCK_NSBMD);
    NNSG3dResFileHeader *pataBlockNsbca = FindSlotFileData(FILE_ENEMY_PATA_BLOCK_NSBCA);
    if (mPataBlockNsbmdAndNsbca.TryInitModelAndAnm(pataBlockNsbmd, pataBlockNsbca, 0, 0, 0) == 0) {
        return FALSE;
    }
    if (mIHatenaNormalNsbmd.InitModelRenderObject(FindSlotFileData(FILE_ENEMY_I_HATENA_NORMAL_NSBMD), 0, 0) == 0) {
        return FALSE;
    }
    return mIHatenaBlockNsbmd.InitModelRenderObject(FindSlotFileData(0xc50b0528), 0, 0) != 0;
}

void FlyingBlock::SetCurrentFunc(FlyingBlockFn newFunc, s32 funcArg) {
    if (mCurrentFunc != 0) {
        mCurrentFuncStep = FUNC_STEP_EXIT;
        (this->*(mCurrentFunc))(funcArg);
    }
    mCurrentFunc = newFunc;
    mCurrentFuncStep = FUNC_STEP_ENTER;
    (this->*(mCurrentFunc))(funcArg);
}

void FlyingBlock::AdvanceCurrentFunc(s32 funcArg) {
    (this->*mCurrentFunc)(funcArg);
}

BOOL FlyingBlock::AdvanceFlying(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mPataBlockNsbmdAndNsbca.StartAnimation(0, 0, 0x800, 0);
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        u32 holdTimerSelector = (mCreationParam >> 20) & 0xf;
        if (holdTimerSelector != 0) {
            mHoldTimer = mHoldTimer - 1;
            if (mHoldTimer <= 0) {
                mVelocity.x = -mVelocity.x;
                mSavedVelocityX = mVelocity.x;
                mHoldTimer = gWaveHoldTimerStartValues[holdTimerSelector];
            }
        }
        AdvanceWavePosition();
        mPataBlockNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL FlyingBlock::AdvanceBumpUp(s32 funcArgument) {
    Vector *bumpStartPos = &mPosBeforeWave;
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mVelocity.x = 0;
        mVelocity.y = 0x2000;
        mVelocity.z = 0;
        bumpStartPos->x = mPos.x;
        bumpStartPos->y = mPos.y;
        bumpStartPos->z = mPos.z;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        mVelocity.y = mVelocity.y - 0x480;
        if (mVelocity.y <= -0x2000) {
            mVelocity.y = -0x2000;
        }
        mPos.y = mPos.y + mVelocity.y;
        if (mPos.y <= bumpStartPos->y) {
            mPos.x = bumpStartPos->x;
            mPos.y = bumpStartPos->y;
            mPos.z = bumpStartPos->z;
            SetCurrentFunc(&FlyingBlock::AdvanceUsedBlock, 1);
        }
    }
    return TRUE;
}

BOOL FlyingBlock::AdvanceUsedBlock(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mBounds.mOptionFlags = 0;
        mBounds.mOptionFlags = BOUNDS_OPTION_FLAG_NO_BUMP;
        mRemovesBoundsOnPause = 1;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        mRemovesBoundsOnPause = 2;
    }
    return TRUE;
}

BOOL FlyingBlock::AdvanceRevealUsedBlock(s32 funcArg) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mBounds.mOptionFlags = 0;
        mBounds.mOptionFlags = BOUNDS_OPTION_FLAG_NO_BUMP;
        mIsFading = 1;
        mFadeAlpha = 0;
        mUnk_5fc = funcArg;
        mIsVisible = 1;
        mRemovesBoundsOnPause = 1;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        if (mIsFading != 0) {
            mFadeAlpha = mFadeAlpha + 1;
            mFadeAlpha = mFadeAlpha & 0x1f;
            if (mFadeAlpha == 0) {
                mIsFading = 0;
            }
        }
        mRemovesBoundsOnPause = 2;
    }
    return TRUE;
}

BOOL FlyingBlock::AdvanceWavePosition() {
    s32 waveHeight;
    if (((mCreationParam >> 28) & 0xf) != 0) {
        waveHeight = 0;
    } else {
        waveHeight = MUL_FIXED12_ROUNDED(FX_SinIdx(mWaveAngle), 0x10000);
    }
    mPosBeforeWave += *&mVelocity;
    mPos.x = mPosBeforeWave.x;
    mPos.y = mPosBeforeWave.y + waveHeight;
    mPos.z = mPosBeforeWave.z;
    mWaveAngle = (mWaveAngle + 0x200) & 0xffff;
    if (((mCreationParam >> 12) & 0xf) == 1) {
        s32 prevWaveAngle = mWaveAngle - 0x200;
        if (mWaveAngle >= 0x8000) {
            if (prevWaveAngle < 0x8000) {
                mVelocity.x = -mVelocity.x;
                mSavedVelocityX = mVelocity.x;
            }
        }
    }
    return TRUE;
}

BOOL FlyingBlock::TryStartStrike(s32 strikeValue) {
    if (mKind == 3) {
        gTileMapView->MarkTileChanged(mTilePos.mX, mTilePos.mY);
    }
    if (TryCreateContent(strikeValue) == 0) {
        return FALSE;
    }
    if (mKind < 4) {
        mDefeated = 1;
        if (((mCreationParam >> 28) & 0xf) != 0) {
            gFingerTargetActive = 0;
            u16 fingerBlockedBits = 0;
            u32 fingerBlockedBitIndex = (mCreationParam >> 16) & 0xf;
            if (fingerBlockedBitIndex != 0) {
                fingerBlockedBits = 1 << fingerBlockedBitIndex;
            }
            gFingerBlockedBits = fingerBlockedBits;
        }
    } else if (((mCreationParam >> 28) & 0xf) != 0) {
        gFingerTargetActive = 0;
    }
    if (mIsVisible == 0) {
        SetCurrentFunc(&FlyingBlock::AdvanceRevealUsedBlock, strikeValue);
    } else if (strikeValue == 0x80000) {
        SetCurrentFuncAdvanceBumpUp(this, strikeValue);
    } else {
        SetCurrentFunc(&FlyingBlock::AdvanceUsedBlock, strikeValue);
    }
    return TRUE;
}

const TileBoundsRecord gFlyingBlockUndersideBounds = {TILE_BOUNDS_RECORD_FLAGS_BOTH_HIGH_BITS, 0, 0x20000};

BOOL FlyingBlock::TryCreateContent(s32 strikeValue) {
    FlyingBlockFn flyingFunc = &FlyingBlock::AdvanceFlying;
    BOOL isFlying = mCurrentFunc == flyingFunc;
    if (isFlying == 0) {
        return FALSE;
    }
    Vector contentPosition;
    Vector burstPosition;
    if (mKind >= 4) {
        if (strikeValue == 0x80000) {
            SetVectorXyzByReference(contentPosition, mPos.x, mPos.y + 0x10000, mPos.z + 0x10000);
            SetVectorXyzByReference(burstPosition, mPos.x, mPos.y + 0x18000, 0x200000);
        } else if (strikeValue == 0xc0000) {
            SetVectorXyzByReference(contentPosition, mPos.x, mPos.y - 0x10000, mPos.z + 0x10000);
            SetVectorXyzByReference(burstPosition, mPos.x, mPos.y - 0x18000, 0x200000);
        }
        u32 childCreationBits = (((mCreationParam >> 24) & 0xf) << 16) & 0xf0000;
        gCreationFlagHandles.mFlagHandles = mFlagHandles;
        gCreationFlagMask = 0;
        if (gCreationFlagHandles.mFlagHandleBytes[0] != 0) {
            gCreationFlagMask |= (u64) 1 << (gCreationFlagHandles.mFlagHandleBytes[0] - 1);
        }
        if (gCreationFlagHandles.mFlagHandleBytes[1] != 0) {
            gCreationFlagMask |= (u64) 1 << (gCreationFlagHandles.mFlagHandleBytes[1] - 1);
        }
        ReactiveObject *childObject =
            CreateObjectByKind(gChildKindIds[mKind - 4], childCreationBits | 0x10000100, &contentPosition);
        if (childObject == NULL) {
            return FALSE;
        }
        CreateEmitters118To120At(burstPosition);
        StartSoundId(SE_OBJ_SWITCH_APP, &contentPosition);
        childObject->mFlagHandles = gCreationFlagHandles.mFlagHandles;
        childObject->mFlagMask = gCreationFlagMask;
        mChildId = childObject->mId;
    } else {
        if (strikeValue == 0x80000) {
            SetVectorXyzByReference(contentPosition, mPos.x, mPos.y + 0x3000, mPos.z + 0x10000);
            SetVectorXyzByReference(burstPosition, mPos.x, mPos.y + 0x18000, 0x200000);
        } else if (strikeValue == 0xc0000) {
            SetVectorXyzByReference(contentPosition, mPos.x, mPos.y, mPos.z + 0x10000);
            SetVectorXyzByReference(burstPosition, mPos.x, mPos.y - 0x18000, 0x200000);
        }
        if (mIsVisible == 0) {
            CreateEmitters118To120At(burstPosition);
        }
        CreateContentObjectBySlotSide(&contentPosition, mKind, mStrikerSlot, strikeValue, 0, 1);
    }
    return TRUE;
}

s32 FlyingBlock::TryInitOnCreate() {
    mTilePos.mX = mPos.x >> 12;
    mTilePos.mY = -(mPos.y >> 12);
    if (gTileMapView->IsTileChanged(mTilePos.mX, mTilePos.mY) != 0) {
        return 0;
    }
    if (TryCreateFittedHeap(0x60, gProcessHeap) == 0) {
        return 0;
    }
    u32 creationValue = mCreationParam;
    if (((creationValue >> 12) & 0xf) == 2) {
        mSavedVelocityX = 0;
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVelocity.z = 0;
    } else if (((creationValue >> 8) & 1) != 0) {
        mSavedVelocityX = 0xa00;
        mVelocity.x = 0xa00;
        mVelocity.y = 0;
        mVelocity.z = 0;
    } else {
        mSavedVelocityX = -0xa00;
        mVelocity.x = -0xa00;
        mVelocity.y = 0;
        mVelocity.z = 0;
    }
    mKind = creationValue & 7;
    mWaveAngle = 0;
    mPosBeforeWave.x = mPos.x;
    mPosBeforeWave.y = mPos.y;
    mPosBeforeWave.z = mPos.z;
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    SetupBounds();
    mTileContact.SetBoundsFromObject(this, &gFlyingBlockTopBounds, &gFlyingBlockUndersideBounds,
                                     &gFlyingBlockSideBounds, NULL);
    mRemovesBoundsOnPause = 0;
    mIsFading = 0;
    mChildId = 0;
    u32 holdTimerSelector = (mCreationParam >> 20) & 0xf;
    if (holdTimerSelector == 1) {
        mHoldTimer = 0xc0;
    } else if (holdTimerSelector == 2) {
        mHoldTimer = 0x199;
    }
    mEndBoundsSize.mX = 0x100;
    mEndBoundsSize.mY = 0x60;
    mBoundsOffset.mX = 0;
    mBoundsOffset.mY = 0x10;
    mViewBoundsSize.mX = 0;
    mViewBoundsSize.mY = 0;
    mIsDestroyed = 0;
    if (((mCreationParam >> 28) & 0xf) != 0) {
        mIsVisible = 0;
        StoreFingerTargetPos();
        if (mKind >= 4) {
            Process *blockProcess = FindNextObjectOfKind(PROCESS_KIND_BLOCK, NULL);
            if (blockProcess != NULL) {
                blockProcess->RequestEnd();
            }
        }
    } else {
        mIsVisible = 1;
    }
    SetCurrentFunc(&FlyingBlock::AdvanceFlying, 1);
    return 1;
}

void FlyingBlock::SetupBounds() {
    BoundsRecord boundsRecord;
    boundsRecord.mLeft = -0x8000;
    boundsRecord.mTop = 0xf000;
    boundsRecord.mRight = 0x6000;
    boundsRecord.mBottom = 0;
    boundsRecord.mTopContactFunc = ResolveFlyingBlockTopContact;
    boundsRecord.mUndersideContactFunc = (BoundsContactFn) ResolveFlyingBlockBottomContact;
    boundsRecord.mSideContactFunc = (BoundsContactFn) ResolveFlyingBlockSideContact;
    mBounds.InitFromRecord(this, &boundsRecord, 0, 0, &mScale);
    mBounds.mTileValue = TILE_VALUE_STRIKE_BLOCK;
    mBounds.mOptionFlags = BOUNDS_OPTION_FLAG_NO_BUMP;
    mBounds.AddToList();
}

u32 FlyingBlock::RefreshContactBits() {
    u32 contactBits = 0;
    if (mTileContact.RefreshContactFlags(0) != 0) {
        contactBits |= 1;
    }
    if (mTileContact.RefreshTopContactFlags(0) != 0) {
        contactBits |= 2;
    }
    s32 *savedVelocityPtrOrNull;
    if (mSavedVelocityX != 0) {
        savedVelocityPtrOrNull = &mSavedVelocityX;
    } else {
        savedVelocityPtrOrNull = NULL;
    }
    u32 sideContactFlags = mTileContact.RefreshSideContactFlags(savedVelocityPtrOrNull, 0);
    if ((sideContactFlags & TILE_CONTACT_SIDE_RIGHT_MASK) != 0) {
        contactBits |= 4;
    }
    if ((sideContactFlags & TILE_CONTACT_SIDE_LEFT_MASK) != 0) {
        contactBits |= 8;
    }
    return contactBits;
}

void ResolveFlyingBlockBottomContact(FlyingBlock *flyingBlock, SlotPlayer *slotPlayer) {
    if (flyingBlock->mCallbackTimer > 0) {
        return;
    }
    if (slotPlayer->mKindNumber != PROCESS_KIND_SLOT_PLAYER) {
        return;
    }
    flyingBlock->mStrikerSlot = slotPlayer->mOwnerSlot;
    if (!IsGiantPowerValue(slotPlayer->mPower) && slotPlayer->mVelocity.y >= 0) {
        flyingBlock->TryStartStrike(0x80000);
        return;
    }
    if ((slotPlayer->mPrevContactFlags & SLOT_PLAYER_CONTACT_POSITIVE_Y_BLOCKED) != 0) {
        flyingBlock->mRemovesBoundsOnPause = 1;
        flyingBlock->mCallbackTimer = 1;
    }
}

void ResolveFlyingBlockTopContact(FlyingBlock *flyingBlock, SlotPlayer *slotPlayer) {
    if (flyingBlock->mCallbackTimer > 0) {
        return;
    }
    switch (slotPlayer->mKindNumber) {
        case PROCESS_KIND_SLOT_PLAYER: {
            flyingBlock->mStrikerSlot = slotPlayer->mOwnerSlot;
            if ((slotPlayer->mMotionFlags & PLAYER_FLAG_GROUND_POUND_DIVE) != 0 &&
                !IsGiantPowerValue(slotPlayer->mPower)) {
                flyingBlock->TryStartStrike(0xc0000);
                return;
            }
            if ((slotPlayer->mPrevContactFlags & SLOT_PLAYER_CONTACT_POSITIVE_Y_BLOCKED) == 0) {
                return;
            }
            if (IsGiantPowerValue(slotPlayer->mPower)) {
                slotPlayer->TryResistCrush();
                return;
            }
            flyingBlock->mCallbackTimer = 0x18;
            flyingBlock->mRemovesBoundsOnPause = 1;
            PlaneVector speedVector;
            s32 savedVelocityX = flyingBlock->mSavedVelocityX;
            if (savedVelocityX > 0) {
                speedVector = PlaneVector(-0x800, 0);
            } else if (savedVelocityX < 0) {
                speedVector = PlaneVector(0x800, 0);
            } else if (GetNearestHorizontalSignBit(flyingBlock, &flyingBlock->mPos) != 0) {
                speedVector = PlaneVector(-0x800, 0);
            } else {
                speedVector = PlaneVector(0x800, 0);
            }
            slotPlayer->mMoveSpeed = speedVector.mX;
            slotPlayer->mTargetSpeed = speedVector.mX;
            break;
        }
        case PROCESS_KIND_MET:
        case PROCESS_KIND_CEILING_TOGEZO:
            if (slotPlayer->mOwnerSlot >= 0) {
                flyingBlock->TryStartStrike(0xc0000);
            }
            break;
        case PROCESS_KIND_CONTENT_OBJECT: {
            Vector *otherPos = &slotPlayer->mPos;
            SetVectorXyzByReference(slotPlayer->mPos, otherPos->x, flyingBlock->mPos.y + 0x8000, otherPos->z);
            break;
        }
    }
}

void ResolveFlyingBlockSideContact(FlyingBlock *flyingBlock, SlotPlayer *slotPlayer) {
    if (flyingBlock->mCallbackTimer > 0) {
        return;
    }
    switch (slotPlayer->mKindNumber) {
        case PROCESS_KIND_SLOT_PLAYER: {
            if (GetBlueShellSlideKind(slotPlayer) == 2) {
                flyingBlock->TryStartStrike(0x80000);
            }
            flyingBlock->RefreshContactBits();
            s32 savedVelocityX = flyingBlock->mSavedVelocityX;
            s32 blockHorizontalPos = flyingBlock->mPos.x;
            s32 playerHorizontalPos = slotPlayer->mPos.x;
            if (savedVelocityX < 0) {
                if (playerHorizontalPos + 0x4000 >= blockHorizontalPos + 0x8000) {
                    return;
                }
                if ((slotPlayer->mPrevContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_X_BLOCKED) == 0) {
                    return;
                }
                if (flyingBlock->mRemovesBoundsOnPause == 0) {
                    flyingBlock->mVelocity.x = 0xa00;
                    flyingBlock->mCallbackTimer = 1;
                } else {
                    flyingBlock->mCallbackTimer = 0x20;
                }
            } else if (savedVelocityX > 0) {
                if (playerHorizontalPos - 0x4000 <= blockHorizontalPos - 0x8000) {
                    return;
                }
                if ((slotPlayer->mPrevContactFlags & SLOT_PLAYER_CONTACT_POSITIVE_X_BLOCKED) == 0) {
                    return;
                }
                if (flyingBlock->mRemovesBoundsOnPause != 0) {
                    flyingBlock->mCallbackTimer = 0x20;
                } else {
                    flyingBlock->mVelocity.x = -0xa00;
                    flyingBlock->mCallbackTimer = 1;
                }
            }
            break;
        }
        case PROCESS_KIND_TOGEZO:
        case PROCESS_KIND_MET:
        case PROCESS_KIND_KOOPA_TROOPA:
        case PROCESS_KIND_PARATROOPA:
        case PROCESS_KIND_CEILING_TOGEZO:
            if (slotPlayer->mOwnerSlot >= 0) {
                flyingBlock->TryStartStrike(0x80000);
            }
            break;
    }
}

BOOL FlyingBlock::AdvanceNormalState() {
    AdvanceCurrentFunc(0);
    if (mIsVisible == 0) {
        StoreFingerTargetPos();
    }
    if (mCallbackTimer <= 0) {
        if ((mBounds.mContactFlags & BOUNDS_CONTACT_FLAG_BUMP_HIT) != 0) {
            u8 groupBits = gExecuteBlockedMask & 0x24;
            s32 currentSlot = gCurrentSlot;
            if (groupBits != 0) {
                return TRUE;
            }
            u32 invertedSignBit = GetNearestHorizontalSignBit(this, &mPos) ^ 1;
            FlyingBlockFn usedBlockFunc = &FlyingBlock::AdvanceUsedBlock;
            s32 transientBaseBits;
            BOOL isUsedBlock = mCurrentFunc == usedBlockFunc;
            if (isUsedBlock) {
                transientBaseBits = 0x600;
            } else {
                transientBaseBits = 0x300;
            }
            AddGaugeValueClamped((s8) currentSlot, 10);
            AddTransientToPool(0x16, &mPos, 0, 0, mOwnerSlot, transientBaseBits | invertedSignBit);
            StartSoundId(SE_OBJ_BLOCK_BREAK, &mPos);
            if (mKind >= 4) {
                TryCreateContent(0xc0000);
            }
            mIsDestroyed = 1;
            mBounds.RemoveFromList();
            if (((mCreationParam >> 28) & 0xf) != 0) {
                gFingerTargetActive = 0;
                if (mKind >= 4) {
                    RequestEndAndAdjustEntry(0);
                } else {
                    u16 fingerBlockedBits = 0;
                    u32 fingerBlockedBitIndex = (mCreationParam >> 16) & 0xf;
                    if (fingerBlockedBitIndex != 0) {
                        fingerBlockedBits = 1 << fingerBlockedBitIndex;
                    }
                    gFingerBlockedBits = fingerBlockedBits;
                    RequestEndAndAdjustEntry(1);
                }
            } else {
                RequestEndAndAdjustEntry(1);
            }
            return TRUE;
        } else {
            mBounds.RefreshBounds();
        }
    } else {
        mCallbackTimer = mCallbackTimer - 1;
        if (mRemovesBoundsOnPause == 0) {
            mBounds.RefreshBounds();
            if (mCallbackTimer == 0) {
                mVelocity.x = mSavedVelocityX;
            }
        } else {
            mBounds.RemoveFromList();
            if (mCallbackTimer == 0) {
                SetupBounds();
            }
        }
    }
    RequestEndIfOutOfBounds(0);
    return TRUE;
}

void FlyingBlock::StoreFingerTargetPos() {
    Vector targetPos(mPos);
    targetPos.y = targetPos.y + 0xc000;
    gFingerTargetPos.x = targetPos.x;
    gFingerTargetPos.y = targetPos.y;
    gFingerTargetPos.z = targetPos.z;
    gFingerTargetActive = 1;
}

s32 FlyingBlock::DrawObject() {
    Vector drawPos;
    if (mIsVisible == 1) {
        drawPos.x = mPos.x;
        drawPos.y = mPos.y;
        drawPos.z = mPos.z;
        FlyingBlockFn flyingFunc = GetAdvanceFlyingFuncPtr(this);
        ModelRender *drawModel;
        BOOL isFlying = mCurrentFunc == flyingFunc;
        if (isFlying) {
            drawModel = &mPataBlockNsbmdAndNsbca;
        } else {
            FlyingBlockFn bumpUpFunc = &FlyingBlock::AdvanceBumpUp;
            BOOL isBumpUp = mCurrentFunc == bumpUpFunc;
            if (isBumpUp) {
                drawPos.y = drawPos.y + 0x8000;
                drawModel = &mIHatenaNormalNsbmd;
            } else {
                drawPos.y = drawPos.y + 0x8000;
                drawModel = &mIHatenaBlockNsbmd;
            }
        }
        WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
        ConcatRotationsYXZ(&gScratchMatrix, mRotation.mAngleX, mRotation.mAngleY, mRotation.mAngleZ);
        CombineOrClearAllMaterialFlags(drawModel->mModelResource, 1, 0x80);
        CombineOrClearAllMaterialFlags(drawModel->mModelResource, 1, 0x400);
        drawModel->mDrawMatrix = gScratchMatrix;
        if (mIsFading != 0) {
            CombineOrClearPolyAttrMasks(drawModel->mModelResource, 1, 0x1f0000);
            NNS_G3dMdlSetMdlAlphaAll(drawModel->mModelResource, mFadeAlpha);
        }
        drawModel->DrawWithScale(&mScale);
    }
    return 1;
}

const TileBoundsRecord gFlyingBlockSideBounds = {TILE_BOUNDS_RECORD_FLAGS_BOTH_HIGH_BITS, 0x18000, 0x8000};
const s32 gWaveHoldTimerStartValues[3] = {0, 0x180, 0x199};
const u16 gChildKindIds[4] = {0x6b, 0x42, 0x6c, 0};
const TileBoundsRecord gFlyingBlockTopBounds = {TILE_BOUNDS_RECORD_FLAGS_BOTH_HIGH_BITS, 0, -65536};

void FlyingBlock::NotifyEndRequested() {}

s32 FlyingBlock::Release() {
    mBounds.RemoveFromList();
    if (((mCreationParam >> 28) & 0xf) != 0) {
        gFingerTargetActive = 0;
    }
    if (mIsDestroyed == 0 && mChildId != 0) {
        Process *childProcess = FindObjectById(mChildId);
        if (childProcess != NULL) {
            childProcess->RequestEnd();
        }
    }
    return 1;
}

void FlyingBlock::ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject) {}

BOOL FlyingBlock::TryClaimContactFromPlayer(Collider *ownCollider, Collider *otherCollider) {
    return TRUE;
}
