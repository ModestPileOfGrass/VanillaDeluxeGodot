#include "ov129/live_scene.h"
#include "ov129/common.h"
#include "autoload_2/sine_table.h"
#include "ov129/multi_scene_state_machine.h"
#include "types.h"
#include "main/kind_overlays.h"
#include "main/main_oam_entries.h"
#include "main/connection_callback_queue.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "main/remembered_game_state.h"
#include "main/file_loading.h"
#include "main/common.h"
#include "registers.h"
#include "fixed_point_graphics_setup.h"
#include "vram_load_2d_graphics.h"
#include "vram_bank_display_setup.h"
#include "vram_bank_display_setup_4.h"
#include "uncompress_to_halfwords.h"

MultiCameraScene::MultiCameraScene() {}

MultiCameraScene::~MultiCameraScene() {}

void MultiCameraScene::SetupBanksAndLoadObjFiles() {
    reg_GXS_DB_DISPCNT |= 0x10000;
    gMainDispcntFlags = 16;
    gSubDispcntFlags = 16;
    ClearBgScrolls();
    DisableAllVramBanks();
    gIsMainOamOnly = 1;
    DisableEachVramBankWrapper();
    GX_SetBankForTex(1);
    GX_SetBankForTexPltt(64);
    reg_GX_DISPCNT = reg_GX_DISPCNT & ~0x7000000;
    reg_GX_DISPCNT = reg_GX_DISPCNT & ~0x38000000;
    GX_SetBankForBGExtPltt(0);
    GX_SetBankForOBJ(16);
    GX_SetBankForBG(2);
    gObjCharsFile = LoadFileToHeapAndStoreCache(FILE_MGVS_COMMON_US_D_2D_MGVS_COMMON_NCG_BIN);
    u8 *objVram = OBJ_VRAM_U8;
    objVram += 0x4000;
    UncompressToHalfwords(gObjCharsFile, objVram);
    gObjPlttFile = LoadFileToHeapAndStoreCache(FILE_MGVS_COMMON_D_2D_MGVS_COMMON_NCL_BIN);
    GX_LoadOBJPltt(gObjPlttFile, 0x100, 0x100);
    GXS_LoadOBJPltt(gObjPlttFile, 0x100, 0x100);
    ResetVramAllocators();
    ResetButtonsParticlesAndTileSlots();
    InitSubOamGrid();
    SetIrqsPerFrame(1);
    GX_SetGraphicsMode(1, 0, 1);
    GXS_SetGraphicsMode(5);
    reg_GX_DISPCNT = reg_GX_DISPCNT & 0xffcfffef;
    Camera *firstCamera;
    u8 localPlayerForFirst = gOwnParticipantIndex;
    if (localPlayerForFirst == 255) {
        firstCamera = gFirstCamera;
    } else {
        MultiCameraScene *scene = (MultiCameraScene *) gLiveScene;
        firstCamera = &scene->mCameras[localPlayerForFirst * 2];
    }
    gFirstCamera = firstCamera;
    Camera *secondCamera;
    u8 localPlayerForSecond = gOwnParticipantIndex;
    if (localPlayerForSecond == 255) {
        secondCamera = gSecondCamera;
    } else {
        MultiCameraScene *scene = (MultiCameraScene *) gLiveScene;
        secondCamera = &scene->mCameras[localPlayerForSecond * 2 + 1];
    }
    gSecondCamera = secondCamera;
    gCurrentCamera = firstCamera;
}

void MultiCameraScene::ClearMainOamOnly() {
    gIsMainOamOnly = 0;
}

BOOL MultiCameraScene::TryPassCreateGate() {
    if (!LiveScene::TryPassCreateGate()) {
        return FALSE;
    }
    mUnk_efc = 0;
    return TRUE;
}

void MultiCameraScene::ProcessCreateResult(s32 result) {
    if (result == 2) {
        mEmitterManagers.InitEmitterManagers(0);
    }
    mIsSubDispBitCleared = 0;
    LiveScene::ProcessCreateResult(result);
}

BOOL MultiCameraScene::TryPassExecuteGate() {
    if (!LiveScene::TryPassExecuteGate()) {
        return FALSE;
    }
    if (gElapsedFrames & 1) {
        mEmitterManagers.AdvanceEmitterManagers();
    }
    return TRUE;
}

s32 MultiCameraScene::TryPassDrawGate() {
    if (!LiveScene::TryPassDrawGate()) {
        return 0;
    }
    DrawEmitterManagers();
    return 1;
}

void MultiCameraScene::ProcessDrawResult(s32 result) {
    s32 scanline = reg_GX_VCOUNT;
    if (scanline > 185 && scanline <= 192) {
        do {
            scanline = reg_GX_VCOUNT;
        } while (scanline < 192);
    }
    EndFadeProcess::ProcessDrawResult(result);
}

void MultiCameraScene::ProcessDeleteResult(s32 result) {
    if (result == 2) {
        reg_G3_LIGHT_VECTOR = 0x296a5800;
        reg_G3_LIGHT_COLOR = 0x7fff;
        reg_G3_LIGHT_VECTOR = 0x696a5800;
        reg_G3_LIGHT_COLOR = 0x40007fff;
        ClearMainOamOnly();
        FreeBlockIfNotNull(gObjCharsFile);
        FreeBlockIfNotNull(gObjPlttFile);
    }
    gIsSubBgCaptureSetUp = 0;
    LiveScene::ProcessDeleteResult(result);
}

BOOL MultiCameraScene::TryContinueVBlankWrite() {
    if (!LiveScene::TryContinueVBlankWrite()) {
        return FALSE;
    }
    if (GetOpenCount() == 0) {
        if (gIsBufferSwappedThisVBlank == 0) {
            return FALSE;
        }
        if (gCurrentCameraIndex == 0) {
            gCurrentCameraIndex = 1;
            gCurrentCamera = gSecondCamera;
        } else {
            gCurrentCameraIndex = 0;
            gCurrentCamera = gFirstCamera;
        }
        gCurrentCamera->RefreshMatrices();
        if (gCurrentCameraIndex == 1) {
            SetupCaptureForSubObjBanks();
        } else {
            SetupCaptureForSubBgBanks();
            if (mIsSubDispBitCleared == 0) {
                mIsSubDispBitCleared = 1;
                gSubDispcntFlags = gSubDispcntFlags & ~4;
            }
            if (gIsSubBgCaptureSetUp == 0) {
                reg_GXS_DB_DISPCNT = reg_GXS_DB_DISPCNT & ~0xe000;
                gIsSubBgCaptureSetUp = 1;
            }
        }
    }
    return TRUE;
}

s32 MultiCameraScene::UpdateOnVBlank() {
    return LiveScene::UpdateOnVBlank() != 0;
}

s32 MultiCameraScene::GetScreenMode() {
    return 2;
}
