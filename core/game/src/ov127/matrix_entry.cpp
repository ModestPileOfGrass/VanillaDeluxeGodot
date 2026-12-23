#include "ov127/matrix_entry.h"
#include "ov130/frame_sequence.h"
#include "ov130/model_render_default_scale.h"
#include "types.h"
#include "main/screen_oam.h"
#include "main/entry_menu_bg_data.h"
#include "ov127/scene.h"
#include "main/common.h"
#include "ov127/common.h"

void TouchButton::AdvanceHandler() {
    if (mKind == TOUCH_BUTTON_KIND_REMOVED) {
        return;
    }
    if (mHandlerFunc != 0) {
        (this->*mHandlerFunc)();
    }
}

void TouchButton::Draw() {
    if (mKind == TOUCH_BUTTON_KIND_REMOVED) {
        return;
    }
    if (mIsShown == 0) {
        return;
    }
    if (mDrawFunc != 0) {
        (this->*mDrawFunc)();
    } else {
        DrawEntries();
    }
}

void TouchButton::Remove() {
    if (mKind != 1 && mKind != 2) {
        if (mUsesTwoTileSlots == 0 || mFirstTileSlot == 0) {
            ClearTileSlotInUse(mScreen, mFirstTileSlot);
        } else {
            ClearTileSlotInUse(mScreen, mFirstTileSlot);
            ClearTileSlotInUse(mScreen, mFirstTileSlot + 1);
        }
    }
    mKind = TOUCH_BUTTON_KIND_REMOVED;
}

BOOL IsTileSlotInUse(s32 screen, s32 slot) {
    if (gActiveScene->GetScreenMode() == 2) {
        return gTileSlotInUse[0][slot];
    }
    if (screen == -1) {
        return gTileSlotInUse[0][slot] != 0 || gTileSlotInUse[1][slot] != 0;
    }
    if (screen == 0) {
        return gTileSlotInUse[1][slot];
    }
    return gTileSlotInUse[0][slot];
}

void SetTileSlotInUse(s32 screen, s32 slot) {
    if (gActiveScene->GetScreenMode() == 2) {
        gTileSlotInUse[0][slot] = 1;
        return;
    }
    if (screen == -1) {
        gTileSlotInUse[0][slot] = 1;
        gTileSlotInUse[1][slot] = 1;
        return;
    }
    if (screen == 0) {
        gTileSlotInUse[1][slot] = 1;
    } else {
        gTileSlotInUse[0][slot] = 1;
    }
}

void ClearTileSlotInUse(s32 screen, s16 slot) {
    if (gActiveScene->GetScreenMode() == 2) {
        gTileSlotInUse[0][slot] = 0;
        return;
    }
    if (screen == -1) {
        gTileSlotInUse[0][slot] = 0;
        gTileSlotInUse[1][slot] = 0;
        return;
    }
    if (screen == 0) {
        gTileSlotInUse[1][slot] = 0;
    } else {
        gTileSlotInUse[0][slot] = 0;
    }
}

void AdvanceTouchButtons(void) {
    s32 i;
    for (i = 0; i < 6; i++) {
        if (gButtons[i].mKind != TOUCH_BUTTON_KIND_REMOVED) {
            gButtons[i].AdvanceHandler();
        }
    }
}

void DrawTouchButtons(void) {
    s32 i;
    s32 j;
    for (i = 0; i < 6; i++) {
        if (gButtons[i].mKind != TOUCH_BUTTON_KIND_REMOVED && gButtons[i].mFirstTileSlot == 0) {
            gButtons[i].Draw();
        }
    }
    for (j = 0; j < 6; j++) {
        if (gButtons[j].mKind != TOUCH_BUTTON_KIND_REMOVED && gButtons[j].mFirstTileSlot != 0) {
            gButtons[j].Draw();
        }
    }
}

void DisableAllVramBanks(void) {
    DisableEachVramBankWrapper();
}

void ClearBgScrolls(void) {
    SetMainBg0Scroll(0, 0);
    SetMainBg1Scroll(0, 0);
    SetMainBg2Scroll(0, 0);
    SetMainBg3Scroll(0, 0);
    SetSubBg0Scroll(0, 0);
    SetSubBg1Scroll(0, 0);
    SetSubBg2Scroll(0, 0);
    SetSubBg3Scroll(0, 0);
}

void DrawMatrixEntryOnBothAsIs(OamSourceEntry *entry, s32 column, s32 row, s32 *matrix) {
    if (gActiveScene == NULL) {
        return;
    }
    AddOamEntryWithMatrix(0, entry, column, row + 0xc0 + gScreenGap, -1, -1, matrix);
    AddOamEntryWithMatrix(1, entry, column, row, -1, -1, matrix);
}

void DrawMatrixEntryOnBothPaletteOnly(OamSourceEntry *entry, s32 column, s32 row, s32 paletteBank, s32 *matrix) {
    if (gActiveScene == NULL) {
        return;
    }
    AddOamEntryWithMatrix(0, entry, column, row + 0xc0 + gScreenGap, paletteBank, -1, matrix);
    AddOamEntryWithMatrix(1, entry, column, row, paletteBank, -1, matrix);
}

void DrawMatrixEntryOnBoth(OamSourceEntry *entry, s32 column, s32 row, s32 paletteBank, s32 priority, s32 *matrix) {
    if (gActiveScene == NULL) {
        return;
    }
    AddOamEntryWithMatrix(0, entry, column, row + 0xc0 + gScreenGap, paletteBank, priority, matrix);
    AddOamEntryWithMatrix(1, entry, column, row, paletteBank, priority, matrix);
}

OamRecord *DrawScaledEntryByRow(OamSourceEntry *entry, s32 column, s32 row, s32 paletteBank, s32 priority, s32 scale,
                                u16 angle) {
    if (gActiveScene == NULL) {
        return NULL;
    }
    if (row >= -0x100 - gScreenGap && row < -gScreenGap) {
        return AddOamEntryWithScaleAndAngle(0, entry, column, row + 0xc0 + gScreenGap, paletteBank, priority, scale,
                                            angle);
    }
    if (row >= -0x40 && row < 0xc0) {
        return AddOamEntryWithScaleAndAngle(1, entry, column, row, paletteBank, priority, scale, angle);
    }
    return NULL;
}

void DrawEntriesOnBoth(OamSourceEntry *entries, s32 column, s32 row, s32 paletteBank, s32 priority) {
    if (gActiveScene == NULL) {
        return;
    }
    AddOamEntriesWithScaleAndAngle(0, entries, column, row + 0xc0 + gScreenGap, paletteBank, priority, 0x1000, 0x1000,
                                   0, -1);
    AddOamEntriesToSecondListEx(entries, column, row, paletteBank, priority);
}

void DrawMatrixEntryOnUpperAsIs(OamSourceEntry *entry, s32 column, s32 row, s32 *matrix) {
    if (gActiveScene == NULL) {
        return;
    }
    AddOamEntryWithMatrix(0, entry, column, row, -1, -1, matrix);
}

void DrawMatrixEntryOnUpper(OamSourceEntry *entry, s32 column, s32 row, s32 paletteBank, s32 priority, s32 *matrix) {
    if (gActiveScene == NULL) {
        return;
    }
    AddOamEntryWithMatrix(0, entry, column, row, paletteBank, priority, matrix);
}

OamRecord *DrawScaledEntryOnUpper(OamSourceEntry *entry, s32 column, s32 row, s32 paletteBank, s32 priority, s32 scale,
                                  u16 angle) {
    if (!gActiveScene) {
        return 0;
    }
    return AddOamEntryWithScaleAndAngle(0, entry, column, row, paletteBank, priority, scale, angle);
}

void DrawEntriesOnUpper(OamSourceEntry *entries, s32 column, s32 row, s32 paletteBank, s32 priority) {
    if (gActiveScene == NULL) {
        return;
    }
    AddOamEntriesWithScaleAndAngle(0, entries, column, row, paletteBank, priority, 0x1000, 0x1000, 0, -1);
}

void DrawMatrixEntryOnLowerAsIs(OamSourceEntry *entry, s32 column, s32 row, s32 *matrix) {
    if (gActiveScene == NULL) {
        return;
    }
    AddOamEntryWithMatrix(1, entry, column, row, -1, -1, matrix);
}

void DrawMatrixEntryOnLower(OamSourceEntry *entry, s32 column, s32 row, s32 paletteBank, s32 priority, s32 *matrix) {
    if (gActiveScene == NULL) {
        return;
    }
    AddOamEntryWithMatrix(1, entry, column, row, paletteBank, priority, matrix);
}

void DrawEntriesOnLower(OamSourceEntry *entries, s32 column, s32 row, s32 paletteBank, s32 priority) {
    if (gActiveScene == NULL) {
        return;
    }
    AddOamEntriesToSecondListEx(entries, column, row, paletteBank, priority);
}

s32 CopyEntriesWithTileOffset(OamSourceEntry *sourceEntries, OamSourceEntry *destEntries, s32 tileOffset) {
    s32 copiedCount = 1;
    s32 index;
    OamSourceEntry *destPtr = destEntries;
    for (index = 0; index < 16; index++) {
        destEntries[index].mUnk_00 = sourceEntries->mUnk_00;
        destEntries[index].mUnk_04 = sourceEntries->mUnk_04;
        destPtr->mT = (sourceEntries->mT + tileOffset) & 0x3ff;
        if (sourceEntries->mUnk_06 == 0xffff) {
            break;
        }
        if (index == 15) {
            destEntries[index].mUnk_06 = 0xffff;
            break;
        }
        sourceEntries++;
        copiedCount++;
        destPtr++;
    }
    return copiedCount;
}

void OamSourceEntry::DrawOnLowerWithMatrix(s32 column, s32 row, s32 *matrix) {
    OamSourceEntry entryCopy = *this;
    if (gActiveScene != NULL && gActiveScene->GetScreenMode() == 2) {
        entryCopy.mT = mT - 0x200 & 0x3ff;
    }
    DrawMatrixEntryOnScreen(&entryCopy, column, row, 0, -1, matrix);
}

void DrawEachEntryOnLowerWithMatrix(OamSourceEntry *entries, s32 column, s32 row, s32 *matrix) {
    do {
        entries->DrawOnLowerWithMatrix(column, row, matrix);
    } while ((entries++)->mUnk_06 != 0xffff);
}
