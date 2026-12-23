#include "ov007/slot_action_mask_scene.h"
#include "main/file_slot.h"
#include "autoload_2/process_create_delete.h"
#include "main/slot_input.h"
#include "main/display_and_geometry_init.h"
#include "main/save_blocks.h"
#include "types.h"
#include "main/screen_transition.h"
#include "registers.h"
#include "background_pointer_getters.h"
#include "vram_bank_display_setup.h"
#include "vram_bank_display_setup_4.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "main/input_repeat.h"

Process *CreateSlotActionMaskScene(void) {
    return new SlotActionMaskScene();
}

ProcessKind gSlotActionMaskSceneRecord = {CreateSlotActionMaskScene, 0x11, 0x18};
u16 gChoiceValues[6] = {1, 2, 0x400, 0x800, 0x200, 0x100};
s32 gChoiceTargetIndices[6] = {0, 1, 10, 11, 9, 8};

s32 SlotActionMaskScene::TryInitOnCreate() {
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
    GX_SetBankForTexPltt(0x10);
    GX_SetBankForBG(4);
    GX_SetBankForOBJ(0x60);
    GX_SetBankForLCDC(8);
    GX_SetGraphicsMode(1, 0, 1);
    gDispcntLayerBits = 18;
    reg_GX_DISPCNT = reg_GX_DISPCNT & ~0x7000000;
    reg_GX_DISPCNT = (reg_GX_DISPCNT & ~0x38000000) | 0x8000000;
    reg_G2_BG1CNT = reg_G2_BG1CNT & ~3;
    reg_G2_BG1CNT = (reg_G2_BG1CNT & 0x43) | 0x2810;
    reg_G2_BG1CNT = reg_G2_BG1CNT & ~0x40;
    reg_G2_BG1OFS = 0;
    MIi_CpuClearFast(0, G2_GetBG1ScrPtr(), 0x800);
    mSelectedIndex = 0;
    for (s32 i = 0; i < 6; i++) {
        s32 j;
        u16 actionMask = gSlotActionMasks[0].mMasksByIndex[gChoiceTargetIndices[i]];
        for (j = 0; j < 6; j++) {
            if (actionMask == gChoiceValues[j]) {
                break;
            }
        }
        if (j == 6) {
            j = 0;
        }
        mChoiceIndices[i] = j;
    }
    return 1;
}

s32 SlotActionMaskScene::Release() {
    return 1;
}

void SlotActionMaskScene::NotifyEndRequested() {}

s32 SlotActionMaskScene::DrawObject() {
    return 1;
}

s32 SlotActionMaskScene::AdvanceOnExecute() {
    if (gScreenTransitionHolder.mScreenTransition.IsAnySlotNotFadingIn() == 0) {
        return 1;
    }
    if ((u16) (gParticipantInputBits[gOwnParticipantInputIndex].mDownBits & DOWN_AND_PRESSED_BITS_SELECT_AND_START) ==
        DOWN_AND_PRESSED_BITS_SELECT_AND_START) {
        for (s32 i = 0; i < 6; i++) {
            gSlotActionMasks[0].mMasksByIndex[gChoiceTargetIndices[i]] = gChoiceValues[mChoiceIndices[i]];
        }
        RequestObjectAndFadeOut(2, 0);
    }
    MoveIndexByDownUpRepeat(&mSelectedIndex, 6);
    MoveIndexByRightLeftRepeat(&mChoiceIndices[mSelectedIndex], 6);
    s32 k;
    u16 pressedBits = gParticipantInputBits[gOwnParticipantInputIndex].mPressedBits;
    if ((pressedBits & 0xf03) != 0) {
        for (k = 0; k < 6; k++) {
            if (pressedBits == gChoiceValues[k]) {
                break;
            }
        }
        if (k < 6) {
            mChoiceIndices[mSelectedIndex] = k;
        }
    }
    return 1;
}
