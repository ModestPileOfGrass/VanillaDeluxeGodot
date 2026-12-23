#include "ov009/title_bird.h"
#include "ov009/common.h"
#include "autoload_3/scratch_matrix.h"
#include "autoload_2/process_create_delete.h"
#include "main/file_slot_loading.h"
#include "main/kind_overlays.h"
#include "types.h"
#include "main/sub_oam_entries.h"
#include "main/display_and_geometry_init.h"
#include "ov000/tile_map_view_ov000.h"
#include "fixed12.h"
#include "ov009/title_menu.h"
#include "ov009/s_logo.h"
#include "ov009/s_hana.h"
#include "ov009/title_character.h"
#include "main/save_blocks.h"
#include "main/text_reader_and_canvas.h"
#include "texture_vram_key_and_range_save.h"
#include "main/file_slot.h"
#include "main/second_startup_screen.h"
#include "main/textured_strip.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "angle.h"

// TtlBirdEntry.mState: not drawn and not moved; the handler enters state 1 when the creator state is
// TITLE_SEQUENCE_START_SOUND_AFTER_FRAMES.
#define TTL_BIRD_ENTRY_STATE_INACTIVE 0
// TtlBirdEntry.mState: adds random amounts to mAngleY until the creator state is
// TITLE_SEQUENCE_LEAVE_HALT_AFTER_FRAMES, then enters state 2.
#define TTL_BIRD_ENTRY_STATE_UNTIL_HALT 1
// TtlBirdEntry.mState: approaches 0x333 with mAmplitudeX and adds random amounts to mAngleY until the creator state is
// TITLE_SEQUENCE_KOOPAJR_AFTER_FRAMES, then enters state 3.
#define TTL_BIRD_ENTRY_STATE_UNTIL_SURPRISE 2
// TtlBirdEntry.mState: turns mAngleX toward the row's mTargetAngleX and approaches 0 with mScale until mPos.x is above
// 0x120000 or below -0x20000, then enters state 0.
#define TTL_BIRD_ENTRY_STATE_SHRINK_OFF_SCREEN 3
TtlBird *gTtlBird;

const TtlBirdEntryTableRow gTtlBirdEntryTable[2] = {{0x28, -30, 0x6500}, {0x32, -40, -0x6000}};

ProcessKindRecord gTtlBirdRecord = {{CreateTtlBird, PROCESS_KIND_TTL_BIRD, 0x130}, LoadTtlBirdFiles};

TtlBirdEntryFn gTtlBirdEntryStateHandlers[4] = {
    &TtlBirdEntry::StartWhenChildrenShown,
    &TtlBirdEntry::AdvanceUntilHalt,
    &TtlBirdEntry::AdvanceUntilSurprise,
    &TtlBirdEntry::ShrinkUntilOffscreen,
};

Process *CreateTtlBird(void) {
    return new TtlBird();
}

TtlBird::TtlBird() {
    mCreator = NULL;
}

TtlBird::~TtlBird() {}

TtlBirdEntry::TtlBirdEntry() {
    mState = TTL_BIRD_ENTRY_STATE_INACTIVE;
}

TtlBirdEntry::~TtlBirdEntry() {}

s32 TtlBird::TryInitOnCreate() {
    if (!TryCreateFittedHeap(0x60, gProcessHeap)) {
        return FALSE;
    }
    gTtlBird = this;
    ResetTitleTtlBird(this);
    return TRUE;
}

BOOL TtlBird::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *modelFile = FindSlotFileData(FILE_ENEMY_TTL_BIRD_NSBMD);
    NNSG3dResFileHeader *animationFile = FindSlotFileData(FILE_ENEMY_TTL_BIRD_NSBCA);
    return mTtlBirdNsbmdAndNsbca.TryInitModelAndAnm(modelFile, animationFile, 0, 0, 0) != 0;
}

s32 TtlBird::Release() {
    gTtlBird = NULL;
    return TRUE;
}

s32 TtlBird::DrawObject() {
    if (mCreator->mChildrenHidden != 0) {
        return TRUE;
    }
    for (s32 entryIndex = 0; entryIndex < 2; entryIndex++) {
        if (mEntries[entryIndex].mState != TTL_BIRD_ENTRY_STATE_INACTIVE) {
            Vector scaleVector(mEntries[entryIndex].mScale, mEntries[entryIndex].mScale, mEntries[entryIndex].mScale);
            WriteTranslationMatrix(&gScratchMatrix, mEntries[entryIndex].mPos.x, mEntries[entryIndex].mPos.y,
                                   mEntries[entryIndex].mPos.z);
            ConcatRotationMatrixY(&gScratchMatrix, mEntries[entryIndex].mAngleX);
            mTtlBirdNsbmdAndNsbca.DrawWithMatrixAndScale(&gScratchMatrix, &scaleVector);
        }
    }
    return TRUE;
}

s32 TtlBird::AdvanceOnExecute() {
    if (mCreator->mSkipUpdate != 0) {
        return TRUE;
    }
    for (s32 entryIndex = 0; entryIndex < 2; entryIndex++) {
        mEntries[entryIndex].AdvanceState();
    }
    mTtlBirdNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
    return TRUE;
}

void ResetTitleTtlBird(TtlBird *ttlBird) {
    ttlBird->mTtlBirdNsbmdAndNsbca.StartAnimation(0, 0, 0x400, 0);
    for (s32 entryIndex = 0; entryIndex < 2; entryIndex++) {
        ttlBird->mEntries[entryIndex].InitFromTable(entryIndex);
    }
}

BOOL LoadTtlBirdFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_TTL_BIRD_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_TTL_BIRD_NSBCA, 0);
    return TRUE;
}

void TtlBirdEntry::AdvanceState() {
    if (gTtlBirdEntryStateHandlers[mState] != NULL) {
        (this->*gTtlBirdEntryStateHandlers[mState])();
    }
    if (mState == TTL_BIRD_ENTRY_STATE_INACTIVE) {
        return;
    }
    s32 sineOfAngleY = FX_SinIdx((u16) mAngleY);
    mPos.y = mPos.y + MUL_FIXED12_ROUNDED(sineOfAngleY, mAmplitudeY);
    s32 sineOfAngleX = FX_SinIdx((u16) mAngleX);
    mPos.x = mPos.x + MUL_FIXED12_ROUNDED(sineOfAngleX, mAmplitudeX);
}

void TtlBirdEntry::StartWhenChildrenShown() {
    if (gTtlBird->mCreator->mState == TITLE_SEQUENCE_START_SOUND_AFTER_FRAMES) {
        mState = TTL_BIRD_ENTRY_STATE_UNTIL_HALT;
    }
}

void TtlBirdEntry::AdvanceUntilHalt() {
    if (gTtlBird->mCreator->mState == TITLE_SEQUENCE_LEAVE_HALT_AFTER_FRAMES) {
        mState = TTL_BIRD_ENTRY_STATE_UNTIL_SURPRISE;
        gTtlBird->mTtlBirdNsbmdAndNsbca.mFrameIndexCounter.mSpeedPerCall = 0x800;
        return;
    }
    mAngleY = mAngleY + (((AdvanceRandomAndSetCaller() >> 16) & 0x7ff) + 0x100);
}

void TtlBirdEntry::AdvanceUntilSurprise() {
    TtlBird *birdObject = gTtlBird;
    if (birdObject->mCreator->mState == TITLE_SEQUENCE_KOOPAJR_AFTER_FRAMES) {
        birdObject->mTtlBirdNsbmdAndNsbca.mFrameIndexCounter.mSpeedPerCall = 0x800;
        mState = TTL_BIRD_ENTRY_STATE_SHRINK_OFF_SCREEN;
        mAmplitudeX = 0x14cd;
        mAngleY = ANGLE_QUARTER_TURN;
        return;
    }
    ApproachTargetValue(&mAmplitudeX, 0x333, 4);
    mAngleY = mAngleY + (((AdvanceRandomAndSetCaller() >> 16) & 0x7ff) + 0x100);
}

void TtlBirdEntry::ShrinkUntilOffscreen() {
    const TtlBirdEntryTableRow *tableRow = &gTtlBirdEntryTable[mTableIndex];
    ApproachTargetAngle(&mAngleX, tableRow->mTargetAngleX, 0x550);
    ApproachTargetValue(&mScale, 0, 10);
    if (mPos.x > 0x120000 || mPos.x < -0x20000) {
        mState = TTL_BIRD_ENTRY_STATE_INACTIVE;
        mAmplitudeX = 0;
        mAmplitudeY = 0;
    }
}

void TtlBirdEntry::InitFromTable(s32 tableIndex) {
    s8 startY;
    u32 startOffsetX;
    s32 posY;
    mState = TTL_BIRD_ENTRY_STATE_INACTIVE;
    startY = ((const TtlBirdEntryTableRow *) (&gTtlBirdEntryTable[tableIndex]))->mStartY;
    startOffsetX = (&gTtlBirdEntryTable[tableIndex])->mStartOffsetX;
    posY = startY << 1 << 11;
    mPos.x = -0x20000 - (startOffsetX << 12);
    mPos.y = posY;
    mPos.z = 0;
    mTableIndex = tableIndex;
    mAmplitudeX = 0x733;
    mAmplitudeY = 0x400;
    mAngleX = ANGLE_QUARTER_TURN;
    mAngleY = tableIndex << 14;
    mScale = 0xc00;
}
