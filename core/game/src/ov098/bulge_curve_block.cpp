#include "ov098/bulge_curve_block.h"
#include "main/smoothed_value.h"
#include "ov010/content_object.h"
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
#include "func_step.h"

BulgeCurveBlockFn gCurveDefaultFuncEntry = &BulgeCurveBlock::AdvanceResolveStrikeAndBreak;
BulgeCurveBlockFn gCurveInitialFuncEntry = &BulgeCurveBlock::AdvanceStartCurveWhenFlagged;
const u16 gCurveBreakValues[2] = {3, 6};

static inline s8 *GetSignByDirectionPtr(u8 i) {
    return &gSignByDirection[i];
}

inline ModelObject::~ModelObject() {}

BulgeCurveBlockFn gCurveBrokenFuncEntry = &BulgeCurveBlock::AdvanceEndWhenCurveFinished;

BoundsRecord gCurveBoundsRecord = {-0x8000,
                                   0x8000,
                                   0x8000,
                                   -0x8000,
                                   BulgeCurveBlock::RecordContactAndScoreChain,
                                   (BoundsContactFn) BulgeCurveBlock::RecordVerticalStrikeAndBreak,
                                   (BoundsContactFn) BulgeCurveBlock::RecordSideAndBreakOnGiant};

ProcessKindRecord gCurveRecord = {{CreateBulgeCurveBlock, 0xfa, 0x6a}, LoadBulgeCurveBlockFiles};

Process *CreateBulgeCurveBlock(void) {
    return new BulgeCurveBlock();
}

void BulgeCurveBlock::RecordContactAndScoreChain(BulgeCurveBlock *self, ColliderObject *contactObject) {
    BOOL isPlayer = contactObject->mGroup == 1;
    if (isPlayer) {
        SlotPlayerState *player = (SlotPlayerState *) contactObject;
        s8 contactSlot = contactObject->mOwnerSlot;
        self->mContactSlots[contactSlot] = contactSlot;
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

void BulgeCurveBlock::RecordVerticalStrikeAndBreak(BulgeCurveBlock *self, ColliderObject *contactObject) {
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

void BulgeCurveBlock::RecordSideAndBreakOnGiant(BulgeCurveBlock *self, ColliderObject *contactObject) {
    BOOL isPlayer = contactObject->mGroup == 1;
    if (!isPlayer) {
        return;
    }
    s8 contactSlot = contactObject->mOwnerSlot;
    u32 sideBit = ((contactObject->mPos.x - self->mPos.x) & 0x80000000) >> 31;
    self->mSideContactCode = sideBit + 1;
    SlotPlayerState *player = (SlotPlayerState *) contactObject;
    if (player->mPower == SLOT_PLAYER_STATE_POWER_GIANT) {
        self->mBreakSlots[contactSlot] = contactSlot;
        self->mBreakCodes[contactSlot] = sideBit ^ 1;
        self->mIsBreakPending = 1;
    }
}

BOOL LoadBulgeCurveBlockFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_I_HATENA_NORMAL_NSBMD, 0);
    AcquireHeapFileInActiveSlots(0xc50b0528, 0);
    return TRUE;
}

BOOL BulgeCurveBlock::SetCurrentFunc(BulgeCurveBlockFn *newFuncEntry) {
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

void BulgeCurveBlock::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFuncEntry == NULL) {
        SetCurrentFunc(&gCurveDefaultFuncEntry);
    }
    (this->*(*mCurrentFuncEntry))();
}

void BulgeCurveBlock::CreateContent() {
    Vector createPos(mPos.x, mPos.y, 0);
    s32 strikeCode = mStrikeKind == BLOCK_STRIKE_KIND_VERTICAL_CONTACT ? 2 : 3;
    u32 contentFlags = 0x20000000;
    if (mContentKind == CONTENT_MUSHROOM) {
        contentFlags = 0;
    }
    mContentObjectId =
        CreateContentObjectBySlotSide(&createPos, mContentKind, mStrikerSlot, contentFlags | (strikeCode << 18), 0, 0)
            ->mId;
    if (mContentKind == CONTENT_TRANSIENT_ONLY) {
        gTileMapView->MarkTileChanged(mTilePos.mX, mTilePos.mY);
    }
}

void BulgeCurveBlock::UpdateContentOffsetAndPos() {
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

void BulgeCurveBlock::KnockBackSlot(s32 slot) {
    SlotPlayer *slotObject = GetObjectBySlot(slot);
    PlaneVector knockVector(*GetSignByDirectionPtr((slotObject->mPos.x - mPos.x & (vu32) 0x80000000) >> 31) * 0xc00,
                            0x3000);
    slotObject->TryKnockBackHeavy(&knockVector, 0);
}

void BulgeCurveBlock::KnockBackContactSlots() {
    if (mContactSlots[0] != -1) {
        KnockBackSlot(mContactSlots[0]);
    }
    if (mContactSlots[1] != -1) {
        KnockBackSlot(mContactSlots[1]);
    }
}

BOOL BulgeCurveBlock::ResolveStrikeAndBreak() {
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
        mCurve.StartRetract();
        mIsHidden = 1;
        mBounds.RemoveFromList();
        SetCurrentFunc(&gCurveBrokenFuncEntry);
        CreateTimedBumpAndAddScore(mPos.x, mPos.y, breakCode, 0, 1, mStrikerSlot, gCurveBreakValues[mIsUsed]);
        AddGaugeValueClamped(mStrikerSlot, 10);
        return FALSE;
    }
    if (mStrikeKind != 0) {
        if (mIsUsed == 0) {
            mStrikerSlot = 0;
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
            CreateContent();
            mIsUsed = 1;
            *mEntryFlagsPointer |= 2;
            if (mContentKind == CONTENT_MUSHROOM) {
                mContentDirection = 0;
            }
        }
        mCurve.StartDecayedCycle();
        if (mStrikeKind == BLOCK_STRIKE_KIND_VERTICAL_CONTACT) {
            KnockBackContactSlots();
            mUnk_6e2 = 0;
            return TRUE;
        }
    }
    return FALSE;
}

BOOL BulgeCurveBlock::AdvanceResolveStrikeAndBreak() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
    } else if (step != FUNC_STEP_EXIT) {
        ResolveStrikeAndBreak();
    }
    return TRUE;
}

BOOL BulgeCurveBlock::AdvanceStartCurveWhenFlagged() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
    } else if (step != FUNC_STEP_EXIT) {
        if ((mFlagMask & gFlags) != 0) {
            SetCurrentFunc(&gCurveDefaultFuncEntry);
            mCurve.StartCycle(0, 0);
        }
    }
    return TRUE;
}

BOOL BulgeCurveBlock::AdvanceEndWhenCurveFinished() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
    } else if (step != FUNC_STEP_EXIT) {
        if (mCurve.mFinished != 0) {
            RequestEnd();
        }
    }
    return TRUE;
}

BOOL BulgeCurveBlock::TryCreateModelsOrLocateTexture() {
    if (mModel.InitModelRenderObject(FindSlotFileData(FILE_ENEMY_I_HATENA_NORMAL_NSBMD), 0, 0) == 0) {
        return FALSE;
    }
    return mIHatenaBlockNsbmd.InitModelRenderObject(FindSlotFileData(0xc50b0528), 0, 0) != 0;
}

s32 BulgeCurveBlock::TryInitOnCreate() {
    mTilePos.mX = mPos.x >> 12;
    mTilePos.mY = -(mPos.y >> 12);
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
    u32 param = mCreationParam;
    mContentKind = param & 0xf;
    mUnk_6cc = (param >> 4) & 1;
    mUnk_6d0 = (param >> 8) & 1;
    mFirstCurveExtent = ((param >> 12) & 0xff) << 16;
    mSecondCurveExtent = ((param >> 20) & 0xff) << 16;
    mPos.y += 0x50000;
    mCurveStartPos.x = mPos.x;
    mCurveStartPos.y = mPos.y + 0x8000;
    mCurveStartPos.z = mPos.z - 0x20000;
    mCurve.InitAtPosition(&mCurveStartPos, mFirstCurveExtent, mSecondCurveExtent);
    u16 startedCount = 0;
    if (gCreationFlagHandles.mFlagHandles == 0 || (gCreationFlagMask & gFlags) != 0) {
        mCurve.StartCycle(0, 0);
        startedCount++;
    }
    PlaneVector endOffset;
    mCurve.GetEndOffset(&endOffset);
    mPos.x = endOffset.mX + mCurveStartPos.x;
    mPos.y = endOffset.mY + mCurveStartPos.y - 0x7000;
    mContentObject = NULL;
    mContentObjectId = 0;
    mUnk_6e4 = 0;
    mUnk_6d8 = 0;
    mUnk_6e6 = 0;
    mIsUsed = 0;
    mUnk_6e2 = 0;
    mContentOffsetY = 0;
    mIsHidden = 0;
    mContentDirection = 0;
    mIsVerticalContact = 0;
    mStrikeKind = 0;
    mContactSlots[0] = -1;
    mContactSlots[1] = -1;
    mVerticalContactSlots[0] = -1;
    mVerticalContactSlots[1] = -1;
    mBreakSlots[0] = -1;
    mBreakSlots[1] = -1;
    mIsBreakPending = 0;
    if ((*gLastEntryFlagsPointer & 2) != 0) {
        mCurve.StartDecayedCycle();
        mIsUsed = 1;
    }
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mEndBoundsSize.mX = 0xc0;
    mEndBoundsSize.mY = 0x200;
    mBoundsOffset.mX = 0;
    mBoundsOffset.mY = 0;
    mViewBoundsSize.mX = 0;
    mViewBoundsSize.mY = 0;
    mBoundsScale.x = mScale.x;
    mBoundsScale.y = mScale.y;
    mBoundsScale.z = mScale.z;
    mBounds.InitFromRecord(this, &gCurveBoundsRecord, 0, 0, &mBoundsScale);
    mBounds.mTileValue = TILE_VALUE_STRIKE_USES_BREAK_TABLE;
    mBounds.mOptionFlags = BOUNDS_OPTION_FLAG_NO_BUMP;
    mBounds.AddToList();
    if (startedCount == 0) {
        SetCurrentFunc(&gCurveInitialFuncEntry);
    } else {
        SetCurrentFunc(&gCurveDefaultFuncEntry);
    }
    return TRUE;
}

BOOL BulgeCurveBlock::AdvanceNormalState() {
    if (mUnk_6e0 != 0) {
        mUnk_6e0 = mUnk_6e0 - 1;
    }
    mCurve.Update();
    PlaneVector endOffset;
    mCurve.GetEndOffset(&endOffset);
    mPos.x = endOffset.mX + mCurveStartPos.x;
    mPos.y = endOffset.mY + mCurveStartPos.y - 0x7000;
    AdvanceCurrentFuncOrDefault();
    UpdateContentOffsetAndPos();
    mBounds.RefreshBounds();
    mIsVerticalContact = 0;
    mSideContactCode = 0;
    mStrikeKind = 0;
    mContactSlots[0] = -1;
    mContactSlots[1] = -1;
    mVerticalContactSlots[0] = -1;
    mVerticalContactSlots[1] = -1;
    mBreakSlots[0] = -1;
    mBreakSlots[1] = -1;
    mIsBreakPending = 0;
    RequestEndIfOutOfBounds(0);
    return TRUE;
}

s32 BulgeCurveBlock::DrawObject() {
    mCurve.FlushAndDraw();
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

s32 BulgeCurveBlock::Release() {
    mBounds.RemoveFromList();
    return TRUE;
}
