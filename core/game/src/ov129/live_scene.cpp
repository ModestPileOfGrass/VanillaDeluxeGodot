#include "ov129/live_scene.h"
#include "ov129/common.h"
#include "ov129/multi_scene_state_machine.h"
#include "autoload_2/sine_table.h"
#include "types.h"
#include "main/brightness_fade.h"
#include "main/end_fade_process.h"
#include "main/kind_overlays.h"
#include "main/main_oam_entries.h"
#include "main/connection_callback_queue.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "main/remembered_game_state.h"
#include "main/file_loading.h"
#include "main/archive_slots.h"
#include "main/common.h"
#include "ov127/matrix_entry.h"
#include "ov130/common.h"
#include "ov130/window_fade.h"
#include "registers.h"
#include "fixed_point_graphics_setup.h"
#include "background_pointer_getters.h"
#include "geometry_clear_fog_and_matrix_stack.h"
#include "vram_load_2d_graphics.h"
#include "model_draw_state.h"
#include "vram_bank_display_setup.h"
#include "vram_bank_display_setup_4.h"
#include "uncompress_to_halfwords.h"
#include "ov130/sound_engine.h"
#include "ov130/object_archive_loading.h"
#include "ov130/mgvs_sound_ids.h"
#include "ov127/climb_decor_marker_entries.h"

static inline s32 LookupLevelNumber(s32 level) {
    s32 result = 3;
    switch (level) {
        case 1:
            result = 5;
            break;
        case 2:
            result = 7;
            break;
    }
    return result;
}

Camera *gCurrentCamera;
LiveScene *gLiveScene;
Camera *gSecondCamera;
void *gObjCharsFile;
void *gObjPlttFile;
OamMatrixRecord gSubOamCopy[128];
Camera *gFirstCamera;

s32 gPlayerOrder[4] = {0, 1, 2, 3};

LiveScene::LiveScene() {
    mUnk_b4 = 0;
    mUnk_b8 = 0;
    gLiveScene = this;
    mRoundIndex = 0;
    mEntryAlternateTimer = 0;
}

LiveScene::~LiveScene() {
    gLiveScene = NULL;
}

BOOL LiveScene::TryContinueFrameStart() {
    return TRUE;
}

s32 LiveScene::UpdateBeforeGeometryFlush() {
    return 1;
}

BOOL LiveScene::TryContinueVBlankWrite() {
    return TRUE;
}

s32 LiveScene::UpdateOnVBlank() {
    return 1;
}

void LiveScene::StartNextSceneRequest() {
    RequestObjectIfChangedWithValue(gObjectIdToRequest, 0, 0);
}

void LiveScene::func_v29() {
    RequestObjectIfChangedWithValue(0x14f, 0, 0);
}

s32 LiveScene::GetScreenMode() {
    return 0;
}

BOOL LiveScene::TryPassCreateGate() {
    if (!EndFadeProcess::TryPassCreateGate()) {
        return FALSE;
    }
    SetActiveObjectFade(&gWindowFade);
    gWindowFade.RequestFadeKind(0);
    gMainDispcntBits13to15 = 0;
    gSubDispcntBits13to15 = 0;
    if (!AdvanceRandomSeedSyncWrapper()) {
        return FALSE;
    }
    u8 presentParticipantCount = gPresentParticipantCount;
    mFirstPlayer = (s32) GetParticipantRandomSeed(gOwnParticipantIndex) % presentParticipantCount;
    if (GetScreenMode() == 0) {
        FlushAndDisableG3x();
    } else {
        FlushAndEnableG3x();
    }
    ResetKindCoordsAndLayer();
    for (s32 i = 0; i < 4; i++) {
        gPlayerOrder[i] = i;
    }
    SetupBanksAndLoadObjFiles();
    mLinkLevelTileIndex = 600;
    mObjPaletteIndex = 15;
    return TRUE;
}

void LiveScene::ProcessCreateResult(s32 result) {
    if (result == 2) {
        StopMusicIfKindZeroElseStart();
    }
    Scene::ProcessCreateResult(result);
}

void LiveScene::ProcessDeleteResult(s32 result) {
    if (result == 2) {
        RemoveButtonsOfKind(47);
    }
    Scene::ProcessDeleteResult(result);
}

BOOL LiveScene::TryPassExecuteGate() {
    s32 i;
    if (!EndFadeProcess::TryPassExecuteGate()) {
        return FALSE;
    }
    if (gSeqStartedLatch != 0) {
        if (CountPlayingSeqsOfPlayerOne() == 0) {
            SetLowMusicTargetSmallStepFlagOff();
            gSeqStartedLatch = 0;
        }
    }
    if (mStateMachine.mStopped == 0) {
        AdvanceTouchButtons();
        mStateMachine.AdvanceTimerAndHandlerFunc();
    }
    AdvanceParticlePool();
    if (mIsFadeClearSkipped == 0) {
        if (gLastSetObjectFade->IsFadeClear() == 0) {
            return FALSE;
        }
    }
    mEntryAlternateTimer++;
    if (mEntryAlternateTimer >= 40) {
        mEntryAlternateTimer = 0;
    }
    for (i = 0; i < 4; i++) {
        if (gParticipantFlags[i] & 2) {
            if (ApproachTargetValue(&gPlayerOrder[i], gPresentParticipantCount, 1)) {
                gPlayerOrder[i] = 0;
            }
        }
    }
    return TRUE;
}

void LiveScene::ProcessExecuteResult(s32 result) {
    EndFadeProcess::ProcessExecuteResult(result);
}

s32 LiveScene::TryPassDrawGate() {
    if (!EndFadeProcess::TryPassDrawGate()) {
        return 0;
    }
    DrawTouchButtons();
    if (mStateMachine.mStopped == 0) {
        mStateMachine.DrawByDrawFunc();
        DrawTouchButtons();
    }
    DrawParticlePool();
    return 1;
}

void LiveScene::SetupBanksAndLoadObjFiles() {
    gScreenGap = 0;
    reg_GXS_DB_DISPCNT |= 0x10000;
    GX_SetGraphicsMode(1, 0, 0);
    GXS_SetGraphicsMode(0);
    reg_GXS_DB_DISPCNT &= 0xffcfffef;
    reg_GX_POWCNT = reg_GX_POWCNT | 0x8000;
    DisableAllVramBanks();
    ClearBgScrolls();
    reg_GX_DISPCNT = reg_GX_DISPCNT & ~0x7000000;
    reg_GX_DISPCNT = reg_GX_DISPCNT & ~0x38000000;
    GX_SetBankForBG(3);
    GX_SetBankForOBJ(16);
    gMainDispcntFlags = 16;
    GX_SetBankForSubBG(4);
    GX_SetBankForSubOBJ(8);
    void *loadedFile = LoadFileToHeapAndStoreCache(FILE_MGVS_COMMON_US_D_2D_MGVS_COMMON_NCG_BIN);
    u8 *vramDest = OBJ_VRAM_U8;
    vramDest += 0x4000;
    UncompressToHalfwords(loadedFile, vramDest);
    vramDest = SUB_OBJ_VRAM_U8;
    vramDest += 0x4000;
    UncompressToHalfwords(loadedFile, vramDest);
    FreeBlockIfNotNull(loadedFile);
    loadedFile = LoadFileToHeapAndStoreCache(FILE_MGVS_COMMON_D_2D_MGVS_COMMON_NCL_BIN);
    FlushCacheRangeOrAll(loadedFile, 0x100);
    GX_LoadOBJPltt(loadedFile, 0x100, 0x100);
    GXS_LoadOBJPltt(loadedFile, 0x100, 0x100);
    FreeBlockIfNotNull(loadedFile);
    gSubDispcntFlags = 16;
    ResetButtonsParticlesAndTileSlots();
    RemoveButtonsOfKind(47);
    SetIrqsPerFrame(1);
}

s32 LiveScene::GetOpenCount() {
    return 0;
}

s32 GetPlayerInOrder(s32 slot) {
    return gPlayerOrder[slot];
}

void StartLiveSceneState(s32 state) {
    if (gLiveScene == NULL) {
        return;
    }
    gLiveScene->mStateMachine.StartState(state);
}

void DrawMultiEntryList2(s32 drawX, s32 drawY, s32 drawMode, s32 drawArg) {
    DrawEntryOnScreenWithNullMatrix(gMultiEntryLists[2], drawX, drawY, drawMode, drawArg);
}

void DrawCenteredTimerAndEntry(s32 value) {
    DrawNumberByDivision(128, 12, value, 1, 0, NUMBER_ALIGNMENT_CENTERED_ON_X, 0);
    DrawMatrixEntryOnUpperAsIs(gMultiEntryLists[3], 96, 12, NULL);
}

void LiveScene::DrawAlternatingEntry(s32 drawX, s32 drawY) {
    s32 entryIndex;
    if (mEntryAlternateTimer < 20) {
        entryIndex = 20;
    } else {
        entryIndex = 21;
    }
    DrawEntriesOnLower(gMultiEntryLists[entryIndex], drawX, drawY, -1, -1);
}

void DrawEntryByIndex(s32 entryIndex, s32 drawX, s32 drawY, s32 drawMode, s32 drawArg) {
    DrawEntriesOnScreen(gMarkerEntryTables[entryIndex], drawX, drawY, drawMode, drawArg);
}

void DrawNumberPlusOneAndEntry(s32 valueMinusOne, s32 drawX, s32 drawY, s32 drawMode, s32 drawArg) {
    OamSourceEntry *entry;
    switch (LookupLevelNumber(gSelectedLevel)) {
        case 3:
            entry = gSelectedLevelEntries[0];
            break;
        case 5:
            entry = gSelectedLevelEntries[1];
            break;
        case 7:
        default:
            entry = gSelectedLevelEntries[2];
            break;
    }
    DrawSixDigitNumber(drawX - 12, drawY + 7, valueMinusOne + 1, drawMode, drawArg, 0, 50);
    DrawEntriesOnScreen(entry, drawX, drawY, drawMode, drawArg);
}

void DrawNumberByDivision(s32 drawX, s32 drawY, s32 value, s32 drawMode, s32 drawArg, s32 alignment, s32 glyphBase) {
    u32 rest = value;
    s32 digitCount;
    s32 offset;
    digitCount = 0;
    while (rest != 0) {
        rest /= 10;
        digitCount++;
    }
    offset = 0;
    switch (alignment) {
        case NUMBER_ALIGNMENT_CENTERED_ON_X:
            offset = digitCount * 8 - 8;
            break;
        case NUMBER_ALIGNMENT_LAST_DIGIT_AT_X:
            break;
        case NUMBER_ALIGNMENT_FIRST_DIGIT_AT_X:
            offset = digitCount * 16 - 16;
            break;
    }
    if (value == 0) {
        DrawEntryOnScreenWithNullMatrix(gMultiDigitGlyphEntryLists[glyphBase], drawX, drawY, drawMode, drawArg);
        return;
    }
    while (value > 0) {
        DrawEntryOnScreenWithNullMatrix(gMultiDigitGlyphEntryLists[value % 10 + glyphBase], drawX + offset, drawY,
                                        drawMode, drawArg);
        value /= 10;
        offset -= 16;
    }
}

void DrawFourDigitNumberWithMatrix(s32 drawX, s32 drawY, s32 value, s32 drawMode, s32 drawArg, s32 scale, u16 angle,
                                   s32 glyphBase) {
    s32 thousands;
    s32 tens;
    s32 hundreds;
    s32 matrix[4];
    if (value >= 9999) {
        value = 9999;
    }
    thousands = 0;
    hundreds = 0;
    tens = 0;
    while (value >= 1000) {
        value -= 1000;
        thousands++;
    }
    while (value >= 100) {
        value -= 100;
        hundreds++;
    }
    while (value >= 10) {
        value -= 10;
        tens++;
    }
    WriteScaledRotationMatrix(matrix, angle, scale);
    if (thousands != 0) {
        DrawMatrixEntryOnScreen(gMultiDigitGlyphEntryLists[thousands + glyphBase], drawX - 48, drawY, drawMode, drawArg,
                                matrix);
        DrawMatrixEntryOnScreen(gMultiDigitGlyphEntryLists[hundreds + glyphBase], drawX - 16, drawY, drawMode, drawArg,
                                matrix);
        DrawMatrixEntryOnScreen(gMultiDigitGlyphEntryLists[tens + glyphBase], drawX + 16, drawY, drawMode, drawArg,
                                matrix);
        drawX += 48;
    } else if (hundreds != 0) {
        DrawMatrixEntryOnScreen(gMultiDigitGlyphEntryLists[hundreds + glyphBase], drawX - 32, drawY, drawMode, drawArg,
                                matrix);
        DrawMatrixEntryOnScreen(gMultiDigitGlyphEntryLists[tens + glyphBase], drawX, drawY, drawMode, drawArg, matrix);
        drawX += 32;
    } else if (tens != 0) {
        DrawMatrixEntryOnScreen(gMultiDigitGlyphEntryLists[tens + glyphBase], drawX - 16, drawY, drawMode, drawArg,
                                matrix);
        drawX += 16;
    }
    DrawMatrixEntryOnScreen(gMultiDigitGlyphEntryLists[value + glyphBase], drawX, drawY, drawMode, drawArg, matrix);
}

void DrawSixDigitNumber(s32 drawX, s32 drawY, s32 value, s32 drawMode, s32 drawArg, s32 alignment, s32 glyphBase) {
    s32 digits[6];
    s32 i;
    s32 j;
    if (value >= 999999) {
        value = 999999;
    }
    for (i = 0; i < 6; i++) {
        digits[i] = 0;
    }
    digits[0] = value;
    while (digits[0] >= 100000) {
        digits[5]++;
        digits[0] -= 100000;
    }
    while (digits[0] >= 10000) {
        digits[4]++;
        digits[0] -= 10000;
    }
    while (digits[0] >= 1000) {
        digits[3]++;
        digits[0] -= 1000;
    }
    while (digits[0] >= 100) {
        digits[2]++;
        digits[0] -= 100;
    }
    while (digits[0] >= 10) {
        digits[1]++;
        digits[0] -= 10;
    }
    if (glyphBase == 0) {
        glyphBase = 10;
    } else if (glyphBase == 0) {
        glyphBase = 10;
    } else if (glyphBase == 20) {
        glyphBase = 30;
    } else if (glyphBase == 10) {
        glyphBase = 10;
    }
    if (digits[5] != 0) {
        if (alignment == 0) {
            drawX -= 20;
        } else if (alignment == 1) {
            drawX -= 40;
        }
        for (j = 5, i = 0; i < 5; i++, j--) {
            DrawEntryOnScreenWithNullMatrix(gMultiDigitGlyphEntryLists[glyphBase + digits[j]], drawX, drawY, drawMode,
                                            drawArg);
            drawX += 8;
        }
    } else if (digits[4] != 0) {
        if (alignment == 0) {
            drawX -= 16;
        } else if (alignment == 1) {
            drawX -= 32;
        }
        for (i = 4, j = 0; j < 4; j++, i--) {
            DrawEntryOnScreenWithNullMatrix(gMultiDigitGlyphEntryLists[glyphBase + digits[i]], drawX, drawY, drawMode,
                                            drawArg);
            drawX += 8;
        }
    } else if (digits[3] != 0) {
        if (alignment == 0) {
            drawX -= 12;
        } else if (alignment == 1) {
            drawX -= 24;
        }
        for (i = 3, j = 0; j < 3; j++, i--) {
            DrawEntryOnScreenWithNullMatrix(gMultiDigitGlyphEntryLists[glyphBase + digits[i]], drawX, drawY, drawMode,
                                            drawArg);
            drawX += 8;
        }
    } else if (digits[2] != 0) {
        if (alignment == 0) {
            drawX -= 8;
        } else if (alignment == 1) {
            drawX -= 16;
        }
        for (i = 2, j = 0; j < 2; j++, i--) {
            DrawEntryOnScreenWithNullMatrix(gMultiDigitGlyphEntryLists[glyphBase + digits[i]], drawX, drawY, drawMode,
                                            drawArg);
            drawX += 8;
        }
    } else if (digits[1] != 0) {
        if (alignment == 0) {
            drawX -= 4;
        } else if (alignment == 1) {
            drawX -= 8;
        }
        DrawEntryOnScreenWithNullMatrix(gMultiDigitGlyphEntryLists[glyphBase + digits[1]], drawX, drawY, drawMode,
                                        drawArg);
        drawX += 8;
    }
    DrawEntryOnScreenWithNullMatrix(gMultiDigitGlyphEntryLists[digits[0] + glyphBase], drawX, drawY, drawMode, drawArg);
}

void LiveScene::func_v31() {}
