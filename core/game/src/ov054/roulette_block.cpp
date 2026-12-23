#include "ov054/roulette_block.h"
#include "fixed12.h"
#include "ov010/bulge_curve_strip.h"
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
#include "ov010/content_object_value_tables.h"
#include "ov010/content_object.h"
#include "timing.h"
#include "main/sound_ids.h"
#include "func_step.h"

RouletteBlockFn gRouletteBlockCycleIconFuncEntry = &RouletteBlock::AdvanceCycleIcon;
RouletteBlockFn gRouletteBlockBumpUpFuncEntry = &RouletteBlock::AdvanceBumpUp;
RouletteBlockFn gRouletteBlockBumpDownFuncEntry = &RouletteBlock::AdvanceBumpDown;

ProcessKindRecord gRouletteBlockRecord = {{CreateRouletteBlock, 0x101, 0x89}, 0};

const u16 gRouletteBlockImageIndices[8] = {0, 2, 1, 4, 0, 2, 1, 0x14};
const s32 gRouletteBlockContentKinds[8] = {8, 9, 1, 0xb, 8, 9, 1, 0x19};

BoundsRecord gRouletteBlockBoundsRecord = {-0xb000,
                                           0x13000,
                                           0xa000,
                                           0,
                                           BumpingBlock::RecordContactSlotAndStrikeObject,
                                           (BoundsContactFn) BumpingBlock::RecordStrikerSlotAndStartBump,
                                           (BoundsContactFn) BumpingBlock::RecordSideContact};

Process *CreateRouletteBlock(void) {
    return new RouletteBlock;
}

BOOL RouletteBlock::SetCurrentFunc(RouletteBlockFn *newFuncEntry) {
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

void RouletteBlock::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFuncEntry == NULL) {
        SetCurrentFunc(&gRouletteBlockBumpUpFuncEntry);
    }
    (this->*(*mCurrentFuncEntry))();
}

BOOL RouletteBlock::TryResolveContacts() {
    if (mCurrentFuncEntry == &gRouletteBlockCycleIconFuncEntry) {
        s8 giantVariant;
        if (mHasGiantContact != 0) {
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
            mBounds.RemoveFromList();
            CreateTimedBumpAndAddScore(mPos.x, mPos.y + 0x8000, giantVariant, 0, 1, mStrikerSlot, 1);
            AddGaugeValueClamped(mStrikerSlot, 10);
            RequestEndAndAdjustEntry(0);
            return TRUE;
        }
        s32 bumpKind = 0;
        if (mBumpActive != 0) {
            mStrikerSlot = 0;
            s8 strikerSlotEntry = mStrikerSlots[0];
            if (strikerSlotEntry != -1) {
                mStrikerSlot = strikerSlotEntry;
            }
            strikerSlotEntry = mStrikerSlots[1];
            if (strikerSlotEntry != -1) {
                mStrikerSlot = strikerSlotEntry;
            }
            mStrikeKind = 2;
            bumpKind = 1;
        }
        if (mContactKind == BUMPING_BLOCK_CONTACT_GROUND_POUND_DIVE) {
            mStrikerSlot = 0;
            s8 contactSlotEntry = mContactSlots[0];
            if (contactSlotEntry != -1) {
                mStrikerSlot = contactSlotEntry;
            }
            contactSlotEntry = mContactSlots[1];
            if (contactSlotEntry != -1) {
                mStrikerSlot = contactSlotEntry;
            }
            mStrikeKind = 3;
            bumpKind = 2;
        }
        if (bumpKind != 0) {
            mContentFacing = 0;
            if (bumpKind == 1) {
                SetCurrentFunc(&gRouletteBlockBumpUpFuncEntry);
            } else {
                SetCurrentFunc(&gRouletteBlockBumpDownFuncEntry);
            }
            if (mIsUsed == 0) {
                if (gRouletteBlockContentKinds[(u16) ((mIconRow << 2) + mIconIndex)] == 2) {
                    CreateAtPosition();
                    mIsUsed = 1;
                }
            }
            return TRUE;
        }
    }
    return FALSE;
}

void RouletteBlock::CreateAtPosition() {
    s32 contentKind = gRouletteBlockContentKinds[(u16) ((mIconRow << 2) + mIconIndex)];
    u8 strikeKind = mStrikeKind;
    u8 contentFacing = mContentFacing;
    u32 createParam = contentKind | 0x80000 | (contentFacing << 31) | (strikeKind << 5);
    Vector createPos(mPos);
    CreateWithStartValues(PROCESS_KIND_CONTENT_OBJECT, createParam, &createPos, NULL, NULL, NULL);
    if (contentKind != 2) {
        StartSoundId(SE_OBJ_ITEM_APPEAR, &mPos);
    } else {
        StartSoundId(SE_OBJ_GET_COIN, &mPos);
    }
}

BOOL RouletteBlock::AdvanceCycleIcon() {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
        mIconTimer = 9;
    } else if (funcStep != FUNC_STEP_EXIT) {
        if (TryResolveContacts() != 0) {
            return TRUE;
        }
        if (mIsUsed == 0) {
            if (mIconTimer != 0) {
                mIconTimer = mIconTimer - 1;
            } else {
                mIconTimer = 9;
                mIconIndex = (mIconIndex + 1) & 3;
                mImageIndex = gRouletteBlockImageIndices[(u16) ((mIconRow << 2) + mIconIndex)];
            }
        }
    }
    return TRUE;
}

BOOL RouletteBlock::AdvanceBumpUp() {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mVelocity.y = 0x2000;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (funcStep != FUNC_STEP_EXIT) {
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
        TryResolveContacts();
        if (mHomePosY >= mPos.y) {
            mPos.y = mHomePosY;
            mSlotLaunched[0] = 0;
            mSlotLaunched[1] = 0;
            mBumpScale.mX = 0x1000;
            mBumpScale.mY = 0x1000;
            gTileMapView->WriteTileValueFromTable((mPos.x - 0x8000) >> 12, -((mPos.y + 0x10000) >> 12), 1, 0);
            SetPointValue(mPointValuePos.x, mPointValuePos.y, 1);
            mIsUsed = 1;
            if (gRouletteBlockContentKinds[(u16) ((mIconRow << 2) + mIconIndex)] != 2) {
                CreateAtPosition();
            }
            this->RequestEnd();
        }
    }
    return TRUE;
}

BOOL RouletteBlock::AdvanceBumpDown() {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mVelocity.y = -0x2000;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (funcStep != FUNC_STEP_EXIT) {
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
        TryResolveContacts();
        if (mHomePosY <= mPos.y) {
            mPos.y = mHomePosY;
            mSlotLaunched[0] = 0;
            mSlotLaunched[1] = 0;
            mBumpScale.mX = 0x1000;
            mBumpScale.mY = 0x1000;
            gTileMapView->WriteTileValueFromTable((mPos.x - 0x8000) >> 12, -((mPos.y + 0x10000) >> 12), 1, 0);
            SetPointValue(mPointValuePos.x, mPointValuePos.y, 1);
            mIsUsed = 1;
            if (gRouletteBlockContentKinds[(u16) ((mIconRow << 2) + mIconIndex)] != 2) {
                CreateAtPosition();
            }
            this->RequestEnd();
        }
    }
    return TRUE;
}

s32 RouletteBlock::TryInitOnCreate() {
    mPointValuePos.x = mPos.x;
    mPointValuePos.y = mPos.y;
    mPointValuePos.z = mPos.z;
    if (GetPointValue(mPos.x, mPos.y) != 0) {
        mIsUsed = 1;
        *gLastEntryFlagsPointer |= 1;
        gTileMapView->WriteTileValueFromTable((mPos.x - 0x8000) >> 12, -((mPos.y + 0x10000) >> 12), 1, 0);
        return 0;
    }
    mIconRow = mCreationParam & 0xf;
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mBoundsScale.x = mScale.x;
    mBoundsScale.y = mScale.y;
    mBoundsScale.z = mScale.z;
    mIconScale.mX = 0x1000;
    mIconScale.mY = 0x1000;
    mBounds.InitFromRecord(this, &gRouletteBlockBoundsRecord, 0, 0, &mBoundsScale);
    mBounds.AddToList();
    mChainCount = 1;
    mHomePosY = mPos.y;
    mIconIndex = 0;
    mImageIndex = 0;
    ResetBumpState();
    SetCurrentFunc(&gRouletteBlockCycleIconFuncEntry);
    RouletteBlock::DrawObject();
    return 1;
}

s32 RouletteBlock::AdvanceOnExecute() {
    AdvanceCurrentFuncOrDefault();
    mBounds.RefreshBounds();
    mBumpActive = 0;
    mContactKind = 0;
    mContactSlots[0] = -1;
    mContactSlots[1] = -1;
    mStrikerSlots[0] = -1;
    mStrikerSlots[1] = -1;
    mGiantSlots[0] = -1;
    mGiantSlots[1] = -1;
    mHasGiantContact = 0;
    return 1;
}

s32 RouletteBlock::DrawObject() {
    AddMainOamEntriesScrolled(gFileTableSlot9Tables5[8], mPos.x, mPos.y + mBumpScale.mY * 8, 0x20, 0, 0, &mBumpScale, 0,
                              NULL, 0);
    if (mIsUsed == 0) {
        AddMainOamEntriesScrolled(gFileTableSlot9Tables7[mImageIndex], mPos.x,
                                  mPos.y + MUL_FIXED12_ROUNDED(mIconScale.mY, 0x8000), 0x20, 0, 3, &mIconScale, 0, NULL,
                                  0);
    }
    return 1;
}

s32 RouletteBlock::Release() {
    mBounds.RemoveFromList();
    return 1;
}
