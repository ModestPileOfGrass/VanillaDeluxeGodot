#include "ov098/hanging_strip_block.h"
#include "main/smoothed_value.h"
#include "ov010/content_object.h"
#include "main/sound_requests.h"
#include "ov000/reactive_object.h"
#include "ov000/tile_map_view_ov000.h"
#include "types.h"
#include "fixed12.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/file_slot_loading.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "model_material_set.h"
#include "ov098/common.h"
#include "ov011/slot_player_state.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "main/file_slot.h"
#include "main/plane_vector.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "autoload_3/scratch_matrix.h"
#include "ov000/tile_contact_find.h"
#include "ov010/common.h"
#include "itcm/tile_contact_itcm.h"
#include "heap_block_free_and_resize.h"
#include "timing.h"
#include "main/sound_ids.h"
#include "func_step.h"

ProcessKindRecord gStripRecord = {{CreateHangingStripBlock, 0x102, 0xab}, LoadHangingStripBlockFiles};
HangingStripBlockFn gStripDefaultFuncEntry = &HangingStripBlock::AdvanceResolveStrikeBreakAndSide;
HangingStripBlockFn gStripStruckFuncEntry = &HangingStripBlock::AdvanceStripOffsetThenDefault;

static inline s8 *GetSignPointerByDirection(s16 i) {
    return &gSignByDirection[i];
}

inline ModelObject::~ModelObject() {}

BoundsRecord gStripBoundsRecord = {-0x8000,
                                   0x8000,
                                   0x8000,
                                   -0x8000,
                                   HangingStripBlock::RecordContactAndScoreChain,
                                   (BoundsContactFn) HangingStripBlock::RecordVerticalStrikeAndBreak,
                                   (BoundsContactFn) HangingStripBlock::RecordSideAndBreakOnGiant};

const u16 gStripBreakValues[2] = {3, 6};

const s32 gStripSideOffsets[2] = {0x2000, -0x2000};

HangingStripBlockFn gStripBrokenFuncEntry = &HangingStripBlock::AdvanceBroken;

const u8 gStripTimerValues[4] = {7, 0xf, 0x17, 0x1f};

Process *CreateHangingStripBlock(void) {
    return new HangingStripBlock();
}

void HangingStripBlock::RecordContactAndScoreChain(HangingStripBlock *self, ColliderObject *contactObject) {
    BOOL isPlayer = contactObject->mGroup == 1;
    if (isPlayer) {
        SlotPlayerState *player = (SlotPlayerState *) contactObject;
        s8 contactSlot = contactObject->mOwnerSlot;
        self->mContactSlots[contactSlot] = contactSlot;
        self->mUnk_a9e = 1;
        if (player->mPower == SLOT_PLAYER_STATE_POWER_GIANT) {
            self->mBreakSlots[contactSlot] = contactSlot;
            self->mBreakCodes[contactSlot] = BLOCK_BREAK_CODE_CONTACT_BY_GIANT;
            self->mIsBreakPending = 1;
        }
        if ((player->mMotionFlags & PLAYER_FLAG_GROUND_POUND_DIVE) != 0) {
            self->mStrikeKind = BLOCK_STRIKE_KIND_GROUND_POUND_DIVE;
        }
    }
    BOOL isKindTwo = contactObject->mGroup == WORLD_OBJECT_GROUP_REACTIVE_OBJECT;
    if (!isKindTwo) {
        return;
    }
    ReactiveObject *reactiveObject = (ReactiveObject *) contactObject;
    if (reactiveObject->mBehaviorState == BEHAVIOR_STATE_BEING_CARRIED) {
        return;
    }
    if (reactiveObject->mKindNumber == 250) {
        return;
    }
    if (self->mIsVerticalContact == 0) {
        return;
    }
    if ((reactiveObject->mFlags & 1) != 0) {
        reactiveObject->mFlags = reactiveObject->mFlags & ~1;
        u8 scoreKind = reactiveObject->mScoreKind;
        u8 chainCount = self->mChainCount;
        if (scoreKind != 2) {
            if (scoreKind == 0) {
                self->AddScoreAtOffsetUnlessTwoSlots(chainCount, 0, 0x18000, 0);
            } else {
                self->AddScoreAtOffset(chainCount, 0, 0x18000, 0);
            }
        }
        if (chainCount < 8) {
            chainCount = chainCount + 1;
        }
        self->mChainCount = chainCount;
    }
    reactiveObject->mPendingReactions |= PENDING_REACTION_HAZARD;
    reactiveObject->mHazardSide = ((reactiveObject->mPos.x - self->mPos.x) & 0x80000000) >> 31;
}

void HangingStripBlock::RecordVerticalStrikeAndBreak(HangingStripBlock *self, ColliderObject *contactObject) {
    BOOL isPlayer = contactObject->mGroup == 1;
    if (!isPlayer) {
        return;
    }
    s8 contactSlot = contactObject->mOwnerSlot;
    SlotPlayerState *player = (SlotPlayerState *) contactObject;
    if (player->mPower == SLOT_PLAYER_STATE_POWER_GIANT) {
        self->mBreakSlots[contactSlot] = contactSlot;
        self->mBreakCodes[contactSlot] = BLOCK_BREAK_CODE_VERTICAL_STRIKE;
        self->mIsBreakPending = 1;
    }
    self->mVerticalContactSlots[contactSlot] = contactSlot;
    self->mIsVerticalContact = 1;
    self->mStrikeKind = BLOCK_STRIKE_KIND_VERTICAL_CONTACT;
}

void HangingStripBlock::RecordSideAndBreakOnGiant(HangingStripBlock *self, ColliderObject *contactObject) {
    BOOL isPlayer = contactObject->mGroup == 1;
    if (!isPlayer) {
        return;
    }
    s8 contactSlot = contactObject->mOwnerSlot;
    u32 sideBit = ((contactObject->mPos.x - self->mPos.x) & 0x80000000) >> 31;
    self->mSideContactCode = sideBit + 1;
    self->mSideContactSlots[contactSlot] = contactSlot;
    SlotPlayerState *player = (SlotPlayerState *) contactObject;
    if (player->mPower == SLOT_PLAYER_STATE_POWER_GIANT) {
        self->mBreakSlots[contactSlot] = contactSlot;
        self->mBreakCodes[contactSlot] = sideBit ^ 1;
        self->mIsBreakPending = 1;
    }
}

BOOL LoadHangingStripBlockFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_I_HATENA_NORMAL_NSBMD, 0);
    AcquireHeapFileInActiveSlots(0xc50b0528, 0);
    return TRUE;
}

BOOL HangingStripBlock::SetCurrentFunc(HangingStripBlockFn *newFuncEntry) {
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

BOOL HangingStripBlock::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFuncEntry == NULL) {
        SetCurrentFunc(&gStripDefaultFuncEntry);
    }
    return (this->*(*mCurrentFuncEntry))();
}

void HangingStripBlock::CreateContentAndSetPointValue() {
    Vector createPos(mPos.x, mPos.y, 0);
    s32 strikeCode = mStrikeKind == BLOCK_STRIKE_KIND_VERTICAL_CONTACT ? 2 : 3;
    u32 contentFlags = 0x20000000;
    if (mContentKind == CONTENT_MUSHROOM) {
        contentFlags = 0;
    }
    mContentObjectId =
        CreateContentObjectBySlotSide(&createPos, mContentKind, mStrikerSlot, contentFlags | (strikeCode << 18), 0, 0)
            ->mId;
    SetPointValue(mStartPos.mX, mStartPos.mY, 1);
    if (mContentKind == CONTENT_TRANSIENT_ONLY) {
        gTileMapView->MarkTileChanged(mTilePos.mX, mTilePos.mY);
    }
}

void HangingStripBlock::UpdateContentOffsetAndPos() {
    if (mContentDirection == 0) {
        return;
    }
    mContentObject = (ContentObject *) FindObjectById(mContentObjectId);
    ContentObject *contentObject = mContentObject;
    if (contentObject == NULL) {
        mContentDirection = 0;
        return;
    }
    if (mContentDirection == BLOCK_STRIKE_KIND_VERTICAL_CONTACT) {
        mContentOffsetY = mContentOffsetY + 0x500;
        if (mContentOffsetY >= 0x10000) {
            mContentOffsetY = 0x10000;
            mContentDirection = 0;
            contentObject->mIsOffsetDone = 1;
        }
    } else {
        mContentOffsetY = mContentOffsetY - 0x500;
        if (mContentOffsetY <= -0x10000) {
            mContentOffsetY = -0x10000;
            mContentDirection = 0;
            contentObject->mIsOffsetDone = 1;
        }
    }
    s32 contentVertical = mPos.y - 0x8000 + mContentOffsetY;
    ContentObject *targetObject = mContentObject;
    targetObject->mPos.x = mPos.x;
    targetObject->mPos.y = contentVertical;
    targetObject->mPos.z = 0;
}

void HangingStripBlock::KnockBackSlot(s32 slot) {
    SlotPlayer *slotObject = GetObjectBySlot(slot);
    PlaneVector knockVector(
        *GetSignPointerByDirection((vu8) ((slotObject->mPos.x - mPos.x & 0x80000000) >> 31)) * 0xc00, 0x3000);
    slotObject->TryKnockBackHeavy(&knockVector, 0);
}

void HangingStripBlock::KnockBackContactSlots() {
    if (mContactSlots[0] != -1) {
        KnockBackSlot(mContactSlots[0]);
    }
    if (mContactSlots[1] != -1) {
        KnockBackSlot(mContactSlots[1]);
    }
}

BOOL HangingStripBlock::ResolveStrikeBreakAndSide() {
    s8 breakCode;
    if (mIsBreakPending != 0) {
        s8 firstBreakSlot = mBreakSlots[0];
        if (firstBreakSlot != -1) {
            mStrikerSlot = firstBreakSlot;
            breakCode = mBreakCodes[0];
        }
        s8 secondBreakSlot = mBreakSlots[1];
        if (secondBreakSlot != -1) {
            mStrikerSlot = secondBreakSlot;
            breakCode = mBreakCodes[1];
        }
        mStripScaleTarget = 0x1000;
        mIsShrinkPending = 1;
        mFirstTimer = 0;
        mIsHidden = 1;
        mBounds.RemoveFromList();
        SetCurrentFunc(&gStripBrokenFuncEntry);
        CreateTimedBumpAndAddScore(mPos.x, mPos.y, breakCode, 0, 1, mStrikerSlot, gStripBreakValues[mIsUsed]);
        AddGaugeValueClamped(mStrikerSlot, 10);
        return FALSE;
    }
    if (mStrikeKind != 0) {
        if (mIsUsed == 0) {
            s8 firstStrikeSlot = mVerticalContactSlots[0];
            if (firstStrikeSlot != -1) {
                mStrikerSlot = firstStrikeSlot;
            }
            s8 secondStrikeSlot = mVerticalContactSlots[1];
            if (secondStrikeSlot != -1) {
                mStrikerSlot = secondStrikeSlot;
            }
            mContentDirection = mStrikeKind;
            mContentOffsetY = 0;
            CreateContentAndSetPointValue();
            mIsUsed = 1;
            *mEntryFlagsPointer |= 2;
            if (mContentKind == CONTENT_MUSHROOM) {
                mContentDirection = 0;
            }
        }
        if (mStrikeKind == BLOCK_STRIKE_KIND_VERTICAL_CONTACT) {
            mSideKind = 0;
            mStrip.StartLengthShrink();
            KnockBackContactSlots();
            SetCurrentFunc(&gStripStruckFuncEntry);
            return TRUE;
        }
    }
    u8 sideContactCode = mSideContactCode;
    if (sideContactCode != 0) {
        if (sideContactCode - 1 != 0) {
            mSideKind = 2;
        } else {
            mSideKind = 3;
        }
        SetCurrentFunc(&gStripStruckFuncEntry);
        if (mSecondTimer == 0) {
            mSecondTimer = 0x10;
            StartSoundId(SE_EMY_KAME_KERU, &mPos);
        }
        return TRUE;
    }
    return FALSE;
}

BOOL HangingStripBlock::AdvanceResolveStrikeBreakAndSide() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
    } else if (step != FUNC_STEP_EXIT) {
        ResolveStrikeBreakAndSide();
    }
    return TRUE;
}

BOOL HangingStripBlock::AdvanceStripOffsetThenDefault() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        mStripOffsetTimer = 4;
    } else if (step != FUNC_STEP_EXIT) {
        ResolveStrikeBreakAndSide();
        if (mStripOffsetTimer != 0) {
            mStripOffsetTimer = mStripOffsetTimer - 1;
            if (mSideKind != 0) {
                mStrip.mSideOffset = gStripSideOffsets[mSideKind - 2];
            } else {
                mStrip.StartLengthShrink();
            }
        } else {
            if (mSideKind != 0) {
                mStrip.mSideOffset = 0;
            } else {
                mStrip.StartLengthShrink();
            }
            SetCurrentFunc(&gStripDefaultFuncEntry);
        }
    }
    return TRUE;
}

BOOL HangingStripBlock::AdvanceBroken() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        mUnk_a70 = 0;
    }
    return TRUE;
}

void HangingStripBlock::UpdateStripScaleState() {
    if (mIsHidden != 0) {
        return;
    }
    if (mStripScaleTarget == 0x4800) {
        if (mUnk_a70 != 0) {
            if (mIsShrinkPending == 0) {
                mStripScaleTarget = 0x1000;
                mIsShrinkPending = 1;
                mFirstTimer = 0xf0;
            }
        } else if (mFlagHandles != 0) {
            if ((mFlagMask & gFlags) == 0) {
                mStripScaleTarget = 0x1000;
                mIsShrinkPending = 1;
                mFirstTimer = gStripTimerValues[(AdvanceRandomAndSetCallerWrapper() >> 16) & 3];
            }
        }
    }
    if (mStripScaleTarget != 0x1000) {
        return;
    }
    BOOL shouldStretch = FALSE;
    if (mUnk_a70 == 0) {
        if (mFlagHandles != 0) {
            if ((mFlagMask & gFlags) != 0) {
                shouldStretch = TRUE;
            }
        }
    }
    if (shouldStretch == FALSE) {
        return;
    }
    mVisible = 1;
    mStripScale = 0x4800;
    mStripScaleTarget = mStripScale;
    mIsShrinkPending = 0;
    mFirstTimer = 0;
    mIsStretched = 1;
}

void HangingStripBlock::UpdateStripScaleThenEnd() {
    if (mIsShrinkPending == 0) {
        return;
    }
    if (mFirstTimer != 0) {
        return;
    }
    mStripScale = mStripScale - 0x400;
    if (mStripScale > 0x1000) {
        return;
    }
    mStripScale = 0x1000;
    mIsShrinkPending = 0;
    mIsStretched = 0;
    if (mUnk_a70 != 0) {
        return;
    }
    if (mContentDirection != 0) {
        mContentObject = (ContentObject *) FindObjectById(mContentObjectId);
        ContentObject *contentObject = mContentObject;
        if (contentObject != NULL) {
            contentObject->mIsOffsetDone = 1;
        }
    }
    RequestEnd();
}

BOOL HangingStripBlock::TryCreateModelsOrLocateTexture() {
    if (mModel.InitModelRenderObject(FindSlotFileData(FILE_ENEMY_I_HATENA_NORMAL_NSBMD), 0, 0) == 0) {
        return FALSE;
    }
    return mIHatenaBlockNsbmd.InitModelRenderObject(FindSlotFileData(0xc50b0528), 0, 0) != 0;
}

s32 HangingStripBlock::TryInitOnCreate() {
    mTilePos.mX = mPos.x >> 12;
    mTilePos.mY = -(mPos.y >> 12);
    mStartPos.mX = mPos.x;
    mStartPos.mY = mPos.y;
    if (gTileMapView->IsTileChanged(mTilePos.mX, mTilePos.mY) != 0) {
        return FALSE;
    }
    if (TryCreateFittedHeap(0x40, gProcessHeap) == 0) {
        return FALSE;
    }
    CombineOrClearAllMaterialFlags(mModel.mModelResource, 1, 0x80);
    CombineOrClearAllMaterialFlags(mModel.mModelResource, 1, 0x400);
    CombineOrClearAllMaterialFlags(mIHatenaBlockNsbmd.mModelResource, 1, 0x80);
    CombineOrClearAllMaterialFlags(mIHatenaBlockNsbmd.mModelResource, 1, 0x400);
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    u32 param = mCreationParam;
    if (GetPointValue(mStartPos.mX, mStartPos.mY) != 0) {
        mContentKind = 0;
    } else {
        mContentKind = param & 0x1f;
    }
    u16 stretchedCount = 0;
    mIsStretched = 0;
    mUnk_a70 = 0;
    if (gCreationFlagHandles.mFlagHandles == 0 || (gCreationFlagMask & gFlags) != 0) {
        stretchedCount++;
    }
    if (mUnk_a70 != 0) {
        stretchedCount = 0;
    }
    mPos.y += 0x80000;
    Vector stripPos(mPos.x, mPos.y + 0x8000, mPos.z);
    mStrip.InitAtPosition(&stripPos, 1);
    if (stretchedCount != 0) {
        mStripScale = 0x4800;
    } else {
        mVisible = 0;
        mStripScale = 0x1000;
    }
    mStripScaleTarget = mStripScale;
    mStrip.mTargetLengthScale = mStripScale;
    PlaneVector endPoint;
    u16 endAngle;
    mStrip.GetPointPastEndAndAngle(&endPoint.mX, &endPoint.mY, &endAngle, 0x1000);
    mPos.x = endPoint.mX;
    mPos.y = endPoint.mY;
    mBoundsScale.x = mScale.x;
    mBoundsScale.y = mScale.y;
    mBoundsScale.z = mScale.z;
    mBounds.InitFromRecord(this, &gStripBoundsRecord, 0, 0, &mBoundsScale);
    mBounds.mTileValue = TILE_VALUE_STRIKE_USES_BREAK_TABLE;
    mBounds.mOptionFlags = BOUNDS_OPTION_FLAG_NO_BUMP;
    mBounds.AddToList();
    mUnk_a5c = mPos.y;
    mUnk_a80 = 0;
    mUnk_a68 = 0;
    mStripOffsetTimer = 0;
    mIsUsed = 0;
    mIsHidden = 0;
    mSideKind = 0;
    mContentDirection = 0;
    mIsShrinkPending = 0;
    mStrikeKind = 0;
    mChainCount = 1;
    mEndBoundsSize.mX = 0xc0;
    mEndBoundsSize.mY = 0x100;
    mBoundsOffset.mX = 0;
    mBoundsOffset.mY = 0;
    mViewBoundsSize.mX = 0;
    mViewBoundsSize.mY = 0;
    if ((*gLastEntryFlagsPointer & 2) != 0) {
        mIsUsed = 1;
    }
    SetCurrentFunc(&gStripDefaultFuncEntry);
    return TRUE;
}

BOOL HangingStripBlock::AdvanceNormalState() {
    if (mUnk_a7c != 0) {
        mUnk_a7c = mUnk_a7c - 1;
    }
    mStrip.Update();
    PlaneVector endPoint;
    u16 endAngle;
    mStrip.GetPointPastEndAndAngle(&endPoint.mX, &endPoint.mY, &endAngle, 0x1000);
    mPos.x = endPoint.mX;
    mPos.y = endPoint.mY;
    AdvanceCurrentFuncOrDefault();
    UpdateStripScaleState();
    UpdateStripScaleThenEnd();
    mStrip.mTargetLengthScale = mStripScale;
    UpdateContentOffsetAndPos();
    mBounds.RefreshBounds();
    mIsVerticalContact = 0;
    mSideContactCode = 0;
    mUnk_a9e = 0;
    mStrikeKind = 0;
    mContactSlots[0] = -1;
    mContactSlots[1] = -1;
    mVerticalContactSlots[0] = -1;
    mVerticalContactSlots[1] = -1;
    mSideContactSlots[0] = -1;
    mSideContactSlots[1] = -1;
    mBreakSlots[0] = -1;
    mBreakSlots[1] = -1;
    mIsBreakPending = 0;
    if (mIsStretched == 0) {
        RequestEndIfOutOfBounds(0);
    }
    return TRUE;
}

s32 HangingStripBlock::DrawObject() {
    mStrip.Draw();
    if (mIsHidden == 0) {
        Vector drawPos = mPos;
        Rotation drawAngles = mRotation;
        if (mIsUsed == 0) {
            drawPos.y += 0x8000 - (FX_SinCosTable_[(((u16) mRotation.mAngleX >> 4) << 1) + 1] << 3);
            WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
            ConcatRotationsYXZ(&gScratchMatrix, drawAngles.mAngleX, drawAngles.mAngleY, drawAngles.mAngleZ);
            mModel.mDrawMatrix = gScratchMatrix;
            mModel.DrawWithScale(&mScale);
        } else {
            WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
            ConcatRotationsYXZ(&gScratchMatrix, drawAngles.mAngleX, drawAngles.mAngleY, drawAngles.mAngleZ);
            mIHatenaBlockNsbmd.mDrawMatrix = gScratchMatrix;
            mIHatenaBlockNsbmd.DrawWithScale(&mScale);
        }
    }
    return TRUE;
}

s32 HangingStripBlock::Release() {
    mBounds.RemoveFromList();
    return TRUE;
}
