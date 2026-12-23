#include "ov054/flying_random_block.h"
#include "main/save_blocks.h"
#include "fixed12.h"
#include "main/sound_requests.h"
#include "ov054/common.h"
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
#include "autoload_3/scratch_matrix.h"
#include "autoload_3/course_tables_rect_entries.h"
#include "main/display_and_geometry_init.h"
#include "main/file_slot_loading.h"
#include "main/kind_overlays.h"
#include "ov000/tile_contact_tile_pairs.h"
#include "ov000/tile_contact.h"
#include "ov000/tile_map_view_ov000.h"
#include "ov000/tile_contact_find.h"
#include "ov010/common.h"
#include "itcm/tile_contact_itcm.h"
#include "ov010/model_projectile.h"
#include "ov010/transient.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "model_material_set.h"
#include "ov000/world_object.h"
#include "timing.h"
#include "main/sound_ids.h"

static inline u32 GetLowFifteenBits(u32 value) {
    return value & 0x7fff;
}

inline FlyingRandomBlockEndTestFn FlyingRandomBlock::IsFarFromSlotObjectFunc() {
    return &FlyingRandomBlock::IsFarFromSlotObject;
}
Process *CreateFlyingRandomBlock(void) {
    return new FlyingRandomBlock();
}

BOOL LoadFlyingRandomBlockFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_PATA_BLOCK_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_PATA_BLOCK_NSBCA, 0);
    AcquireHeapFileInActiveSlots(0xc50b0528, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_I_HATENA_PATA_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_PATA_BLOCK_NSBTP, 0);
    return TRUE;
}

BOOL FlyingRandomBlock::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *nsbmdFileData = FindSlotFileData(FILE_ENEMY_PATA_BLOCK_NSBMD);
    NNSG3dResFileHeader *nsbcaFileData = FindSlotFileData(FILE_ENEMY_PATA_BLOCK_NSBCA);
    if (mPataBlockNsbmdAndNsbca.TryInitModelAndAnm(nsbmdFileData, nsbcaFileData, 0, 0, 0) == 0) {
        return FALSE;
    }
    NNSG3dResFileHeader *nsbtpFileData = FindSlotFileData(FILE_ENEMY_PATA_BLOCK_NSBTP);
    if (((AnimationHolder *) &mPataBlockNsbtp)
            ->InitAnimationObject(&mPataBlockNsbmdAndNsbca.mRenderObject, nsbtpFileData, 0,
                                  mPataBlockNsbmdAndNsbca.mTextureResource) == 0) {
        return FALSE;
    }
    if (mIHatenaPataNsbmd.InitModelRenderObject(FindSlotFileData(FILE_ENEMY_I_HATENA_PATA_NSBMD), 0, 0) == 0) {
        return FALSE;
    }
    return mIHatenaBlockNsbmd.InitModelRenderObject(FindSlotFileData(0xc50b0528), 0, 0) != 0;
}

void FlyingRandomBlock::SetCurrentFunc(FlyingRandomBlockCurrentFn newFunc, s32 funcArg) {
    if (mCurrentFunc != 0) {
        mCurrentFuncStep = -1;
        (this->*mCurrentFunc)(funcArg);
    }
    mCurrentFunc = newFunc;
    mCurrentFuncStep = 0;
    (this->*mCurrentFunc)(funcArg);
}

void FlyingRandomBlock::AdvanceCurrentFunc(s32 funcArg) {
    (this->*mCurrentFunc)(funcArg);
}

BOOL FlyingRandomBlock::AdvanceFlying(s32 funcArg) {
    if (mCurrentFuncStep == 0) {
        mWaveAnglePerCall = 0x200;
        mPataBlockNsbmdAndNsbca.StartAnimation(0, 0, 0x800, 0);
        mIsInFlaggedTileOrBelowLimit = 0;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != -1) {
        s8 isInFlaggedTileOrBelowLimit = IsInFlaggedTileOrBelowLimit(mPosBeforeWave.x, mPosBeforeWave.y, NULL, -1);
        if (isInFlaggedTileOrBelowLimit != mIsInFlaggedTileOrBelowLimit) {
            if (isInFlaggedTileOrBelowLimit != 0) {
                mWaveAnglePerCall = 0x100;
                if (mVelocity.x > 0) {
                    mVelocity.x = 0x500;
                } else if (mVelocity.x < 0) {
                    mVelocity.x = -0x500;
                }
                mPataBlockNsbmdAndNsbca.StartAnimation(1, 0, 0x800, 0);
            } else {
                mWaveAnglePerCall = 0x200;
                if (mVelocity.x > 0) {
                    mVelocity.x = 0xa00;
                } else if (mVelocity.x < 0) {
                    mVelocity.x = -0xa00;
                }
                mPataBlockNsbmdAndNsbca.StartAnimation(0, 0, 0x800, 0);
            }
            mIsInFlaggedTileOrBelowLimit = isInFlaggedTileOrBelowLimit;
        }
        u32 holdTimerIndex = (mCreationParam >> 20) & 0xf;
        if (holdTimerIndex != 0) {
            mHoldTimer = mHoldTimer - 1;
            if (mHoldTimer <= 0) {
                mVelocity.x = -mVelocity.x;
                mSavedVelocityX = mVelocity.x;
                mHoldTimer = gFlyingRandomHoldTimerStartValues[holdTimerIndex];
            }
        }
        AdvanceWavePosition();
        mPataBlockNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL FlyingRandomBlock::AdvanceBumpUp(s32 funcArg) {
    Vector *posBeforeWavePtr = &mPosBeforeWave;
    if (mCurrentFuncStep == 0) {
        mVelocity.x = 0;
        mVelocity.y = 0x2000;
        mVelocity.z = 0;
        posBeforeWavePtr->x = mPos.x;
        posBeforeWavePtr->y = mPos.y;
        posBeforeWavePtr->z = mPos.z;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != -1) {
        mVelocity.y = mVelocity.y - 0x480;
        if (mVelocity.y <= -0x2000) {
            mVelocity.y = -0x2000;
        }
        mPos.y = mPos.y + mVelocity.y;
        if (mPos.y <= posBeforeWavePtr->y) {
            mPos.x = posBeforeWavePtr->x;
            mPos.y = posBeforeWavePtr->y;
            mPos.z = posBeforeWavePtr->z;
            SetCurrentFunc(&FlyingRandomBlock::AdvanceUsedBlock, 1);
        }
    }
    return TRUE;
}

const s32 gFlyingRandomHoldTimerStartValues[3] = {0, 0x180, 0x199};  // PORT: C++ linkage, as in the header
inline FlyingRandomBlockCurrentFn FlyingRandomBlock::AdvanceBumpUpFunc() {
    return &FlyingRandomBlock::AdvanceBumpUp;
}
const TileBoundsRecord gFlyingRandomSideBounds = {TILE_BOUNDS_RECORD_FLAGS_BOTH_HIGH_BITS, 0x18000, 0x8000};  // PORT: C++ linkage, as in the header
BOOL FlyingRandomBlock::AdvanceUsedBlock(s32 funcArg) {
    if (mCurrentFuncStep == 0) {
        mBounds.mOptionFlags = 0;
        mBounds.mOptionFlags = BOUNDS_OPTION_FLAG_NO_BUMP;
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVelocity.z = 0;
        mRemovesBoundsOnPause = 1;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    }
    return TRUE;
}

BOOL FlyingRandomBlock::AdvanceWavePosition() {
    s32 waveOffsetY = MUL_FIXED12_ROUNDED(FX_SinIdx(mWaveAngle), 0x10000);
    mPosBeforeWave += *&mVelocity;
    mPos.x = mPosBeforeWave.x;
    mPos.y = mPosBeforeWave.y + waveOffsetY;
    mPos.z = mPosBeforeWave.z;
    mWaveAngle = (mWaveAngle + mWaveAnglePerCall) & 0xffff;
    if (((mCreationParam >> 12) & 0xf) == 1) {
        s32 waveAngle = mWaveAngle;
        s32 previousWaveAngle = waveAngle - mWaveAnglePerCall;
        if (waveAngle >= 0x8000 && previousWaveAngle < 0x8000) {
            mVelocity.x = -mVelocity.x;
            mSavedVelocityX = mVelocity.x;
        }
    }
    return TRUE;
}

BOOL FlyingRandomBlock::TryStartStrike(s32 strikeCode) {
    if (mContentIndex == 2) {
        gTileMapView->MarkTileChanged(mTilePos.mX, mTilePos.mY);
    }
    if (TryCreateContent(strikeCode) == 0) {
        return FALSE;
    }
    mDefeated = 1;
    if (strikeCode == 0x80000) {
        SetCurrentFunc(&FlyingRandomBlock::AdvanceBumpUp, strikeCode);
    } else {
        SetCurrentFunc(&FlyingRandomBlock::AdvanceUsedBlock, strikeCode);
    }
    return TRUE;
}

const Vec3 gFlyingRandomWallSideBounds = {-1073741824, 0x18000, 0x8000};  // PORT: C++ linkage, as in the header
BOOL FlyingRandomBlock::TryCreateContent(s32 strikeCode) {
    FlyingRandomBlockCurrentFn flyingFunc = &FlyingRandomBlock::AdvanceFlying;
    BOOL isFlying = mCurrentFunc == flyingFunc;
    if (isFlying == 0) {
        return FALSE;
    }
    if (strikeCode == 0x80000 && mTileContact.RefreshContactFlags(0) != 0) {
        strikeCode = 0xc0000;
    } else if (strikeCode == 0xc0000 && mTileContact.RefreshTopContactFlags(0) != 0) {
        strikeCode = 0x80000;
    }
    Vector contentPosition;
    if (strikeCode == 0x80000) {
        contentPosition.SetComponents(mPos.x, mPos.y + 0x3000, mPos.z);
    } else {
        contentPosition.SetComponents(mPos.x, mPos.y, mPos.z);
    }
    s32 wallSide = FindWallSide();
    mSavedVelocityX = mVelocity.x;
    u8 contentKind = gFlyingRandomContentKinds[mContentIndex];
    if (wallSide < 0) {
        if (contentKind == 5) {
            contentPosition.y = contentPosition.y - 0x2000;
        } else if (contentKind == 7) {
            contentPosition.y = contentPosition.y - 0x3000;
            contentPosition.z = contentPosition.z - 0x4000;
        }
        CreateContentObjectBySlotSide(&contentPosition, contentKind, mStrikerSlot, strikeCode, 0, 1);
    } else {
        u32 contentParam = 0x50000000;
        if (strikeCode != 0x80000) {
            if (strikeCode == 0xc0000) {
                contentParam = 0x60000000;
            }
        }
        CreateContentObjectWithSound(&contentPosition, contentKind, mStrikerSlot, contentParam, wallSide);
    }
    RemoveMatchingRoamingEntry(1);
    return TRUE;
}

const s8 gFlyingRandomContentIndices[2][10] = {{0, 0, 0, 3, 3, 3, 2, 1, 1, 1},  // PORT: C++ linkage, as in the header
                                                          {0, 0, 3, 3, 4, 4, 4, 4, 1, 1}};
ProcessKindRecord gFlyingRandomBlockRecord = {{CreateFlyingRandomBlock, 0x105, 0x105}, LoadFlyingRandomBlockFiles};
s32 FlyingRandomBlock::FindWallSide() {
    static TileContact tileContact;
    Vec3 sideBounds = gFlyingRandomWallSideBounds;
    for (s32 passIndex = 0; passIndex < 2; passIndex++) {
        tileContact.SetBoundsFromObject(this, NULL, NULL, (TileBoundsRecord *) &sideBounds, NULL);
        s32 velocityX = -0x1000;
        if (tileContact.RefreshSideContactFlags(&velocityX, 0) != 0) {
            return 0;
        }
        velocityX = 0x1000;
        if (tileContact.RefreshSideContactFlags(&velocityX, 0) != 0) {
            return 1;
        }
        sideBounds.y = sideBounds.y - 0x10000;
    }
    return -1;
}

s32 FlyingRandomBlock::TryInitOnCreate() {
    mTilePos.mX = mPos.x >> 12;
    mTilePos.mY = -(mPos.y >> 12);
    if (gTileMapView->IsTileChanged(mTilePos.mX, mTilePos.mY) != 0) {
        return 0;
    }
    if (TryCreateFittedHeap(0x80, gProcessHeap) == 0) {
        return 0;
    }
    mPataBlockNsbtp.mHolder.mAnimationObject->mFrame = 0x1000;
    if (((mCreationParam >> 12) & 0xf) == 2) {
        mSavedVelocityX = 0;
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVelocity.z = 0;
    } else if (((mCreationParam >> 8) & 1) != 0) {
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
    FlyingRandomBlockEndTestFn endTestFuncs[3];
    endTestFuncs[0] = &FlyingRandomBlock::IsFarFromPlayerOrMovingAway;
    endTestFuncs[1] = IsFarFromSlotObjectFunc();
    endTestFuncs[2] = &FlyingRandomBlock::IsFarFromPlayer;
    mEndTestFunc = endTestFuncs[(mCreationParam >> 12) & 0xf];
    RefreshContentIndex();
    mWaveAngle = 0;
    mPosBeforeWave.x = mPos.x;
    mPosBeforeWave.y = mPos.y;
    mPosBeforeWave.z = mPos.z;
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mRemovesBoundsOnPause = 0;
    mCallbackTimer = 0;
    SetupBounds();
    mTileContact.SetBoundsFromObject(this, &gFlyingRandomTopBounds, &gFlyingRandomUndersideBounds,
                                     &gFlyingRandomSideBounds, NULL);
    mUnk_606 = 0;
    mChildId = 0;
    u32 holdTimerNibble = (mCreationParam >> 20) & 0xf;
    if (holdTimerNibble == 1) {
        mHoldTimer = 0xc0;
    } else if (holdTimerNibble == 2) {
        mHoldTimer = 0x199;
    }
    mEndBoundsSize.mX = 0x100;
    mEndBoundsSize.mY = 0x60;
    mBoundsOffset.mX = 0;
    mBoundsOffset.mY = 0x10;
    mViewBoundsSize.mX = 0;
    mViewBoundsSize.mY = 0;
    mIsDestroyed = 0;
    mRemovesBoundsOnPause = 0;
    mCallbackTimer = -1;
    mUnk_604 = 1;
    SetCurrentFunc(&FlyingRandomBlock::AdvanceFlying, 1);
    return 1;
}

void FlyingRandomBlock::RefreshContentIndex() {
    s32 contentTableRow = mCreationParam & 1;
    u32 randomValue = AdvanceRandomAndSetCaller();
    u32 scaledRandomValue = (vu32) (randomValue & 0x7fff) * 0x7fff >> 15;
    s32 allowsContentIndexOne = gSaveCache.mUnk_3c;
    const s8 *contentRow = gFlyingRandomContentIndices[0] + contentTableRow * 10;
    s8 contentIndex = contentRow[scaledRandomValue % 10];
    if (allowsContentIndexOne == 0 && contentIndex == 1) {
        if (contentTableRow == 0) {
            u32 rowZeroRandom = AdvanceRandomAndSetCaller();
            u32 rowZeroScaled = (vu32) (GetLowFifteenBits(rowZeroRandom) * 0x7fff) >> 15;
            contentIndex = gFlyingRandomContentIndices[0][rowZeroScaled % 7];
        } else if (contentTableRow == 1) {
            u32 rowOneRandom = AdvanceRandomAndSetCaller();
            u32 rowOneScaled = (rowOneRandom & 0x7fff) * 0x7fff >> 15;
            contentIndex = gFlyingRandomContentIndices[1][rowOneScaled & 7];
        }
    }
    mContentIndex = contentIndex;
}

void FlyingRandomBlock::SetupBounds() {
    BoundsRecord boundsRecord;
    boundsRecord.mLeft = -0x8000;
    boundsRecord.mTop = 0xf000;
    boundsRecord.mRight = 0x6000;
    boundsRecord.mBottom = 0;
    boundsRecord.mTopContactFunc = ResolveFlyingRandomTopContact;
    boundsRecord.mUndersideContactFunc = (BoundsContactFn) ResolveFlyingRandomBottomContact;
    boundsRecord.mSideContactFunc = (BoundsContactFn) ResolveFlyingRandomSideContact;
    mBounds.InitFromRecord(this, &boundsRecord, 0, 0, &mScale);
    mBounds.mTileValue = TILE_VALUE_STRIKE_BLOCK;
    mBounds.mOptionFlags = BOUNDS_OPTION_FLAG_NO_BUMP;
    mBounds.AddToList();
}

void ResolveFlyingRandomBottomContact(FlyingRandomBlock *flyingRandomBlock, SlotPlayer *slotPlayer) {
    if (flyingRandomBlock->mCallbackTimer > 0) {
        return;
    }
    if (slotPlayer->mKindNumber != PROCESS_KIND_SLOT_PLAYER) {
        return;
    }
    flyingRandomBlock->mStrikerSlot = slotPlayer->mOwnerSlot;
    BOOL isGiant = slotPlayer->mPower == SLOT_PLAYER_STATE_POWER_GIANT;
    if (isGiant == 0 && slotPlayer->mVelocity.y >= 0) {
        flyingRandomBlock->TryStartStrike(0x80000);
        return;
    }
    if ((slotPlayer->mPrevContactFlags & SLOT_PLAYER_CONTACT_POSITIVE_Y_BLOCKED) != 0) {
        flyingRandomBlock->mRemovesBoundsOnPause = 1;
        flyingRandomBlock->mCallbackTimer = 1;
    }
}

void ResolveFlyingRandomTopContact(FlyingRandomBlock *flyingRandomBlock, SlotPlayer *slotPlayer) {
    if (flyingRandomBlock->mCallbackTimer > 0) {
        return;
    }
    switch (slotPlayer->mKindNumber) {
        case PROCESS_KIND_SLOT_PLAYER: {
            flyingRandomBlock->mStrikerSlot = slotPlayer->mOwnerSlot;
            if ((slotPlayer->mMotionFlags & PLAYER_FLAG_GROUND_POUND_DIVE) != 0) {
                BOOL isGiant = slotPlayer->mPower == SLOT_PLAYER_STATE_POWER_GIANT;
                if (isGiant == 0) {
                    flyingRandomBlock->TryStartStrike(0xc0000);
                    return;
                }
            }
            if ((slotPlayer->mPrevContactFlags & SLOT_PLAYER_CONTACT_POSITIVE_Y_BLOCKED) == 0) {
                return;
            }
            BOOL isGiant = slotPlayer->mPower == SLOT_PLAYER_STATE_POWER_GIANT;
            if (isGiant != 0) {
                slotPlayer->TryResistCrush();
                return;
            }
            flyingRandomBlock->mCallbackTimer = 0x18;
            flyingRandomBlock->mRemovesBoundsOnPause = 1;
            PlaneVector speedVector;
            if (flyingRandomBlock->mSavedVelocityX > 0) {
                speedVector = PlaneVector(-0x800, 0);
            } else if (flyingRandomBlock->mSavedVelocityX < 0) {
                speedVector = PlaneVector(0x800, 0);
            } else if (GetNearestHorizontalSignBit(flyingRandomBlock, &flyingRandomBlock->mPos) != 0) {
                speedVector = PlaneVector(-0x800, 0);
            } else {
                speedVector = PlaneVector(0x800, 0);
            }
            slotPlayer->mMoveSpeed = speedVector.mX;
            slotPlayer->mTargetSpeed = speedVector.mX;
            return;
        }
        case PROCESS_KIND_MET:
        case PROCESS_KIND_CEILING_TOGEZO:
            if (slotPlayer->mOwnerSlot < 0) {
                return;
            }
            flyingRandomBlock->TryStartStrike(0xc0000);
            return;
        case PROCESS_KIND_CONTENT_OBJECT: {
            Vector *slotPlayerPosPtr = &slotPlayer->mPos;
            slotPlayer->mPos.SetComponents(slotPlayerPosPtr->x, flyingRandomBlock->mPos.y + 0x8000,
                                           slotPlayerPosPtr->z);
            return;
        }
        default:
            return;
    }
}

void ResolveFlyingRandomSideContact(FlyingRandomBlock *flyingRandomBlock, SlotPlayer *slotPlayer) {
    if (flyingRandomBlock->mCallbackTimer > 0) {
        return;
    }
    switch (slotPlayer->mKindNumber) {
        case PROCESS_KIND_SLOT_PLAYER: {
            if (GetBlueShellSlideKind(slotPlayer) == 2) {
                flyingRandomBlock->TryStartStrike(0x80000);
                return;
            }
            s32 savedVelocityX = flyingRandomBlock->mSavedVelocityX;
            s32 blockPosX = flyingRandomBlock->mPos.x;
            s32 slotPlayerPosX = slotPlayer->mPos.x;
            if (savedVelocityX < 0) {
                if (slotPlayerPosX + 0x4000 >= blockPosX + 0x8000) {
                    return;
                }
                if ((slotPlayer->mPrevContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_X_BLOCKED) == 0) {
                    return;
                }
                if (flyingRandomBlock->mRemovesBoundsOnPause == 0) {
                    flyingRandomBlock->mVelocity.x = 0xa00;
                    flyingRandomBlock->mCallbackTimer = 1;
                } else {
                    flyingRandomBlock->mCallbackTimer = 0x20;
                }
            } else {
                if (savedVelocityX <= 0) {
                    return;
                }
                if (slotPlayerPosX - 0x4000 <= blockPosX - 0x8000) {
                    return;
                }
                if ((slotPlayer->mPrevContactFlags & SLOT_PLAYER_CONTACT_POSITIVE_X_BLOCKED) == 0) {
                    return;
                }
                if (flyingRandomBlock->mRemovesBoundsOnPause != 0) {
                    flyingRandomBlock->mCallbackTimer = 0x20;
                    return;
                }
                flyingRandomBlock->mVelocity.x = -0xa00;
                flyingRandomBlock->mCallbackTimer = 1;
            }
            return;
        }
        case PROCESS_KIND_TOGEZO:
        case PROCESS_KIND_MET:
        case PROCESS_KIND_KOOPA_TROOPA:
        case PROCESS_KIND_PARATROOPA:
        case PROCESS_KIND_CEILING_TOGEZO:
            if (slotPlayer->mOwnerSlot < 0) {
                return;
            }
            flyingRandomBlock->TryStartStrike(0x80000);
            return;
        default:
            return;
    }
}

BOOL FlyingRandomBlock::AdvanceNormalState() {
    AdvanceCurrentFunc(0);
    if (mCallbackTimer <= 0) {
        if ((mBounds.mContactFlags & BOUNDS_CONTACT_FLAG_BUMP_HIT) != 0) {
            s32 currentSlot = gCurrentSlot;
            if ((u8) (gExecuteBlockedMask & 0x24) != 0) {
                return TRUE;
            }
            s32 invertedNearestHorizontalSignBit = GetNearestHorizontalSignBit(this, &mPos) ^ 1;
            FlyingRandomBlockCurrentFn usedBlockFunc = &FlyingRandomBlock::AdvanceUsedBlock;
            BOOL isUsedBlock = mCurrentFunc == usedBlockFunc;
            s32 transientInitValue;
            if (isUsedBlock) {
                transientInitValue = 0x600;
            } else {
                transientInitValue = 0x300;
            }
            AddGaugeValueClamped((s8) currentSlot, 10);
            AddTransientToPool(0x16, &mPos, 0, 0, mOwnerSlot, transientInitValue | invertedNearestHorizontalSignBit);
            StartSoundId(SE_OBJ_BLOCK_BREAK, &mPos);
            mBounds.RemoveFromList();
            mIsDestroyed = 1;
            RequestEndAndAdjustEntry(1);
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
    if (IsReadyToEnd() != 0) {
        RequestEndAndAdjustEntry(1);
    }
    return TRUE;
}

const TileBoundsRecord gFlyingRandomTopBounds = {TILE_BOUNDS_RECORD_FLAGS_BOTH_HIGH_BITS, 0, -65536};  // PORT: C++ linkage, as in the header
const TileBoundsRecord gFlyingRandomUndersideBounds = {TILE_BOUNDS_RECORD_FLAGS_BOTH_HIGH_BITS, 0, 0x20000};  // PORT: C++ linkage, as in the header
const u8 gFlyingRandomContentKinds[8] = {4, 5, 3, 6, 7, 0, 0, 0};  // PORT: C++ linkage, as in the header
BOOL FlyingRandomBlock::IsReadyToEnd() {
    if ((gCourseSetupFlags & 2) != 0) {
        return FALSE;
    }
    if (GetTileContactMaskedFlags(&mTileContact) != 0) {
        return FALSE;
    }
    if ((u8) (gCourseTables[0].mRecord->mBits & COURSE_TABLE_FLAG_WRAP) != 0) {
        return FALSE;
    }
    return (this->*mEndTestFunc)();
}

BOOL FlyingRandomBlock::IsFarFromPlayerOrMovingAway() {
    if (mPos.x < -0x18000) {
        return TRUE;
    }
    Vector slotObjectPos(GetObjectBySlot(gCurrentSlot)->mPos);
    s32 slotObjectPosX = slotObjectPos.x;
    s32 slotObjectPosY = slotObjectPos.y;
    s32 absDeltaX = mPos.x - slotObjectPosX;
    if (absDeltaX < 0) {
        absDeltaX = -absDeltaX;
    }
    s32 absDeltaY = mPos.y - slotObjectPosY;
    if (absDeltaY < 0) {
        absDeltaY = -absDeltaY;
    }
    if (absDeltaY >= 0x180000) {
        return TRUE;
    }
    if (absDeltaX >= 0x180000) {
        if (mSavedVelocityX < 0) {
            if (mPos.x < slotObjectPosX) {
                return TRUE;
            }
        } else if (mSavedVelocityX > 0) {
            if (mPos.x > slotObjectPosX) {
                return TRUE;
            }
        } else {
            return TRUE;
        }
    }
    return FALSE;
}

BOOL FlyingRandomBlock::IsFarFromSlotObject() {
    Vector slotObjectPos(GetObjectBySlot(gCurrentSlot)->mPos);
    s32 absDeltaX = mPos.x - slotObjectPos.x;
    if (absDeltaX < 0) {
        absDeltaX = -absDeltaX;
    }
    if (absDeltaX >= 0x180000) {
        return TRUE;
    }
    s32 absDeltaY = mPos.y - slotObjectPos.y;
    if (absDeltaY < 0) {
        absDeltaY = -absDeltaY;
    }
    return absDeltaY >= 0x180000;
}

BOOL FlyingRandomBlock::IsFarFromPlayer() {
    Vector slotObjectPos(GetObjectBySlot(gCurrentSlot)->mPos);
    s32 absDeltaX = mPos.x - slotObjectPos.x;
    if (absDeltaX < 0) {
        absDeltaX = -absDeltaX;
    }
    if (absDeltaX >= 0x180000) {
        return TRUE;
    }
    s32 absDeltaY = mPos.y - slotObjectPos.y;
    if (absDeltaY < 0) {
        absDeltaY = -absDeltaY;
    }
    return absDeltaY >= 0x180000;
}

s32 FlyingRandomBlock::DrawObject() {
    Vector drawPos;
    Rotation drawRotation;
    CallWrapPositionFunc(&mPos, &mRotation, 1);
    drawPos.x = mPos.x;
    drawPos.y = mPos.y;
    drawPos.z = mPos.z;
    drawRotation.mAngleX = mRotation.mAngleX;
    drawRotation.mAngleY = mRotation.mAngleY;
    drawRotation.mAngleZ = mRotation.mAngleZ;
    ModelRender *drawnModel;
    FlyingRandomBlockCurrentFn flyingFunc = &FlyingRandomBlock::AdvanceFlying;
    BOOL isFlying = mCurrentFunc == flyingFunc;
    if (isFlying) {
        drawnModel = &mPataBlockNsbmdAndNsbca;
    } else {
        FlyingRandomBlockCurrentFn bumpUpFunc = AdvanceBumpUpFunc();
        BOOL isBumpUp = mCurrentFunc == bumpUpFunc;
        if (isBumpUp) {
            drawPos.y = drawPos.y + 0x8000;
            drawnModel = &mIHatenaPataNsbmd;
        } else {
            FlyingRandomBlockCurrentFn usedBlockFunc = &FlyingRandomBlock::AdvanceUsedBlock;
            BOOL isUsedBlock = mCurrentFunc == usedBlockFunc;
            if (isUsedBlock) {
                drawPos.y = drawPos.y + 0x8000;
                drawnModel = &mIHatenaBlockNsbmd;
            }
        }
    }
    WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
    ConcatRotationsYXZ(&gScratchMatrix, drawRotation.mAngleX, drawRotation.mAngleY, drawRotation.mAngleZ);
    CombineOrClearAllMaterialFlags(drawnModel->mModelResource, 1, 0x80);
    CombineOrClearAllMaterialFlags(drawnModel->mModelResource, 1, 0x400);
    drawnModel->mDrawMatrix = gScratchMatrix;
    drawnModel->DrawWithScale(&mScale);
    return 1;
}

void FlyingRandomBlock::NotifyEndRequested() {}

s32 FlyingRandomBlock::Release() {
    mBounds.RemoveFromList();
    if (mIsDestroyed == 0 && mChildId != 0) {
        Process *childProcess = FindObjectById(mChildId);
        if (childProcess != NULL) {
            childProcess->RequestEnd();
        }
    }
    return 1;
}

BOOL FlyingRandomBlock::IsOutsideView() {
    return FALSE;
}
