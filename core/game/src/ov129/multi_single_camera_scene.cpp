#include "ov129/live_scene.h"
#include "ov129/common.h"
#include "ov129/multi_single_camera_scene.h"
#include "autoload_2/sine_table.h"
#include "ov129/multi_scene_state_machine.h"
#include "types.h"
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
#include "registers.h"
#include "fixed_point_graphics_setup.h"
#include "background_pointer_getters.h"
#include "geometry_clear_fog_and_matrix_stack.h"
#include "vram_load_2d_graphics.h"
#include "model_draw_state.h"
#include "vram_bank_display_setup.h"
#include "vram_bank_display_setup_4.h"
#include "uncompress_to_halfwords.h"

const u8 gEightSoundIdOffsets[8] = {0, 0x40, 0x80, 0xc0, 0xc0, 0, 0, 0};

void StartSoundWithPanFromX(s32 soundId, s32 centerOffset) {
    StartSoundWithPanFromFixedX(soundId, centerOffset + 0x80000);
}

void StartSoundWithIdOffsetAndPanFromX(s32 offsetIndex, s32 soundId, s32 centerOffset) {
    soundId += gEightSoundIdOffsets[offsetIndex];
    StartSoundSeqArcAndSetupTracks(0, soundId, 4, 0, 0, ComputeSoundPanFromCenterX(centerOffset));
}

void StartSoundWithPitchAndPanFromX(s32 soundId, s32 centerOffset, s32 pitch) {
    StartSoundAndSetupTracks(soundId, 6, 0, pitch, ComputeSoundPanFromFixedX(centerOffset + 0x80000));
}

s32 ComputeSoundPanFromCenterX(s32 centerOffset) {
    return ComputeSoundPanFromFixedX(centerOffset + 0x80000);
}

void MultiSingleCameraScene::SetupBanksAndLoadObjFiles() {
    reg_GXS_DB_DISPCNT |= 0x10000;
    gScreenGap = 0;
    ClearBgScrolls();
    DisableAllVramBanks();
    gMainDispcntFlags = 16;
    gSubDispcntFlags = 16;
    reg_GX_DISPCNT = reg_GX_DISPCNT & ~0x7000000;
    reg_GX_DISPCNT = reg_GX_DISPCNT & ~0x38000000;
    GX_SetBankForBG(2);
    GX_SetBankForOBJ(16);
    GX_SetBankForTex(1);
    GX_SetBankForTexPltt(32);
    GX_SetGraphicsMode(1, 0, 1);
    reg_GX_DISPCNT = reg_GX_DISPCNT & 0xffcfffef;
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
    ResetButtonsParticlesAndTileSlots();
    SetIrqsPerFrame(1);
    G3X_SetFog(0, 0, 2, 0x1000);
    ResetVramAllocators();
    RemoveButtonsOfKind(47);
    reg_G3_LIGHT_COLOR = 0x7fff;
    reg_G3_LIGHT_COLOR = 0x40007fff;
}

void MultiSingleCameraScene::ProcessCreateResult(s32 createResult) {
    if (createResult == 2) {
        mEmitterManagers.InitEmitterManagers(0);
    }
    LiveScene::ProcessCreateResult(createResult);
}

BOOL MultiSingleCameraScene::TryPassExecuteGate() {
    if (!LiveScene::TryPassExecuteGate()) {
        return FALSE;
    }
    if (gElapsedFrames & 1) {
        mEmitterManagers.AdvanceEmitterManagers();
    }
    return TRUE;
}

s32 MultiSingleCameraScene::TryPassDrawGate() {
    if (!LiveScene::TryPassDrawGate()) {
        return 0;
    }
    DrawEmitterManagers();
    return 1;
}

void MultiSingleCameraScene::ProcessDeleteResult(s32 deleteResult) {
    if (deleteResult == 2) {
        NNS_G3dGlbLightVector(0, 0, -0xb50, -0xb50);
        NNS_G3dGlbLightColor(0, 0x7fff);
    }
    LiveScene::ProcessDeleteResult(deleteResult);
}

s32 MultiSingleCameraScene::GetScreenMode() {
    return 1;
}

void LiveScene::LoadMainBg3() {
    void *loadedFile = LoadFileToHeapAndStoreCache(FILE_CARD_D_2D_MG_BG_CARD2_NCG_BIN);
    gMainDispcntFlags = gMainDispcntFlags | 8;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & 0x43) | 0x214;
    UncompressToHalfwords(loadedFile, G2_GetBG3CharPtr());
    FreeBlockIfNotNull(loadedFile);
    loadedFile = LoadFileToHeapAndStoreCache(FILE_CARD_D_2D_MG_BG_CARD2_NCL_BIN);
    GX_LoadBGPltt(loadedFile, 0x60, 0x1a0);
    FreeBlockIfNotNull(loadedFile);
    loadedFile = LoadFileToHeapAndStoreCache(FILE_CARD_D_2D_MG_BG_CARD_NSC_BIN);
    GX_LoadBG3Scr(loadedFile, 0, 0x800);
    FreeBlockIfNotNull(loadedFile);
    reg_G2_BG3CNT = reg_G2_BG3CNT & ~0x40;
    reg_G2_BG3OFS = 0;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & ~3) | 1;
}

void LiveScene::LoadSubBg3() {
    void *loadedFile = LoadFileToHeapAndStoreCache(FILE_CARD_D_2D_MG_BG_CARD2_NCG_BIN);
    gSubDispcntFlags = gSubDispcntFlags | 8;
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & 0x43) | 0x214;
    UncompressToHalfwords(loadedFile, G2S_GetBG3CharPtr());
    FreeBlockIfNotNull(loadedFile);
    loadedFile = LoadFileToHeapAndStoreCache(FILE_CARD_D_2D_MG_BG_CARD2_NCL_BIN);
    GXS_LoadBGPltt(loadedFile, 0x60, 0x1a0);
    FreeBlockIfNotNull(loadedFile);
    loadedFile = LoadFileToHeapAndStoreCache(FILE_CARD_D_2D_MG_BG_CARD2_NSC_BIN);
    GXS_LoadBG3Scr(loadedFile, 0, 0x800);
    FreeBlockIfNotNull(loadedFile);
    reg_G2S_DB_BG3CNT = reg_G2S_DB_BG3CNT & ~0x40;
    reg_G2S_DB_BG3OFS = 0;
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & ~3) | 1;
}
