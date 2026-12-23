#include "main/sub_screen_animation.h"
#include "types.h"
#include "main/file_slot.h"
#include "main/second_startup_screen.h"
#include "main/s16_point_xy.h"
#include "registers.h"
#include "fixed_point_graphics_setup.h"
#include "vram_load_2d_graphics.h"
#include "arm_fifo_messaging.h"
#include "background_pointer_getters.h"
#include "main/connection_callback_queue.h"
#include "main/remembered_game_state.h"
#include "main/file_loading.h"
#include "main/sub_oam_entries.h"
#include "main/main_oam_entries.h"
#include "main/sound_requests.h"
#include "main/line_rider.h"
#include "main/plane_vector.h"
#include "file_archive_access.h"
#include "particle_system.h"
#include "main/slot_players.h"
#include "main/sound_ids.h"

extern OamSourceEntry gFirstPartEntries[2];

extern OamSourceEntry gSecondPartEntries[3];

u8 gSubBgPaletteFirstBytes[4];
OamSourceEntry *gSubScreenEntryLists[7] = {gSecondPartEntries,       &gTargetEntry,      gTargetAlternateEntries,
                                           gFirstPartEntries,        &gFirstMarkerEntry, &gSecondMarkerFirstEntry,
                                           &gSecondMarkerSecondEntry};
OamSourceEntry gSecondPartEntries[3] = {{{0x81d040f8}, {0x0}}, {{0x81f040f8}, {0x8}}, {{0x801040f8}, {0xffff0010}}};

OamSourceEntry gFirstPartEntries[2] = {{{0x1f840f8}, {0x24}}, {{0x41f800e8}, {0xffff0026}}};

EntryTable gAnimationTables[2] = {{gTargetFrames, 8}, {gSecondMarkerFrames, 2}};

Unk02055978 *gLayoutBncdFiles[2];

RectTable *gRectTables[2];

OamSourceEntry gSecondMarkerSecondEntry = {{0x51f800f0}, {0xffff002e}};

LayoutFile *gLayoutFiles[2];

OamSourceEntry gTargetEntry = {{0x41f800f0}, {0xffff0018}};

OamSourceEntry gSecondMarkerFirstEntry = {{0x41f800f0}, {0xffff002e}};

void SetSecondLayoutSet(Unk02055978 *layoutBncdFile, LayoutFile *layoutFile, void *rectTable) {
    gLayoutBncdFiles[1] = layoutBncdFile;
    gLayoutFiles[1] = layoutFile;
    gRectTables[1] = (RectTable *) rectTable;
}

void AddOamEntriesForLayoutEntry(LayoutEntry *layoutEntry, LayoutEntry *alternateEntry, s32 useSubScreen,
                                 PlaneVector *scale, u16 angle, s32 offsetX, s32 offsetY, u8 addend, s32 flags) {
    OamSourceEntry oamSourceEntry;
    RotationCenter rotationCenter;
    s32 i;
    u8 *entryBytes;
    LayoutOamRecord *sourceRecord;
    LayoutOamRecord *alternateRecord;
    s32 recordCount;
    Unk02055978 *layoutBncdFile;
    s32 mainListRecordIndex;
    s32 subListRecordIndex;
    s32 centerShift;
    s32 x;
    s32 y;
    s32 fullCenteredY;
    u32 fullCenteredX;
    u32 halfCenteredY;
    s32 halfCenteredX;
    rotationCenter.mCenterX = 0;
    rotationCenter.mCenterY = 0;
    layoutBncdFile = gLayoutBncdFiles[1];
    x = layoutEntry->mX;
    y = layoutEntry->mY;
    entryBytes = (u8 *) GetLayoutEntry(layoutBncdFile, layoutEntry->mBncdEntryIndex);
    switch (layoutEntry->mXMode) {
        case LAYOUT_ENTRY_X_MODE_NO_SHIFT:
            x += offsetX;
            break;

        case LAYOUT_ENTRY_X_MODE_SHIFT_BY_HALF_SIZE:
            centerShift = (entryBytes[0] + 1) / 2;
            rotationCenter.mCenterX = centerShift;
            halfCenteredX = x - centerShift;
            x = halfCenteredX + offsetX;
            break;

        case LAYOUT_ENTRY_X_MODE_SHIFT_BY_SIZE:
            centerShift = entryBytes[0];
            rotationCenter.mCenterX = centerShift;
            fullCenteredX = x - centerShift;
            x = fullCenteredX + offsetX;
            break;
    }

    switch (layoutEntry->mYMode) {
        case LAYOUT_ENTRY_Y_MODE_NO_SHIFT:
            y += offsetY;
            break;

        case LAYOUT_ENTRY_Y_MODE_SHIFT_BY_HALF_SIZE:
            centerShift = (entryBytes[1] + 1) / 2;
            rotationCenter.mCenterY = centerShift;
            halfCenteredY = y - centerShift;
            y = halfCenteredY + offsetY;
            break;

        case LAYOUT_ENTRY_Y_MODE_SHIFT_BY_SIZE:
            centerShift = entryBytes[1];
            rotationCenter.mCenterY = centerShift;
            fullCenteredY = y - centerShift;
            y = fullCenteredY + offsetY;
            break;
    }

    recordCount = GetLayoutEntryRecordCount(layoutBncdFile, layoutEntry->mBncdEntryIndex);
    sourceRecord = (LayoutOamRecord *) GetLayoutEntryFirstRecord(layoutBncdFile, layoutEntry->mBncdEntryIndex);
    if (alternateEntry != NULL) {
        alternateRecord =
            (LayoutOamRecord *) GetLayoutEntryFirstRecord(layoutBncdFile, alternateEntry->mBncdEntryIndex);
    }
    i = 0;
    if (recordCount <= 0) {
        return;
    }
    mainListRecordIndex = 0;
    subListRecordIndex = 0;
    do {
        oamSourceEntry.mUnk_00 = sourceRecord->mPositionAndFlags;
        oamSourceEntry.mUnk_04 = sourceRecord->mTileBitsAndUpperHalf;
        if (alternateEntry == NULL) {
            oamSourceEntry.mUnk_04 = oamSourceEntry.mUnk_04 & ~0x3ff | sourceRecord->mTileIndex & 0x3ff;
        } else {
            oamSourceEntry.mUnk_04 = oamSourceEntry.mUnk_04 & ~0x3ff | alternateRecord->mTileIndex & 0x3ff;
        }
        if (useSubScreen == 0) {
            AddMainOamEntriesWithScale(&oamSourceEntry, x, y, flags, addend, mainListRecordIndex, scale, angle,
                                       &rotationCenter, 1);
        } else {
            AddSubOamEntriesWithScale(&oamSourceEntry, x, y, flags, addend, subListRecordIndex, scale, angle,
                                      &rotationCenter, 1);
        }
        sourceRecord++;
        alternateRecord++;
        i++;
    } while (i < recordCount);
}

void GetFirstLayoutEntryPos(CopyableS16Point *outPos, s32 entryIndex) {
    LayoutEntry *layoutEntries = gLayoutFiles[0]->mEntries;
    outPos->x = layoutEntries[entryIndex].mX;
    outPos->y = layoutEntries[entryIndex].mY;
}

void AddMainOamEntriesAtEntryPos(s32 entryIndex, OamSourceEntry *sourceEntries, s32 flags, u8 addend,
                                 u8 listRecordIndex, PlaneVector *scale, u16 angle, RotationCenter *rotationCenter,
                                 u8 optionBits, s32 offsetX, s32 offsetY) {
    LayoutEntry *layoutEntries = gLayoutFiles[0]->mEntries;
    s32 x = layoutEntries[entryIndex].mX;
    s32 y = layoutEntries[entryIndex].mY;
    AddMainOamEntriesWithScale(sourceEntries, x + offsetX, y + offsetY, flags, addend, listRecordIndex,
                               scale, angle, rotationCenter, optionBits);
}

void AddSubOamEntriesAtEntryPos(s32 entryIndex, OamSourceEntry *sourceEntries, s32 flags, u8 addend, u8 listRecordIndex,
                                PlaneVector *scale, u16 angle, RotationCenter *rotationCenter, u8 stopBits, s32 offsetX,
                                s32 offsetY) {
    LayoutEntry *layoutEntries = gLayoutFiles[1]->mEntries;
    s32 x = layoutEntries[entryIndex].mX;
    s32 y = layoutEntries[entryIndex].mY;
    AddSubOamEntriesWithScale(sourceEntries, x + offsetX, y + offsetY, flags, addend, listRecordIndex, scale,
                              angle, rotationCenter, stopBits);
}

void SubScreenAnimation::LoadSubScreen() {
    CopyableS16Point secondPartEntry;
    CopyableS16Point targetEntry;
    CopyableS16Point firstPartEntry;
    LayoutFile *positionFile;
    void *backgroundPalette;
    void *objectPalette;
    s32 playerIndex;

    GXS_SetGraphicsMode(0);
    reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & 0xffcfffef) | 0x10;
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & 0x43) | 0x100;
    positionFile = (LayoutFile *) LoadFileToHeapAndStoreCache(FILE_MENU_COMMON_USA_UI_O_2P_GAME_DL_BOOT_D_BNCL);
    gLayoutFiles[0] = positionFile;
    GetFirstLayoutEntryPos(&secondPartEntry, 0);
    mSecondPartPosX = secondPartEntry.x;
    mSecondPartPosY = secondPartEntry.y;
    GetFirstLayoutEntryPos(&targetEntry, 1);
    mTargetPosX = targetEntry.x;
    mTargetPosY = targetEntry.y;
    GetFirstLayoutEntryPos(&firstPartEntry, 3);
    mFirstPartPosX = firstPartEntry.x;
    mFirstPartPosY = firstPartEntry.y;
    gLayoutFiles[0] = NULL;
    FreeBlockIfNotNull(positionFile);
    mTargetPosY += 8;
    mFirstPartPosY += 12;
    mMarkerStartPosX = mFirstPartPosX;
    mMarkerStartPosY = mFirstPartPosY;
    mMarkerStartPosX -= 16;
    mBlinkTimer = 0;
    mTargetScale = 0x1000;
    mUnk_68 = 0x1000;
    mLevel = 0;
    if (ConnectionMB_IsMultiBootChild() != 0) {
        playerIndex = 1;
    } else {
        playerIndex = gOwnParticipantIndex;
    }
    if (gParticipantCharacterIndices[playerIndex] == 1) {
        mPaletteOffset = 1;
    } else {
        mPaletteOffset = 0;
    }
    mRoundCount = 0;
    ResetAnimation();
    LoadCompressedFileInto(FILE_MENU_COMMON_USA_UI_O_2P_GAME_DL_BOOT_O_D_NCG_BIN, SUB_OBJ_VRAM_PTR);
    LoadCompressedFileInto(FILE_MENU_COMMON_D_2D_UI_O_2P_GAME_DL_BOOT_B_D_NCG_BIN, G2S_GetBG3CharPtr());
    LoadCompressedFileInto(FILE_MENU_COMMON_D_2D_UI_O_2P_GAME_DL_BOOT_B_D_NSC_BIN, G2S_GetBG3ScrPtr());
    backgroundPalette = LoadCompressedFileToHeap(FILE_MENU_COMMON_D_2D_UI_O_2P_GAME_DL_BOOT_B_D_NCL_BIN);
    objectPalette = LoadCompressedFileToHeap(FILE_MENU_COMMON_D_2D_UI_O_2P_GAME_DL_BOOT_O_D_NCL_BIN);
    GXS_LoadBGPltt(backgroundPalette, 0, 0x200);
    GXS_LoadBGPltt(gSubBgPaletteFirstBytes, 0, 2);
    GXS_LoadOBJPltt(objectPalette, 0, 0x40);
    FreeBlockIfNotNull(backgroundPalette);
    FreeBlockIfNotNull(objectPalette);
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & ~3) | 1;
    reg_G2S_DB_BG0OFS = 0;
    reg_G2S_DB_BG1OFS = 0;
    reg_G2S_DB_BG2OFS = 0;
    reg_G2S_DB_BG3OFS = 0;
    reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & ~0x1f00) | 0x1800;
}

void SubScreenAnimation::UpdateSubScreen() {
    (this->*mHandlerFunc)();
    if (ConnectionMB_IsMultiBootChild() != 0) {
        StartSoundIdUnlessRunning(0x1c2, NULL);
    } else {
        StartSoundIdUnlessRunning(SE_SYS_PREDOWNLOAD, NULL);
    }
}

OamSourceEntry gTargetAlternateEntries[2] = {{{0x41f800f0}, {0x1c}}, {{0x41f800e0}, {0xffff0020}}};

OamSourceEntry gFirstMarkerEntry = {{0x41f800f0}, {0xffff002a}};

void SubScreenAnimation::DrawSubScreen() {
    if (mDrawFunc) {
        (this->*mDrawFunc)();
    }
    DrawTarget();
    AddSubOamEntriesWithScale(gSubScreenEntryLists[3], mFirstPartPosX, mFirstPartPosY, 16, 0, 0, NULL, 0, NULL, 0);
    AddSubOamEntriesWithScale(gSubScreenEntryLists[0], mSecondPartPosX, mSecondPartPosY, 16, 0, 0, NULL, 0, NULL, 0);
}

EntryTableRow gSecondMarkerFrames[2] = {{&gSecondMarkerFirstEntry, 0xc, 0}, {&gSecondMarkerSecondEntry, 0xc, 0}};

void SubScreenAnimation::ResetAnimation() {
    mIsFirstMarkerShown = TRUE;
    mFirstMarkerPosX = mMarkerStartPosX;
    mFirstMarkerPosY = mMarkerStartPosY;
    mSecondMarkerAnimation.SetupEntryTable(gAnimationTables, 1, 1, 0x1000, 0);
    if (mLevel == 0) {
        mTargetAnimation.SetupEntryTable(gAnimationTables, 0, 2, 0x1000, 0);
    }
    mHandlerFunc = &SubScreenAnimation::AdvanceFirstApproach;
    mDrawFunc = &SubScreenAnimation::DrawFirstMarker;
}

void SubScreenAnimation::AdvanceFirstApproach() {
    if (ApproachTargetValueHalfword(&mFirstMarkerPosX, (s16) (mTargetPosX + 13), 1)) {
        EnterFirstPulseState();
    }
}

void SubScreenAnimation::EnterFirstPulseState() {
    mIsFirstMarkerShown = FALSE;
    mTimer = 0x2c;
    mPulseCount = 0;
    mPulseFrames = 0;
    ApproachTargetValue2(&mLevel, 2, 1);
    if (mLevel == 2) {
        mUnk_68 = 0x2000;
    }
    mHandlerFunc = &SubScreenAnimation::AdvanceFirstPulse;
    mDrawFunc = 0;
}

EntryTableRow gTargetFrames[8] = {
    {&gTargetEntry, 6, 0}, {gTargetAlternateEntries, 6, 0}, {&gTargetEntry, 6, 0}, {gTargetAlternateEntries, 6, 0},
    {&gTargetEntry, 6, 0}, {gTargetAlternateEntries, 6, 0}, {&gTargetEntry, 6, 0}, {gTargetAlternateEntries, 6, 0}};

void SubScreenAnimation::AdvanceFirstPulse() {
    s32 randomValue;

    if (mLevel == 1) {
        mTargetAnimation.AdvanceEntryTable();
    } else if (ApproachTargetValue2(&mPulseFrames, 5, 1)) {
        mPulseFrames = 0;
        if (!ApproachTargetValue2(&mPulseCount, 8, 1)) {
            if (mPulseCount & 1) {
                mTargetScale = 0x2000;
            } else {
                mTargetScale = 0x1000;
            }
        }
    }
    if (ApproachTargetValue2(&mTimer, 0, 1)) {
        randomValue = AdvanceRandomAndCount() >> 20;
        if (mLevel == 1 && mRoundCount != 0 && (mRoundCount == 1 || randomValue > 0x800)) {
            ResetAnimation();
            return;
        }
        EnterSecondApproachState();
    }
}

void SubScreenAnimation::DrawFirstMarker() {
    if (mIsFirstMarkerShown == 0) {
        return;
    }
    AddSubOamEntriesWithScale(gSubScreenEntryLists[4], mFirstMarkerPosX, mFirstMarkerPosY, 16, 0, 0, NULL, 0, NULL, 0);
}

void SubScreenAnimation::EnterSecondApproachState() {
    mIsFirstMarkerShown = 1;
    mSecondMarkerPosX = mMarkerStartPosX;
    mSecondMarkerPosY = mMarkerStartPosY;
    mHandlerFunc = &SubScreenAnimation::AdvanceSecondApproach;
    mDrawFunc = &SubScreenAnimation::DrawSecondMarker;
}

void SubScreenAnimation::AdvanceSecondApproach() {
    if (ApproachTargetValueHalfword(&mSecondMarkerPosX, (s16) (mTargetPosX + 15), 1) != 0) {
        EnterSecondPulseState();
    }
    mSecondMarkerAnimation.AdvanceEntryTable();
}

void SubScreenAnimation::EnterSecondPulseState() {
    mIsFirstMarkerShown = 1;
    if (ApproachTargetValue2(&mLevel, 0, 1) != 0) {
        mTargetAnimation.SetupEntryTable(gAnimationTables, 0, 4, 0x1000, 0);
    } else {
        mUnk_68 = 0x1000;
    }
    mHandlerFunc = &SubScreenAnimation::AdvanceSecondPulse;
    mTimer = 0x28;
    mBlinkTimer = mTimer + 0x20;
    mPulseCount = 0;
    mPulseFrames = 0;
}

void SubScreenAnimation::AdvanceSecondPulse() {
    if (mLevel == 0) {
        mTargetAnimation.AdvanceEntryTable();
    } else if (ApproachTargetValue2(&mPulseFrames, 5, 1) != 0) {
        mPulseFrames = 0;
        if (ApproachTargetValue2(&mPulseCount, 8, 1) == 0) {
            if (mPulseCount & 1) {
                mTargetScale = 0x1000;
            } else {
                mTargetScale = 0x2000;
            }
        }
    }
    if (ApproachTargetValue2(&mTimer, 0, 1) != 0) {
        EnterLeaveState();
    }
}

void SubScreenAnimation::EnterLeaveState() {
    mIsFirstMarkerShown = 1;
    mHandlerFunc = &SubScreenAnimation::AdvanceLeave;
}

void SubScreenAnimation::AdvanceLeave() {
    s32 randomValue;

    if (ApproachTargetValueHalfword(&mSecondMarkerPosX, -8, 1) == 0) {
        return;
    }
    if (mLevel == 0) {
        ApproachTargetValue2(&mRoundCount, 2, 1);
        ResetAnimation();
        return;
    }
    if (mRoundCount == 2) {
        randomValue = AdvanceRandomAndCount() >> 20;
        if (randomValue > 0x800) {
            ResetAnimation();
            return;
        }
        EnterSecondApproachState();
        return;
    }
    EnterSecondApproachState();
}

void SubScreenAnimation::DrawSecondMarker() {
    mSecondMarkerAnimation.AddCurrentRowSubOamEntries(mSecondMarkerPosX, mSecondMarkerPosY, 0, 0, 0, NULL, 0, NULL, 0);
}

void SubScreenAnimation::DrawTarget() {
    ApproachTargetValue2(&mBlinkTimer, 0, 1);
    if (mBlinkTimer & 1) {
        return;
    }
    PlaneVector scale(mTargetScale, mTargetScale);
    mTargetAnimation.AddCurrentRowSubOamEntries(mTargetPosX, mTargetPosY, 0, mPaletteOffset, 0, &scale, 0, NULL, 0);
}

S16PointXY::~S16PointXY() {}
