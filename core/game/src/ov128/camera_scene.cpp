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

void CameraScene::SetupBanksAndLoadObjFiles() {
    reg_GXS_DB_DISPCNT |= 0x10000;
    gScreenGap = 0;
    ClearBgScrolls();
    DisableAllVramBanks();
    gMainDispcntFlags = 16;
    gSubDispcntFlags = 16;
    reg_GX_DISPCNT &= ~0x7000000;
    reg_GX_DISPCNT &= ~0x38000000;
    GX_SetBankForBG(2);
    GX_SetBankForOBJ(16);
    GX_SetBankForTex(1);
    GX_SetBankForTexPltt(32);
    GX_SetGraphicsMode(1, 0, 1);
    reg_GX_DISPCNT &= 0xffcfffef;
    GX_SetBankForSubBG(4);
    GX_SetBankForSubOBJ(8);
    void *loadedFile = LoadFileToHeapAndStoreCache(FILE_MG_COMMON_US_D_2D_MG_COMMON_NCG_BIN);
    u16 *mainObjVram = OBJ_VRAM_U16;
    u16 *subObjVram = SUB_OBJ_VRAM_U16;
    UncompressToHalfwords(loadedFile, mainObjVram + 0x2000);
    UncompressToHalfwords(loadedFile, subObjVram + 0x2000);
    FreeBlockIfNotNull(loadedFile);
    loadedFile = LoadFileToHeapAndStoreCache(FILE_MG_COMMON_D_2D_MG_COMMON_NCL_BIN);
    FlushCacheRangeOrAll(loadedFile, 256);
    GX_LoadOBJPltt(loadedFile, 256, 256);
    GXS_LoadOBJPltt(loadedFile, 256, 256);
    FreeBlockIfNotNull(loadedFile);
    ResetButtonsParticlesAndTileSlots();
    SetIrqsPerFrame(1);
    G3X_SetFog(0, 0, 2, 4096);
    ResetVramAllocators();
    RemoveButtonsOfKind(47);
    reg_G3_LIGHT_COLOR = 0x7fff;
    reg_G3_LIGHT_COLOR = 0x40007fff;
}

void CameraScene::ProcessCreateResult(s32 createResult) {
    if (createResult == 2) {
        mEmitterManagers.InitEmitterManagers(0);
    }
    ValueTableScene::ProcessCreateResult(createResult);
}

BOOL CameraScene::TryPassExecuteGate() {
    if (ValueTableScene::TryPassExecuteGate() == 0) {
        return FALSE;
    }
    if ((gElapsedFrames & 1) != 0) {
        mEmitterManagers.AdvanceEmitterManagers();
    }
    return TRUE;
}

s32 CameraScene::TryPassDrawGate() {
    if (ValueTableScene::TryPassDrawGate() == 0) {
        return 0;
    }
    DrawEmitterManagers();
    return 1;
}

void CameraScene::ProcessDeleteResult(s32 deleteResult) {
    if (deleteResult == 2) {
        NNS_G3dGlbLightVector(0, 0, -2896, -2896);
        NNS_G3dGlbLightColor(0, 0x7fff);
    }
    ValueTableScene::ProcessDeleteResult(deleteResult);
}

s32 CameraScene::GetScreenMode() {
    return 1;
}

void CameraScene::LoadSubBg3() {
    void *loadedFile = LoadFileToHeapAndStoreCache(FILE_CARD_D_2D_MG_BG_CARD2_NCG_BIN);
    gSubDispcntFlags |= 8;
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & 0x43) | 0x214;
    UncompressToHalfwords(loadedFile, G2S_GetBG3CharPtr());
    FreeBlockIfNotNull(loadedFile);
    loadedFile = LoadFileToHeapAndStoreCache(FILE_CARD_D_2D_MG_BG_CARD2_NCL_BIN);
    GXS_LoadBGPltt(loadedFile, 96, 416);
    FreeBlockIfNotNull(loadedFile);
    loadedFile = LoadFileToHeapAndStoreCache(FILE_CARD_D_2D_MG_BG_CARD2_NSC_BIN);
    GXS_LoadBG3Scr(loadedFile, 0, 2048);
    FreeBlockIfNotNull(loadedFile);
    reg_G2S_DB_BG3CNT &= ~0x40;
    reg_G2S_DB_BG3OFS = 0;
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & ~3) | 1;
}
