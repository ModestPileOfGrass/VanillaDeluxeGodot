#include "ov128/value_table_scene.h"
#include "ov128/two_camera_scene.h"
#include "types.h"
#include "ov128/common.h"
#include "ov128/value_table_scene_state_machine.h"
#include "autoload_2/sine_table.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "main/kind_overlays.h"
#include "main/main_oam_entries.h"
#include "main/remembered_game_state.h"
#include "main/file_loading.h"
#include "main/archive_slots.h"
#include "main/common.h"
#include "ov127/character.h"
#include "registers.h"
#include "fixed_point_graphics_setup.h"
#include "background_pointer_getters.h"
#include "geometry_clear_fog_and_matrix_stack.h"
#include "vram_load_2d_graphics.h"
#include "model_draw_state.h"
#include "vram_bank_display_setup.h"
#include "vram_bank_display_setup_4.h"
#include "uncompress_to_halfwords.h"

Camera *gSceneFirstCamera;
const u8 gSoundSeqOffsetTable[5] = {0, 0x40, 0x80, 0xc0, 0xc0};
Camera *gSceneSecondCamera;
void *gSceneObjCharsFile;
OamMatrixRecord gSceneSubOamCopy[128];
Camera *gSceneCurrentCamera;
void *gSceneObjPlttFile;

static inline void *GetObjVram() {
    return OBJ_VRAM_PTR;
}

static inline u8 *GetObjPlttCopy(ValueTableScene *scene) {
    return scene->mObjPlttCopy;
}

static inline s16 ComputeAbsoluteShort(s16 value) {
    if (value < 0) {
        value = -value;
    }
    return value;
}

void SetupSubBgBanksAndCapture(void) {
    reg_GX_POWCNT |= 0x8000;
    GX_ResetBankForSubOBJ();
    GX_SetBankForSubBG(4);
    GX_SetBankForLCDC(8);
    reg_GX_DISPCAPCNT = 0x80330010;
    gSubDispcntFlags &= ~16;
    gSubDispcntFlags |= 4;
    reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & ~0x1f00) | (gSubDispcntFlags << 8);
    reg_G2S_DB_BG2CNT = (reg_G2S_DB_BG2CNT & 0x43) | 0x4284;
    reg_G2S_DB_BG2CNT &= ~3;
    reg_G2S_DB_BG2CNT &= ~0x40;
}

void SetupSubObjBanksAndCapture(void) {
    reg_GX_POWCNT &= ~0x8000;
    GX_ResetBankForSubBG();
    GX_SetBankForSubOBJ(8);
    GX_SetBankForLCDC(4);
    reg_GX_DISPCAPCNT = 0x80360010;
    GXS_SetGraphicsMode(5);
    gSubDispcntFlags |= 16;
    gSubDispcntFlags &= ~4;
    reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & ~0x1f00) | (gSubDispcntFlags << 8);
}

void InitSubOamEntries(void) {
    s32 clearIndex;
    s32 colLeft;
    s32 rowTop;
    s32 entryIndex;
    s32 tileRow;
    s32 tileColumn;
    reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & ~0x60) | 0x20;
    entryIndex = 0;
    for (clearIndex = 0; clearIndex < 128; clearIndex++) {
        gSceneSubOamCopy[clearIndex].mPositionAndFlags = 0;
        gSceneSubOamCopy[clearIndex].mTileAndMatrixBits = 0;
    }

    for (rowTop = 0, tileRow = 0; rowTop < 192; rowTop += 64, tileRow += 8) {
        colLeft = 0;
        tileColumn = 0;
        do {
            gSceneSubOamCopy[entryIndex].mPositionAndFlags = rowTop & 0xff | 0xc0000c00 | (colLeft & 0x1ff) << 16;
            gSceneSubOamCopy[entryIndex].mTileBits = tileColumn + ((u32) tileRow << 5) | TILE_BITS_PALETTE_MASK;
            colLeft += 64;
            tileColumn += 8;
            entryIndex++;
        } while (colLeft < 256);
    }

    FlushCacheRangeOrAll(gSceneSubOamCopy, 1024);
    GXS_LoadOAM(gSceneSubOamCopy, 0, 1024);
}

void UploadSubOamEntries(void) {
    GXS_LoadOAM(gSceneSubOamCopy, 0, 1024);
}

void SetupSubObjAndBgBanks(void) {
    GX_ResetBankForSubBG();
    GX_ResetBankForSubOBJ();
    GX_SetBankForSubOBJ(8);
    GX_SetBankForSubBG(4);
    reg_GXS_DB_DISPCNT &= 0xffcfffef;
}

void TwoCameraScene::SetupAfterCreateGate() {
    mSavedSubBgBank = GX_GetBankForSubBG();
    GX_SetBankForSubBG(128);
    GX_SetBankForSubBG(mSavedSubBgBank);
}

void TwoCameraScene::SetupBanksAndLoadObjFiles() {
    reg_GXS_DB_DISPCNT |= 0x10000;
    gMainDispcntFlags = 16;
    gSubDispcntFlags = 16;
    ClearBgScrolls();
    DisableAllVramBanks();
    gIsMainOamOnly = 1;
    DisableEachVramBankWrapper();
    GX_SetBankForTex(1);
    GX_SetBankForTexPltt(64);
    reg_GX_DISPCNT &= ~0x7000000;
    reg_GX_DISPCNT &= ~0x38000000;
    GX_SetBankForBGExtPltt(0);
    GX_SetBankForOBJ(16);
    GX_SetBankForBG(2);
    gSceneObjCharsFile = LoadFileToHeapAndStoreCache(FILE_MG_COMMON_US_D_2D_MG_COMMON_NCG_BIN);
    u16 *mainObjVram = OBJ_VRAM_U16;
    UncompressToHalfwords(gSceneObjCharsFile, mainObjVram + 0x2000);
    gSceneObjPlttFile = LoadFileToHeapAndStoreCache(FILE_MG_COMMON_D_2D_MG_COMMON_NCL_BIN);
    GX_LoadOBJPltt(gSceneObjPlttFile, 256, 256);
    GXS_LoadOBJPltt(gSceneObjPlttFile, 256, 256);
    ResetVramAllocators();
    ResetButtonsParticlesAndTileSlots();
    InitSubOamEntries();
    SetIrqsPerFrame(1);
    GX_SetGraphicsMode(1, 0, 1);
    GXS_SetGraphicsMode(5);
    reg_GX_DISPCNT &= 0xffcfffef;
    gSceneCurrentCamera = mCameras;
    gSceneFirstCamera = mCameras;
    gSceneSecondCamera = &mCameras[1];
}

void TwoCameraScene::ClearMainOamOnly() {
    gIsMainOamOnly = 0;
}

BOOL TwoCameraScene::TryPassCreateGate() {
    if (ValueTableScene::TryPassCreateGate() == 0) {
        return FALSE;
    }
    mUnk_2ea8 = 0;
    return TRUE;
}

void TwoCameraScene::ProcessCreateResult(s32 result) {
    if (result == 2) {
        mEmitterManagers.InitEmitterManagers(0);
    }
    ValueTableScene::ProcessCreateResult(result);
}

BOOL TwoCameraScene::TryPassExecuteGate() {
    if (ValueTableScene::TryPassExecuteGate() == 0) {
        return FALSE;
    }
    if (gElapsedFrames & 1) {
        mEmitterManagers.AdvanceEmitterManagers();
    }
    return TRUE;
}

s32 TwoCameraScene::TryPassDrawGate() {
    if (ValueTableScene::TryPassDrawGate() == 0) {
        return 0;
    }
    DrawEmitterManagers();
    return 1;
}

void TwoCameraScene::ProcessDrawResult(s32 result) {
    s32 vCount = reg_GX_VCOUNT;
    if (vCount > 185 && vCount <= 192) {
        do {
            vCount = reg_GX_VCOUNT;
        } while (vCount < 192);
    }
    EndFadeProcess::ProcessDrawResult(result);
}

void TwoCameraScene::ProcessDeleteResult(s32 result) {
    if (result == 2) {
        NNS_G3dGlbLightVector(0, 0, -2896, -2896);
        NNS_G3dGlbLightColor(0, 0x7fff);
        NNS_G3dGlbLightVector(1, 0, -2896, -2896);
        NNS_G3dGlbLightColor(1, 0x7fff);
        ClearMainOamOnly();
        FreeBlockIfNotNull(gSceneObjCharsFile);
        FreeBlockIfNotNull(gSceneObjPlttFile);
    }
    gIsSubBgCaptureSetUp = 0;
    ValueTableScene::ProcessDeleteResult(result);
}

BOOL TwoCameraScene::TryContinueVBlankWrite() {
    if (ValueTableScene::TryContinueVBlankWrite() == 0) {
        return FALSE;
    }
    if (GetOpenCount() == 0) {
        if (gIsBufferSwappedThisVBlank == 0) {
            return FALSE;
        }
        if (gCurrentCameraIndex == 0) {
            gCurrentCameraIndex = 1;
        } else {
            gCurrentCameraIndex = 0;
        }
        gSceneCurrentCamera = &mCameras[gCurrentCameraIndex];
        gSceneCurrentCamera->RefreshMatrices();
        if (gCurrentCameraIndex == 1) {
            SetupSubObjBanksAndCapture();
        } else {
            SetupSubBgBanksAndCapture();
            if (gIsSubBgCaptureSetUp == 0) {
                reg_GXS_DB_DISPCNT = reg_GXS_DB_DISPCNT & ~0xe000;
                gIsSubBgCaptureSetUp = 1;
            }
        }
    }
    return TRUE;
}

s32 TwoCameraScene::UpdateOnVBlank() {
    return ValueTableScene::UpdateOnVBlank() != 0;
}

s32 TwoCameraScene::GetScreenMode() {
    return 2;
}

void StartSoundSeqWithPanFromX(s32 offsetTableIndex, s32 seqIndex, s32 fixedX) {
    seqIndex += gSoundSeqOffsetTable[offsetTableIndex];
    StartSoundSeqArcAndSetupTracks(0, seqIndex, 4, 0, 0, ComputeSoundPanFromCenterX2(fixedX));
}

s32 ComputeSoundPanFromCenterX2(s32 fixedX) {
    return ComputeSoundPanFromFixedX(fixedX + 0x80000);
}

void TwoCameraScene::OpenButtonPanel() {
    ValueTableScene::OpenButtonPanel();
}

void TwoCameraScene::CloseButtonPanel() {
    ValueTableScene::CloseButtonPanel();
}

void TwoCameraScene::SaveDisplayAndUploadPanelGraphics() {
    SetupSubObjAndBgBanks();
    gIsMainOamOnly = 0;
    mSavedSubBgBank = GX_GetBankForSubBG();
    GX_SetBankForSubBG(128);
    ValueTableScene::SaveDisplayAndUploadPanelGraphics();
}

void TwoCameraScene::RestoreDisplayAndObjCopies() {
    GX_SetBankForSubBG(mSavedSubBgBank);
    gIsMainOamOnly = 1;
    ValueTableScene::RestoreDisplayAndObjCopies();
    UploadSubOamEntries();
    if (gCurrentCameraIndex == 1) {
        SetupSubObjBanksAndCapture();
        return;
    }
    SetupSubBgBanksAndCapture();
    if (gIsSubBgCaptureSetUp == 0) {
        gIsSubBgCaptureSetUp = 1;
    }
}
