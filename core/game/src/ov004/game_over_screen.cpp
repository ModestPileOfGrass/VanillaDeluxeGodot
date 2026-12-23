#include "ov004/game_over_scene.h"
#include "autoload_2/process_create_delete.h"
#include "main/text_reader_and_canvas.h"
#include "types.h"
#include "texture_vram_key_and_range_save.h"
#include "main/file_slot.h"
#include "main/sub_oam_entries.h"
#include "ov054/file_table_slot6_oam_entries.h"
#include "main/sub_screen_animation.h"
#include "main/file_loading.h"
#include "main/file_slot_loading.h"
#include "main/main_oam_entries.h"
#include "main/sound_requests.h"
#include "main/save_blocks.h"
#include "ov004/game_over_screen.h"
#include "main/second_startup_screen.h"
#include "main/slot_players.h"
#include "main/screen_transition_shape_model.h"
#include "main/input_repeat.h"
#include "timing.h"
#include "main/sound_ids.h"

void (DropSlot::*gDropSlotHandlers[3])() = {&DropSlot::StartFall, &DropSlot::AdvanceFallAndCountCrossings,
                                            &DropSlot::NopStateHandler};

const s32 gLinearCoefficientsByCrossing[4] = {0, 0x2a4, 0x168, 0x10a};
const s32 gQuadraticCoefficientsByCrossing[4] = {3, 0x34, 0x34, 0x34};
const s32 gSlotStartY[8] = {-100, -120, -140, -160, -40, -60, -80, -100};

Process *CreateGameOverScreen(void) {
    return new GameOverScreen();
}

ProcessKindRecord gGameOverScreenRecord = {{CreateGameOverScreen, 0x13b, 0x132}, NULL};

OamSourceEntry *gDropSlotOamSources[8] = {
    &gFileTableSlot6Tables0Entry0, &gFileTableSlot6Tables0Entry1, &gFileTableSlot6Tables0Entry2,
    &gFileTableSlot6Tables0Entry3, &gFileTableSlot6Tables0Entry4, &gFileTableSlot6Tables0Entry5,
    &gFileTableSlot6Tables0Entry3, &gFileTableSlot6Tables0Entry6,
};

GameOverScreen::GameOverScreen() {}

GameOverScreen::~GameOverScreen() {}

DropSlot::DropSlot() {
    mState = 0;
    mCrossingCount = 0;
    mFramesSinceCrossing = 0;
}

DropSlot::~DropSlot() {}

s32 GameOverScreen::TryInitOnCreate() {
    gLayoutFiles[0] = (LayoutFile *) AcquireHeapFileInActiveSlots(FILE_UISTUDIO_UI_O_1P_GAMEOVER_U_BNCL, 0);
    for (s32 i = 0; i < 8; i++) {
        mSlots[i].mSlotIndex = i;
    }
    mMusicStartTimer = 20;
    mState = GAME_OVER_SCREEN_STATE_DROP_SLOTS;
    mStateTimer = 5 * FRAMES_PER_SECOND;
    mSelectedIndex = 0;
    mChoicePanel.HidePanel();
    mChoicePanel.CreateOptionTexts();
    void *messageData = LoadFileToHeapAndStoreCache(GetMessageFileId(3));
    mChoicePanel.SetupLinesLayout();
    s32 entryIndex = 12;
    mChoicePanel.CreateLinesCanvas(messageData, &entryIndex);
    FreeBlockIfNotNull(messageData);
    return 1;
}

s32 GameOverScreen::Release() {
    return 1;
}

s32 GameOverScreen::DrawObject() {
    switch (mState) {
        case GAME_OVER_SCREEN_STATE_DROP_SLOTS:
            for (s32 i = 0; i < 8; i++) {
                mSlots[i].DrawByState();
            }
            break;
        case GAME_OVER_SCREEN_STATE_CHOOSE_OPTION:
        case GAME_OVER_SCREEN_STATE_LEAVING:
            mChoicePanel.DrawSelectedEdges(mSelectedIndex, 0, 0);
            mChoicePanel.DrawLinesAndOptions(0, 0);
            AddShiftedOamTableWithScale(0, 0, NULL);
            break;
    }
    return 1;
}

void DropSlot::DrawByState() {
    if (mState == 1) {
        AddMainOamEntriesWithScale(gDropSlotOamSources[mSlotIndex], mX, mY, 0, 0, 0, NULL, 0, NULL, 0);
    } else if (mState == 2) {
        AddMainOamEntriesAtEntryPos(mSlotIndex, gDropSlotOamSources[mSlotIndex], 0, 0, 0, 0, 0, NULL, 0, 0, 0);
    }
}

void GameOverScreen::AdvanceSlotsAndTimers() {
    if (mMusicStartTimer != 0) {
        mMusicStartTimer = mMusicStartTimer - 1;
        if (mMusicStartTimer == 0) {
            StartSeqUnlessCurrent(BGM_GAMEOVER, 0);
        }
    }
    for (s32 i = 0; i < 8; i++) {
        mSlots[i].AdvanceState();
    }
    if (mStateTimer > 0) {
        mStateTimer = mStateTimer - 1;
    } else {
        mState = GAME_OVER_SCREEN_STATE_CHOOSE_OPTION;
    }
}

void GameOverScreen::AdvanceSelection() {
    u16 pressedBits = gParticipantInputBits[gOwnParticipantInputIndex].mPressedBits;
    if ((pressedBits & 1) != 0) {
        StartSoundId(SE_SYS_DECIDE, NULL);
        if (mSelectedIndex == 0) {
            if (TryReadSlotSaveBlockIntoCounters(gSaveCache.mSlotIndexBlock.mSlotIndex, 5, &gSaveCache) != 0) {
                RequestObjectAndFadeOut(9, gSaveCache.mWorldIndex | 0x200);
            }
        } else {
            RequestObjectAndFadeOut(4, 0);
        }
        mState = GAME_OVER_SCREEN_STATE_LEAVING;
    } else if ((pressedBits & 0x40) != 0) {
        if (mSelectedIndex > 0) {
            StartSoundId(SE_SYS_CURSOR, NULL);
            mSelectedIndex = mSelectedIndex - 1;
        }
    } else if ((pressedBits & 0x80) != 0) {
        if (mSelectedIndex < 1) {
            StartSoundId(SE_SYS_CURSOR, NULL);
            mSelectedIndex = mSelectedIndex + 1;
        }
    }
}

s32 GameOverScreen::AdvanceOnExecute() {
    switch (mState) {
        case GAME_OVER_SCREEN_STATE_DROP_SLOTS:
            AdvanceSlotsAndTimers();
            break;
        case GAME_OVER_SCREEN_STATE_CHOOSE_OPTION:
            AdvanceSelection();
            break;
    }
    return 1;
}

void DropSlot::AdvanceState() {
    if (gDropSlotHandlers[mState] != 0) {
        (this->*gDropSlotHandlers[mState])();
    }
}

void DropSlot::StartFall() {
    u8 slotIndex = mSlotIndex;
    LayoutEntry *entries = gLayoutFiles[0]->mEntries;
    mX = entries[slotIndex].mX;
    mTargetY = entries[slotIndex].mY;
    mY = gSlotStartY[mSlotIndex];
    mYFixed = gSlotStartY[mSlotIndex] << 12;
    mCrossingCount = 0;
    mFramesSinceCrossing = 0;
    mState = 1;
}

void DropSlot::AdvanceFallAndCountCrossings() {
    s32 frames;
    s32 halfValue;
    s32 quadraticValue;
    s32 linearTerm;
    s32 linearCoefficient;
    u32 frameSquare;
    linearCoefficient = gLinearCoefficientsByCrossing[mCrossingCount];
    frames = mFramesSinceCrossing;
    linearTerm = linearCoefficient;
    frameSquare = frames * frames;
    quadraticValue = frames * linearTerm - frameSquare * gQuadraticCoefficientsByCrossing[mCrossingCount];
    halfValue = quadraticValue >> 1;
    mYFixed = mYFixed - halfValue * 5;
    mY = mYFixed >> 12;
    if (mYFixed > mTargetY << 12 && mPrevYFixed < mYFixed) {
        mFramesSinceCrossing = 0;
        mCrossingCount = mCrossingCount + 1;
        if (mCrossingCount >= 4) {
            mState = 2;
            return;
        }
    }
    mPrevYFixed = mYFixed;
    mFramesSinceCrossing = mFramesSinceCrossing + 1;
}

void DropSlot::NopStateHandler() {}
