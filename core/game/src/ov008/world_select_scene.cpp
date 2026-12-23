#include "ov008/world_select_scene.h"
#include "main/save_blocks.h"
#include "ov008/save_slot_scene.h"
#include "ov000/reactive_object.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_3/transition_view_and_toon_state.h"
#include "main/display_and_geometry_init.h"
#include "types.h"
#include "main/file_slot_loading.h"
#include "main/screen_transition.h"
#include "main/wireless_connection_stages.h"
#include "main/sound_requests.h"
#include "ov008/common.h"
#include "ov008/world_select_camera.h"
#include "registers.h"
#include "fixed_point_graphics_setup.h"
#include "background_pointer_getters.h"
#include "texture_vram_key_and_range_save.h"
#include "vram_bank_display_setup.h"
#include "vram_bank_display_setup_4.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "main/input_repeat.h"
#include "ov000/camera_process.h"
#include "timing.h"

Process *CreateWorldSelectScene(void) {
    return new WorldSelectScene();
}

ProcessKind gWorldSelectSceneRecord = {CreateWorldSelectScene, 8, 0x10};

s32 WorldSelectScene::TryInitOnCreate() {
    u8 fillByte;
    u32 creationParam = mCreationParam;
    gWorldMapCreationValue = creationParam;
    gSaveCache.mCourseIndex = 0;
    ShutDownConnection();
    gCurrentSlot = 0;
    gCourseSetupFlags = gCourseSetupFlags & 0x7fffffff;
    ResetRevealPathAndFlagWord();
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
    GX_SetBankForTex(3);
    GX_SetBankForBG(8);
    GX_SetBankForTexPltt(0x10);
    GX_SetBankForOBJ(0x20);
    GX_SetBankForBGExtPltt(0x40);
    GX_SetBankForSubBG(4);
    GX_SetBankForSubOBJ(0x100);
    GX_SetBankForSubBGExtPltt(0x80);
    gFrameHook = NULL;
    GX_SetGraphicsMode(1, 5, 1);
    reg_GX_POWCNT = reg_GX_POWCNT & ~0x8000;
    reg_GX_DISPCNT = (reg_GX_DISPCNT & 0xffcfffef) | 0x200010;
    NNS_GfdInitFrmTexVramManager(2, 1);
    NNS_GfdInitFrmPlttVramManager(0x10000, 1);
    reg_GX_DISPCNT = (reg_GX_DISPCNT & 0xffbfff9f) | 0x20;
    gDispcntLayerBits = 0x11;
    reg_G2_BG0CNT = (reg_G2_BG0CNT & ~3) | 1;
    reg_G2_BG1CNT = (reg_G2_BG1CNT & ~3) | 2;
    reg_G2_BG2CNT = (reg_G2_BG2CNT & ~3) | 3;
    reg_G2_BG3CNT = reg_G2_BG3CNT & ~3;
    reg_GX_DISPCNT = (reg_GX_DISPCNT & ~0x38000000) | 0x8000000;
    reg_GX_DISPCNT = reg_GX_DISPCNT & ~0x7000000;
    reg_G2_BG1CNT = (reg_G2_BG1CNT & 0x43) | 0xf080;
    reg_G2_BG2CNT = (reg_G2_BG2CNT & 0x43) | 0xac00;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & 0x43) | 0xb400;
    reg_G2_BG0CNT = reg_G2_BG0CNT & ~0x40;
    reg_G2_BG1CNT = reg_G2_BG1CNT & ~0x40;
    reg_G2_BG2CNT = reg_G2_BG2CNT & ~0x40;
    reg_G2_BG3CNT = reg_G2_BG3CNT & ~0x40;
    reg_G2_BG1OFS = 0;
    reg_G2_BG2OFS = 0;
    reg_G2_BG3OFS = 0;
    MIi_CpuClearFast(0, G2_GetBG1ScrPtr(), 0x800);
    GXS_SetGraphicsMode(0);
    reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & ~0x1f00) | 0x100;
    reg_G2S_DB_BG0CNT = reg_G2S_DB_BG0CNT & ~3;
    reg_G2S_DB_BG1CNT = (reg_G2S_DB_BG1CNT & ~3) | 1;
    reg_G2S_DB_BG2CNT = (reg_G2S_DB_BG2CNT & ~3) | 2;
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & ~3) | 3;
    reg_G2S_DB_BG0CNT = (reg_G2S_DB_BG0CNT & 0x43) | 0x2004;
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & 0x43) | 0x108;
    reg_G2S_DB_BG0CNT = reg_G2S_DB_BG0CNT & ~0x40;
    reg_G2S_DB_BG1CNT = reg_G2S_DB_BG1CNT & ~0x40;
    reg_G2S_DB_BG2CNT = reg_G2S_DB_BG2CNT & ~0x40;
    reg_G2S_DB_BG3CNT = reg_G2S_DB_BG3CNT & ~0x40;
    reg_GXS_DB_DISPCNT = reg_GXS_DB_DISPCNT & 0xffcfffef;
    reg_G2S_DB_BG0OFS = 0;
    reg_G2S_DB_BG3OFS = 0;
    MIi_CpuClearFast(0, G2S_GetBG0ScrPtr(), 0x800);
    gIsAlternateFileSlotsActive = 0;
    AcquireWorldSelectRingFiles();
    LoadMainObjPalette(0xc0080787, 0, 0);
    u8 *objVramPtr = (u8 *) HW_OBJ_VRAM;
    fillByte = 0xff;
    for (s32 i = 0; i < 0x80; i++) {
        MI_CpuCopy8(&fillByte, objVramPtr, 1);
        objVramPtr++;
    }
    gFadeInBlendPlane1 = 0x10;
    gFadeInBlendPlane2 = 0x37;
    gFadeInBlendEv1 = 0x10;
    gFadeInBlendEv2 = 0x10;
    s32 k;
    u8 *subBgCharPtr = SUB_BG0_CHAR_U8();
    k = 0;
    fillByte = 0;
    for (; k < 0x20; k++) {
        MI_CpuCopy8(&fillByte, subBgCharPtr, 1);
        subBgCharPtr++;
    }
    gCameraObject = (CameraPose *) CreateChildOrNullIfEndRequested(PROCESS_KIND_WORLD_SELECT_CAMERA, this, 0, 0);
    CreateWithStartValues(PROCESS_KIND_WORLD_SELECT_RING, creationParam, NULL, NULL, NULL, NULL);
    ResetHeapAndLoadSeqAndGroupZero(-1);
    return 1;
}

s32 WorldSelectScene::Release() {
    ReleaseAllSlotFilesInBothSets();
    StopSeqAndAllSeqArcSlots();
    return 1;
}

void WorldSelectScene::NotifyEndRequested() {}

s32 WorldSelectScene::DrawObject() {
    return 1;
}

s32 WorldSelectScene::AdvanceOnExecute() {
    if ((u16) (gParticipantInputBits[gOwnParticipantInputIndex].mDownBits & DOWN_AND_PRESSED_BITS_SELECT_AND_START) !=
        DOWN_AND_PRESSED_BITS_SELECT_AND_START) {
        return 1;
    }
    StopSeqAndClearRequest(FRAMES_PER_SECOND / 2);
    RequestObjectAndFadeOut(PROCESS_KIND_ENTRY_MENU_PROCESS, 0);
    return 1;
}

