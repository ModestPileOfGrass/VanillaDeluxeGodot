#include "ov004/game_over_scene.h"
#include "autoload_2/process_kinds.h"
#include "autoload_2/process_create_delete.h"
#include "main/display_and_geometry_init.h"
#include "types.h"
#include "main/file_slot_loading.h"
#include "main/screen_transition.h"
#include "main/view_bounds_checks.h"
#include "main/sound_requests.h"
#include "ov000/reactive_object.h"
#include "ov004/game_over_screen.h"
#include "main/second_startup_screen.h"
#include "main/slot_players.h"
#include "main/file_slot.h"
#include "main/text_reader_and_canvas.h"
#include "main/screen_transition_shape_model.h"
#include "main/sub_oam_entries.h"
#include "registers.h"
#include "texture_vram_key_and_range_save.h"
#include "vram_bank_display_setup.h"
#include "vram_bank_display_setup_4.h"

Process *CreateGameOverScene(void) {
    return new GameOverScene();
}

ProcessKind gGameOverSceneRecord = {CreateGameOverScene, 0x0e, 0x15};

GameOverScene::GameOverScene() {}

GameOverScene::~GameOverScene() {}

s32 GameOverScene::TryInitOnCreate() {
    reg_GX_POWCNT = (reg_GX_POWCNT & 0xfffffdf1) | 0x20e;
    GX_ResetBankForBG();
    GX_ResetBankForOBJ();
    GX_ResetBankForBGExtPltt();
    GX_ResetBankForOBJExtPltt();
    GX_ResetBankForTex();
    GX_ResetBankForTexPltt();
    GX_ResetBankForClearImage();
    GX_ResetBankForSubBG();
    GX_ResetBankForSubOBJ();
    GX_ResetBankForSubBGExtPltt();
    GX_ResetBankForSubOBJExtPltt();
    GX_SetBankForTex(6);
    GX_SetBankForBG(8);
    GX_SetBankForTexPltt(0x10);
    GX_SetBankForOBJ(1);
    GX_SetBankForBGExtPltt(0x40);
    GX_SetBankForOBJExtPltt(0x20);
    reg_G2_BG0CNT = reg_G2_BG0CNT & ~0x40;
    reg_G2_BG1CNT = reg_G2_BG1CNT & ~0x40;
    reg_G2_BG2CNT = reg_G2_BG2CNT & ~0x40;
    reg_G2_BG3CNT = reg_G2_BG3CNT & ~0x40;
    reg_GX_DISPCNT = (reg_GX_DISPCNT & 0xffcfffef) | 0x200010;
    reg_GX_DISPCNT = (reg_GX_DISPCNT & 0xffbfff9f) | 0x20;
    NNS_GfdInitFrmTexVramManager(2, 1);
    NNS_GfdInitFrmPlttVramManager(0x10000, 1);
    GX_SetGraphicsMode(1, 5, 1);
    reg_GX_POWCNT = reg_GX_POWCNT | 0x8000;
    reg_GX_DISPCNT = (reg_GX_DISPCNT & ~0x1f00) | 0x1000;
    gDispcntLayerBits = 16;
    reg_G2_BG0CNT = reg_G2_BG0CNT & ~3;
    reg_G2_BG1CNT = (reg_G2_BG1CNT & ~3) | 3;
    reg_G2_BG2CNT = (reg_G2_BG2CNT & ~3) | 1;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & ~3) | 2;
    gIsAlternateFileSlotsActive = 0;
    ClearFileTableLoadedFlags();
    LoadFileTableToObjVramOnce(0);
    LoadFileTableToObjVramOnce(6);
    LoadMainObjPalette(0x75c, 0, 1);
    ResetHeapAndLoadSeqAndGroupZero(20);
    CreateWithStartValues(PROCESS_KIND_GAME_OVER_SCREEN, 0, NULL, NULL, NULL, NULL);
    gScreenTransitionHolder.mScreenTransition.DisableSubScreenBothSlots();
    return 1;
}

s32 GameOverScene::Release() {
    ReleaseAllSlotFilesInBothSets();
    StopSeqAndAllSeqArcSlots();
    gScreenTransitionHolder.mScreenTransition.EnableSubScreenBothSlots();
    return 1;
}

void GameOverScene::NotifyEndRequested() {}

s32 GameOverScene::DrawObject() {
    return 1;
}

s32 GameOverScene::AdvanceOnExecute() {
    return 1;
}
