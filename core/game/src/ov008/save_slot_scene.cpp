#include "ov008/save_slot_scene.h"
#include "main/save_blocks.h"
#include "autoload_2/process_create_delete.h"
#include "main/display_and_geometry_init.h"
#include "types.h"
#include "main/screen_transition.h"
#include "main/wireless_connection_stages.h"
#include "main/sound_requests.h"
#include "ov008/common.h"
#include "ov008/world_select_camera.h"
#include "registers.h"
#include "background_pointer_getters.h"
#include "vram_load_2d_graphics.h"
#include "vram_bank_display_setup.h"
#include "vram_bank_display_setup_4.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "main/input_repeat.h"

u32 gSaveSlotSceneBgPaletteSource;

Process *CreateSaveSlotScene(void) {
    return new SaveSlotScene();
}

ProcessKind gSaveSlotSceneRecord = {CreateSaveSlotScene, 7, 0xf};

s32 SaveSlotScene::TryInitOnCreate() {
    ShutDownConnection();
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
    GX_SetBankForTexPltt(0x10);
    GX_SetBankForBG(8);
    GX_SetBankForOBJ(1);
    GX_SetBankForBGExtPltt(0x40);
    GX_SetBankForOBJExtPltt(0x20);
    GX_SetGraphicsMode(1, 0, 1);
    gDispcntLayerBits = 0x12;
    reg_GX_POWCNT = reg_GX_POWCNT | 0x8000;
    reg_GX_DISPCNT = reg_GX_DISPCNT & 0xffcfffef;
    reg_GX_DISPCNT = reg_GX_DISPCNT & ~0x7000000;
    reg_GX_DISPCNT = (reg_GX_DISPCNT & ~0x38000000) | 0x8000000;
    reg_G2_BG1CNT = reg_G2_BG1CNT & ~3;
    reg_G2_BG1CNT = (reg_G2_BG1CNT & 0x43) | 0x2810;
    reg_G2_BG1CNT = reg_G2_BG1CNT & ~0x40;
    reg_G2_BG1OFS = 0;
    MIi_CpuClearFast(0, G2_GetBG1ScrPtr(), 0x800);
    reg_GXS_DB_DISPCNT = reg_GXS_DB_DISPCNT & ~0x1f00;
    GXS_LoadBGPltt(&gSaveSlotSceneBgPaletteSource, 0, 2);
    G2x_SetBlendBrightness_(&reg_G2S_DB_BLDCNT, 0x3f, -16);
    mUnk_64 = 0;
    mSelectedIndex = 0;
    ResetHeapAndLoadSeqAndGroupZero(-1);
    return 1;
}

s32 SaveSlotScene::Release() {
    return 1;
}

void SaveSlotScene::NotifyEndRequested() {}

s32 SaveSlotScene::DrawObject() {
    return 1;
}

s32 SaveSlotScene::AdvanceOnExecute() {
    if (gScreenTransitionHolder.mScreenTransition.IsAnySlotNotFadingIn() == 0) {
        return 1;
    }
    if ((u16) (gParticipantInputBits[gOwnParticipantInputIndex].mDownBits & DOWN_AND_PRESSED_BITS_SELECT_AND_START) ==
        DOWN_AND_PRESSED_BITS_SELECT_AND_START) {
        RequestObjectAndFadeOut(2, 0);
    } else if ((gParticipantInputBits[gOwnParticipantInputIndex].mPressedBits & 1) != 0) {
        if (mSelectedIndex < 3) {
            TryReadSlotSaveBlockIntoCounters(mSelectedIndex, 0, &gSaveCache);
            RequestObjectAndFadeOut(GetObjectId9(mSelectedIndex), gSaveCache.mWorldIndex);
        } else {
            for (s32 i = 0; i < 3; i++) {
                TryResetAndWriteSlotSaveBlock(i, &gSaveCache);
                TryResetAndWriteSlotSaveBlock(i + 3, &gSaveCache);
            }
        }
    } else {
        u16 k = gRepeatBits[0];
        if ((k & 0x80) != 0) {
            mSelectedIndex = mSelectedIndex + 1;
            if (mSelectedIndex > 3) {
                mSelectedIndex = 0;
            }
        } else if ((k & 0x40) != 0) {
            mSelectedIndex = mSelectedIndex - 1;
            if (mSelectedIndex < 0) {
                mSelectedIndex = 3;
            }
        }
    }
    return 1;
}

