#include "ov127/scene.h"
#include "autoload_3/sound_player_state_and_kind_records.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/course_table.h"
#include "main/emitter_managers.h"
#include "types.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "main/minigames_text_screen.h"
#include "main/common.h"
#include "ov127/matrix_entry.h"
#include "ov127/common.h"
#include "background_pointer_getters.h"
#include "vram_load_2d_graphics.h"
#include "cpu_copy_clear_16.h"
#include "texture_vram_key_and_range_save.h"
#include "hblank_interrupt_and_texture_palette_size.h"
#include "vram_bank_display_setup_4.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "registers.h"

const u8 gDrawingBgPalette[32] = {0, 0, 0, 0, 0xff, 0x7f, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
                                  0, 0, 0, 0, 0,    0,    0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
u32 gPaletteFreeStart;
u32 gFourthRegionFreeEnd;
s32 gScreenGap;
Scene *gActiveScene;
u32 gDotRowScratch;
u32 gCurrentCameraIndex;
u32 gPaletteFreeEnd;
u32 gFirstRegionFreeStart;
u32 gThirdRegionFreeEnd;
u32 gThirdRegionFreeStart;
u32 gFourthRegionFreeStart;
u32 gFirstRegionFreeEnd;
u32 gSecondRegionFreeEnd;
u32 gSecondRegionFreeStart;
SceneForwarder gSceneForwarder;

static inline void FillHalfwords(void *destination, u16 fillValue, u32 size) {
    MIi_CpuClear16(fillValue, destination, size);
}

Scene::Scene() {
    gActiveScene = this;
    mEntryAlternateTimer = 0;
    KindTableRecord *kindRecord = gKindRecordsByNumber[mKindNumber];
    mMusicId = kindRecord->mMusicId;
    mMusicKind = kindRecord->mMusicKind;
}

Scene::~Scene() {
    gActiveScene = NULL;
}

void SetScreenGap(s32 gap) {
    gScreenGap = gap;
}

s32 GetScreenGap(void) {
    return gScreenGap;
}

void DrawEntryOnScreenWithNullMatrix(OamSourceEntry *entry, s32 column, s32 row, s32 screen, s32 priority) {
    if (screen == -1) {
        DrawMatrixEntryOnBoth(entry, column, row, -1, priority, NULL);
    } else if (screen == 0) {
        DrawMatrixEntryOnLower(entry, column, row, -1, priority, NULL);
    } else {
        DrawMatrixEntryOnUpper(entry, column, row, -1, priority, NULL);
    }
}

void DrawEntriesOnScreen(OamSourceEntry *entries, s32 column, s32 row, s32 screen, s32 priority) {
    if (screen == -1) {
        DrawEntriesOnBoth(entries, column, row, -1, priority);
    } else if (screen == 0) {
        DrawEntriesOnLower(entries, column, row, -1, priority);
    } else {
        DrawEntriesOnUpper(entries, column, row, -1, priority);
    }
}

void DrawMatrixEntryOnScreen(OamSourceEntry *entry, s32 column, s32 row, s32 screen, s32 priority, s32 *matrix) {
    if (screen == -1) {
        DrawMatrixEntryOnBoth(entry, column, row, -1, priority, matrix);
    } else if (screen == 0) {
        DrawMatrixEntryOnLower(entry, column, row, -1, priority, matrix);
    } else {
        DrawMatrixEntryOnUpper(entry, column, row, -1, priority, matrix);
    }
}

void ResetButtonsParticlesAndTileSlots(void) {
    s32 recordIndex;
    s32 flagColumn;
    RemoveButtonsOfKind(0x2f);
    for (recordIndex = 0; recordIndex < 64; recordIndex++) {
        gParticles[recordIndex].mTimer = 0;
    }

    u8 *flagRowPtr = gTileSlotInUse[0];
    for (flagColumn = 0; flagColumn < 3; flagColumn++) {
        flagRowPtr[0] = 0;
        flagRowPtr[3] = 0;
        flagRowPtr++;
    }

    gSlideSpeedPerCall = 16;
    gIsPressEnabled = 1;
    gWasKindOneOrTwoPressed = 0;
}

void OpenButton(s32 kind, s32 column, s32 row, s32 screen, s32 priority, s16 entranceStyle) {
    s32 buttonIndex;
    for (buttonIndex = 0; buttonIndex < 6; buttonIndex++) {
        if (gButtons[buttonIndex].mKind == TOUCH_BUTTON_KIND_REMOVED) {
            gButtons[buttonIndex].Open(kind, column, row, screen, priority, entranceStyle);
            return;
        }
    }
}

BOOL TryActivateButtonOfKind(s32 kind) {
    u32 touchIndex;
    ColumnRowPos buttonPos;
    s32 buttonIndex;
    s32 deltaColumn;
    s32 deltaRow;
    s32 pressIndex;
    s16 buttonRow;
    if (TryGetChangedDownTouchIndex(&touchIndex)) {
        u8 touchColumn = gTouchRecords[touchIndex].mX;
        u8 touchRow = gTouchRecords[touchIndex].mY;
        for (pressIndex = 0; pressIndex < 6; pressIndex++) {
            if (kind == gButtons[pressIndex].mKind && gButtons[pressIndex].mIsEnabled != 0 &&
                gButtons[pressIndex].mScreen != 1) {
                buttonPos.mColumn = gButtons[pressIndex].mPos.mColumn;
                buttonPos.mRow = gButtons[pressIndex].mPos.mRow;
                deltaColumn = buttonPos.mColumn - touchColumn;
                buttonRow = *((volatile s16 *) (&buttonPos.mRow));
                deltaRow = buttonRow - touchRow;
                if (deltaColumn <= 0x40 && deltaColumn >= -0x40 && deltaRow <= 0x13 && deltaRow >= -0x13 &&
                    gIsPressEnabled != 0) {
                    gButtons[pressIndex].StartPressed();
                    if ((u32) (kind - 1) <= 1) {
                        gWasKindOneOrTwoPressed = 1;
                    }
                }
            }
        }

    } else {
        for (buttonIndex = 0; buttonIndex < 6; buttonIndex++) {
            if (kind == gButtons[buttonIndex].mKind && gButtons[buttonIndex].IsPressFinished()) {
                if (kind != 1 && kind != 2) {
                    gIsPressEnabled = 1;
                }
                return TRUE;
            }
        }
    }
    return FALSE;
}

void RemoveButtonsOfKind(s32 kind) {
    TouchButton *button;
    s32 kindIndex;
    s32 anyIndex;
    if (kind == 0x2f) {
        for (anyIndex = 0; anyIndex < 6; anyIndex++) {
            button = &gButtons[anyIndex];
            if (button->mKind != TOUCH_BUTTON_KIND_REMOVED) {
                button->Remove();
            }
        }

    } else {
        for (kindIndex = 0; kindIndex < 6; kindIndex++) {
            if (button = &gButtons[kindIndex], kind == button->mKind) {
                button->Remove();
            }
        }
    }
}

void SetButtonShownByKind(s32 kind, u8 shownValue) {
    s32 buttonIndex;
    for (buttonIndex = 0; buttonIndex < 6; buttonIndex++) {
        if (kind == gButtons[buttonIndex].mKind) {
            gButtons[buttonIndex].mIsShown = shownValue;
        }
    }
}

s32 GetActiveSceneRoundIndex(void) {
    if (gActiveScene != NULL) {
        return gActiveScene->mRoundIndex;
    }
    return 0;
}

SceneForwarder::SceneForwarder() {
    mScene = NULL;
}

BOOL SceneForwarder::TryContinueFrameStart() {
    if (mScene != NULL) {
        mScene->TryContinueFrameStart();
    }
    return TRUE;
}

s32 SceneForwarder::UpdateBeforeGeometryFlush() {
    if (mScene != NULL) {
        mScene->UpdateBeforeGeometryFlush();
    }
    return 1;
}

BOOL SceneForwarder::TryContinueVBlankWrite() {
    if (mScene == NULL) {
        return TRUE;
    }
    return mScene->TryContinueVBlankWrite();
}

s32 SceneForwarder::UpdateOnVBlank() {
    if (mScene != NULL) {
        mScene->UpdateOnVBlank();
    }
    return 1;
}

void RequestNextScene(void) {
    if (gActiveScene == NULL) {
        return;
    }
    gActiveScene->StartNextSceneRequest();
}

void Scene::ResetDrawingBg(u8 isMainDrawn, s32 bgIndex, s32 paletteBank) {
    s32 screenEntry;
    s32 i;
    mIsMainDrawn = isMainDrawn;
    mDrawingBgIndex = bgIndex;
    for (i = 0, screenEntry = i, screenEntry += paletteBank << 12; i < 0x300; screenEntry++, i++) {
        switch (mDrawingBgIndex) {
            case 0:
                if (mIsMainDrawn != 0) {
                    FillHalfwords(BG0_SCR_U16() + i, screenEntry, 2);
                }
                FillHalfwords(SUB_BG0_SCR_U16() + i, screenEntry, 2);
                break;
            case 1:
                if (mIsMainDrawn != 0) {
                    FillHalfwords(BG1_SCR_U16() + i, screenEntry, 2);
                }
                FillHalfwords(SUB_BG1_SCR_U16() + i, screenEntry, 2);
                break;
            case 2:
                if (mIsMainDrawn != 0) {
                    FillHalfwords(BG2_SCR_U16() + i, screenEntry, 2);
                }
                FillHalfwords(SUB_BG2_SCR_U16() + i, screenEntry, 2);
                break;
            case 3:
                if (mIsMainDrawn != 0) {
                    FillHalfwords(BG3_SCR_U16() + i, screenEntry, 2);
                }
                FillHalfwords(SUB_BG3_SCR_U16() + i, screenEntry, 2);
                break;
            default:
                return;
        }
    }
    switch (mDrawingBgIndex) {
        case 0:
            if (mIsMainDrawn != 0) {
                MIi_CpuClear16(0, G2_GetBG0CharPtr(), 0x6000);
            }
            MIi_CpuClear16(0, G2S_GetBG0CharPtr(), 0x6000);
            break;
        case 1:
            if (mIsMainDrawn != 0) {
                MIi_CpuClear16(0, G2_GetBG1CharPtr(), 0x6000);
            }
            MIi_CpuClear16(0, G2S_GetBG1CharPtr(), 0x6000);
            break;
        case 2:
            if (mIsMainDrawn != 0) {
                MIi_CpuClear16(0, G2_GetBG2CharPtr(), 0x6000);
            }
            MIi_CpuClear16(0, G2S_GetBG2CharPtr(), 0x6000);
            break;
        case 3:
            if (mIsMainDrawn != 0) {
                MIi_CpuClear16(0, G2_GetBG3CharPtr(), 0x6000);
            }
            MIi_CpuClear16(0, G2S_GetBG3CharPtr(), 0x6000);
            break;
        default:
            return;
    }
    GX_LoadBGPltt(gDrawingBgPalette, paletteBank << 5, 0x20);
    GXS_LoadBGPltt(gDrawingBgPalette, paletteBank << 5, 0x20);
}

void Scene::DrawLine(s32 startColumn, s32 startRow, s32 endColumn, s32 endRow, s32 color, s32 size) {
    s32 deltaColumn;
    s32 deltaRow;
    s32 absDeltaColumn;
    s32 absDeltaRow;
    s32 errorAccum;
    s32 lastRow;
    if (startColumn == endColumn && startRow == endRow) {
        StampLinePoint(startColumn, startRow, color, size);
        return;
    }
    lastRow = endRow;
    StampLinePoint(startColumn, startRow, color, size);
    deltaColumn = endColumn - startColumn;
    deltaRow = endRow - startRow;
    absDeltaColumn = deltaColumn;
    absDeltaRow = deltaRow;
    if (deltaColumn < 0) {
        absDeltaColumn = -deltaColumn;
    }
    if (deltaRow < 0) {
        absDeltaRow = -deltaRow;
    }
    if (absDeltaColumn >= absDeltaRow) {
        errorAccum = absDeltaColumn / 2;
        while (1) {
            if (deltaColumn == 0) {
                StampLinePoint(startColumn, startRow, color, size);
                return;
            }
            if (deltaColumn > 0) {
                errorAccum += absDeltaRow;
                startColumn++;
                if (errorAccum > absDeltaColumn) {
                    if (deltaRow >= 0) {
                        startRow++;
                    } else {
                        startRow--;
                    }
                    errorAccum -= absDeltaColumn;
                }
                StampLinePoint(startColumn, startRow, color, size);
                if (startColumn == endColumn) {
                    return;
                }
            } else {
                errorAccum += absDeltaRow;
                startColumn--;
                if (errorAccum > absDeltaColumn) {
                    if (deltaRow >= 0) {
                        startRow++;
                    } else {
                        startRow--;
                    }
                    errorAccum -= absDeltaColumn;
                }
                StampLinePoint(startColumn, startRow, color, size);
                if (startColumn == endColumn) {
                    return;
                }
            }
        }

    } else {
        errorAccum = absDeltaRow / 2;
        while (1) {
            if (deltaRow == 0) {
                StampLinePoint(startColumn, startRow, color, size);
                return;
            }
            if (deltaRow > 0) {
                errorAccum += absDeltaColumn;
                startRow++;
                if (errorAccum > absDeltaRow) {
                    if (deltaColumn >= 0) {
                        startColumn++;
                    } else {
                        startColumn--;
                    }
                    errorAccum -= absDeltaRow;
                }
                StampLinePoint(startColumn, startRow, color, size);
                if (startRow == lastRow) {
                    return;
                }
            } else {
                errorAccum += absDeltaColumn;
                startRow--;
                if (errorAccum > absDeltaRow) {
                    if (deltaColumn >= 0) {
                        startColumn++;
                    } else {
                        startColumn--;
                    }
                    errorAccum -= absDeltaRow;
                }
                StampLinePoint(startColumn, startRow, color, size);
                if (startRow == lastRow) {
                    return;
                }
            }
        }
    }
}

void Scene::StampLinePoint(s32 centerColumn, s32 centerRow, s32 color, s32 size) {
    s32 i;
    s32 pixelColumn;
    s32 pixelRow;
    u8 *charPtr;
    s32 halfSize = size / 2;
    s32 k;
    s32 nibbleMask = 15;
    i = 0;
    k = i;
    for (; i < size; i++) {
        s32 j;
        for (j = k; j < size; j++) {
            pixelColumn = centerColumn - halfSize + j;
            pixelRow = centerRow - halfSize + i;
            if (pixelColumn < 0 || pixelColumn >= 256) {
                continue;
            }
            if (pixelRow < -0xc0 - gScreenGap) {
                continue;
            }
            if (pixelRow < -gScreenGap) {
                if (mIsMainDrawn == 0) {
                    continue;
                }
                switch (mDrawingBgIndex) {
                    case 0:
                        charPtr = BG0_CHAR_U8();
                        break;

                    case 1:
                        charPtr = BG1_CHAR_U8();
                        break;

                    case 2:
                        charPtr = BG2_CHAR_U8();
                        break;

                    case 3:
                        charPtr = BG3_CHAR_U8();
                        break;

                    default:
                        return;
                }

                pixelRow += gScreenGap + 0xc0;
            } else {
                if (pixelRow < 0 || pixelRow >= 0xc0) {
                    continue;
                }
                switch (mDrawingBgIndex) {
                    case 0:
                        charPtr = SUB_BG0_CHAR_U8();
                        break;

                    case 1:
                        charPtr = SUB_BG1_CHAR_U8();
                        break;

                    case 2:
                        charPtr = SUB_BG2_CHAR_U8();
                        break;

                    case 3:
                        charPtr = SUB_BG3_CHAR_U8();
                        break;

                    default:
                        return;
                }
            }
            charPtr = charPtr + (pixelColumn / 8 + pixelRow / 8 * 32 << 5) + (pixelRow & 7) * 4;
            MIi_CpuCopy32(charPtr, &gDotRowScratch, 4);
            gDotRowScratch = gDotRowScratch & (-1 ^ nibbleMask << (pixelColumn & 7) * 4) | color
                                                                                               << (pixelColumn & 7) * 4;
            MIi_CpuCopy32(&gDotRowScratch, charPtr, 4);
        }
    }
}

void StopMusicIfKindZeroElseStart(void) {
    if (gActiveScene == NULL) {
        return;
    }
    if (GetMusicKind() == 0) {
        StopMusic(1);
        return;
    }
    StartMusicOrStopIfNegative(GetMusicId());
}

void StopMusicOrStartSceneMusic(void) {
    if (gActiveScene == NULL) {
        return;
    }
    s32 musicKind = GetMusicKind();
    if (musicKind == 0) {
        StopMusic(1);
        return;
    }
    if (musicKind != 1) {
        return;
    }
    StartMusicOrStopIfNegative(GetMusicId());
}

void StartJingle(s32 jingleId) {
    if (gActiveScene == NULL) {
        return;
    }
    GetMusicKind();
    s32 mainVolume;
    if (IsKindNumberWithoutOverlay(gActiveScene->mKindNumber)) {
        mainVolume = 0;
    } else {
        mainVolume = 0x40;
    }
    TryStartJingleAndSetVolumeTargets(jingleId, mainVolume, 0x7f, 0x7f000, 1);
}

void EndJingleAndStartSceneMusic(void) {
    TryStartJingleAndSetVolumeTargets(0, 0x7f, 0, 0x7f000, 1);
    if (gActiveScene == NULL) {
        return;
    }
    if (GetMusicKind() != 1) {
        return;
    }
    StartMusicOrStopIfNegative(GetMusicId());
}

s32 GetMusicId(void) {
    if (gActiveScene != NULL) {
        return gActiveScene->mMusicId;
    }
    return 18;
}

s32 GetMusicKind(void) {
    if (gActiveScene != NULL) {
        return gActiveScene->mMusicKind;
    }
    return 0;
}

void Scene::ResetWithStartCode(s32 startCode) {
    ResetForStartCode(startCode);
}

void Scene::ResetForStartCode(s32 startCode) {}

BOOL Scene::TryAllowSceneFinish(s32 callerState) {
    return TRUE;
}

void Scene::NotifyDealCycleReached() {}

void Scene::ProcessCreateResult(s32 createResult) {
    if (createResult == 2) {
        gSceneForwarder.mScene = this;
        gSceneHooks = &gSceneForwarder;
    }
    EndFadeProcess::ProcessCreateResult(createResult);
}

void Scene::ProcessDeleteResult(s32 deleteResult) {
    if (deleteResult == 2) {
        gSceneHooks = NULL;
        gSceneForwarder.mScene = NULL;
    }
    EndFadeProcess::ProcessDeleteResult(deleteResult);
}

void AllocCompressedTextureOffsets(u32 *texelOffsetOut, u32 *indexOffsetOut, u32 size) {
    u32 firstStart = gFirstRegionFreeStart;
    if (firstStart + size <= gFirstRegionFreeEnd && gSecondRegionFreeStart + (size >> 1) <= gSecondRegionFreeEnd) {
        *texelOffsetOut = firstStart;
        *indexOffsetOut = gSecondRegionFreeStart;
        gFirstRegionFreeStart = gFirstRegionFreeStart + size;
        gSecondRegionFreeStart = gSecondRegionFreeStart + (size >> 1);
        return;
    }
    u32 fourthStart = gFourthRegionFreeStart;
    u32 fourthNewStart = fourthStart + size;
    if (fourthNewStart <= gFourthRegionFreeEnd && fourthNewStart <= 0x60000 &&
        gThirdRegionFreeStart + (size >> 1) <= gThirdRegionFreeEnd) {
        *texelOffsetOut = fourthStart;
        *indexOffsetOut = gThirdRegionFreeStart;
        gFourthRegionFreeStart = gFourthRegionFreeStart + size;
        gThirdRegionFreeStart = gThirdRegionFreeStart + (size >> 1);
        return;
    }
    NopVramHook();
    HaltWithRegisters();
    *texelOffsetOut = 0;
    *indexOffsetOut = 0x20000;
}

void AllocTextureOffsetFromEnd(u32 *offsetOut, s32 size) {
    u32 fourthFree = gFourthRegionFreeEnd - gFourthRegionFreeStart;
    u32 thirdFree = gThirdRegionFreeEnd - gThirdRegionFreeStart;
    if (fourthFree >= size) {
        if (thirdFree >= size) {
            if ((thirdFree - size) * 2 > fourthFree - size) {
                *offsetOut = gThirdRegionFreeEnd - size;
                gThirdRegionFreeEnd = *offsetOut;
                return;
            }
        }
        *offsetOut = gFourthRegionFreeEnd - size;
        gFourthRegionFreeEnd = *offsetOut;
        return;
    }
    if (thirdFree >= size) {
        *offsetOut = gThirdRegionFreeEnd - size;
        gThirdRegionFreeEnd = *offsetOut;
        return;
    }
    u32 firstFree = gFirstRegionFreeEnd - gFirstRegionFreeStart;
    u32 secondFree = gSecondRegionFreeEnd - gSecondRegionFreeStart;
    if (firstFree >= size) {
        if (secondFree >= size) {
            if ((secondFree - size) * 2 > firstFree - size) {
                *offsetOut = gSecondRegionFreeEnd - size;
                gSecondRegionFreeEnd = *offsetOut;
                return;
            }
        }
        *offsetOut = gFirstRegionFreeEnd - size;
        gFirstRegionFreeEnd = *offsetOut;
        return;
    }
    if (secondFree >= size) {
        *offsetOut = gSecondRegionFreeEnd - size;
        gSecondRegionFreeEnd = *offsetOut;
        return;
    }
    NopVramHook();
    HaltWithRegisters();
    *offsetOut = 0;
}

u32 AllocPaletteVramOffset(u32 size, u32 fromStart) {
    u32 oldEdge;
    u32 newEdge;
    if (fromStart != 0) {
        oldEdge = gPaletteFreeStart;
        newEdge = oldEdge + ((size + 15) & 0xfff0);
        gPaletteFreeStart = newEdge;
        if (newEdge < gPaletteFreeEnd) {
            return oldEdge;
        }
        gPaletteFreeStart = oldEdge;
        HaltWithRegisters();
        return 0;
    }
    oldEdge = gPaletteFreeEnd;
    newEdge = oldEdge - ((size + 15) & 0xfff0);
    gPaletteFreeEnd = newEdge;
    if (gPaletteFreeStart < newEdge) {
        return newEdge;
    }
    gPaletteFreeEnd = oldEdge;
    HaltWithRegisters();
    return 0;
}

u32 AllocTextureVramKey(u32 size, u32 isCompressed) {
    u32 texelOffset;
    u32 indexOffset;
    if (isCompressed != 0) {
        AllocCompressedTextureOffsets(&texelOffset, &indexOffset, size);
    } else {
        AllocTextureOffsetFromEnd(&texelOffset, size);
    }
    return (((size >> 4) << 16) | (((u32) texelOffset >> 3) & 0xffff)) | (isCompressed << 31);
}

u32 AllocPaletteVramKey(u32 size, u32 fromStart) {
    u32 offset = AllocPaletteVramOffset(size, fromStart);
    return ((offset >> 3) & 0xffff) | ((size >> 3) << 16);
}

void ResetVramAllocators(void) {
    u32 textureBanks = GX_GetBankForTex();
    s32 slotCount;
    gPaletteFreeStart = 0;
    gPaletteFreeEnd = GX_GetSizeOfTexPltt();
    gFourthRegionFreeStart = 0;
    gThirdRegionFreeStart = 0;
    gSecondRegionFreeStart = 0;
    gFirstRegionFreeStart = 0;
    gFourthRegionFreeEnd = 0;
    gThirdRegionFreeEnd = 0;
    gSecondRegionFreeEnd = 0;
    gFirstRegionFreeEnd = 0;
    switch (textureBanks) {
        case 15:
            gFirstRegionFreeStart = 0;
            gSecondRegionFreeStart = 0x20000;
            gThirdRegionFreeStart = 0x30000;
            gFourthRegionFreeStart = 0x40000;
            gFirstRegionFreeEnd = 0x20000;
            gSecondRegionFreeEnd = 0x30000;
            gThirdRegionFreeEnd = 0x40000;
            gFourthRegionFreeEnd = 0x80000;
            slotCount = 4;
            break;
        case 1:
            gFirstRegionFreeStart = 0;
            gSecondRegionFreeStart = 0;
            gThirdRegionFreeStart = 0;
            gFourthRegionFreeStart = 0;
            gFirstRegionFreeEnd = 0x20000;
            gSecondRegionFreeEnd = 0;
            gThirdRegionFreeEnd = 0;
            gFourthRegionFreeEnd = 0;
            slotCount = 1;
            break;
        case 3:
            gFirstRegionFreeStart = 0;
            gSecondRegionFreeStart = 0x20000;
            gThirdRegionFreeStart = 0x30000;
            gFourthRegionFreeStart = 0;
            gFirstRegionFreeEnd = 0x20000;
            gSecondRegionFreeEnd = 0x30000;
            gThirdRegionFreeEnd = 0x40000;
            gFourthRegionFreeEnd = 0;
            slotCount = 2;
            break;
        default:
            HaltWithRegisters();
            break;
    }
    NNS_GfdInitFrmTexVramManager(slotCount, 1);
    NNS_GfdInitFrmPlttVramManager(gPaletteFreeEnd, 1);
    gAllocTextureVramKeyFunc = (s32) AllocTextureVramKey;
    gAllocPaletteVramKeyFunc = (s32) AllocPaletteVramKey;
    NopVramHook();
}

void NopVramHook(void) {}
