#include "ov006/sound_start_scene.h"
#include "main/file_slot.h"
#include "autoload_2/process_create_delete.h"
#include "main/display_and_geometry_init.h"
#include "main/save_blocks.h"
#include "types.h"
#include "main/screen_transition.h"
#include "main/sound_requests.h"
#include "registers.h"
#include "background_pointer_getters.h"
#include "vram_bank_display_setup.h"
#include "vram_bank_display_setup_4.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "main/input_repeat.h"
#include "timing.h"

Process *CreateSoundStartScene(void) {
    return new SoundStartScene();
}

ProcessKind gSoundStartSceneRecord = {CreateSoundStartScene, 0x10, 0x17};

s32 SoundStartScene::TryInitOnCreate() {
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
    mFirstIndex = 0;
    mSecondIndex = 0;
    ResetHeapAndLoadGroupOne();
    return 1;
}

s32 SoundStartScene::Release() {
    StopSeqAndAllSeqArcSlots();
    return 1;
}

void SoundStartScene::NotifyEndRequested() {}

s32 SoundStartScene::DrawObject() {
    return 1;
}

s32 SoundStartScene::AdvanceOnExecute() {
    if (gScreenTransitionHolder.mScreenTransition.IsAnySlotNotFadingIn() == 0) {
        return 1;
    }
    if ((u16) (gParticipantInputBits[gOwnParticipantInputIndex].mDownBits & DOWN_AND_PRESSED_BITS_SELECT_AND_START) ==
        DOWN_AND_PRESSED_BITS_SELECT_AND_START) {
        StopSeqAndClearRequest(FRAMES_PER_SECOND / 2);
        RequestObjectAndFadeOut(2, 0);
    }
    MoveIndexByDownUpRepeat(&mSelectedIndex, 2);
    switch (mSelectedIndex) {
        case 0: {
            MoveIndexByRightLeftRepeat(&mFirstIndex, 0x70);
            u16 pressedBits = gParticipantInputBits[gOwnParticipantInputIndex].mPressedBits;
            if ((pressedBits & 2) != 0) {
                StopSeqAndAllSeqArcSlots();
            } else if ((pressedBits & 1) != 0) {
                StartSeqUnlessCurrent(mFirstIndex, 0);
            }
            break;
        }
        case 1: {
            MoveIndexByRightLeftRepeat(&mSecondIndex, 0x1c3);
            u16 pressedBits = gParticipantInputBits[gOwnParticipantInputIndex].mPressedBits;
            if ((pressedBits & 2) != 0) {
                StopSeqAndAllSeqArcSlots();
            } else if ((pressedBits & 1) != 0) {
                StartSoundId(mSecondIndex, NULL);
            } else if ((pressedBits & 0x400) != 0) {
                StartSoundIdStacked(mSecondIndex, NULL);
            }
            break;
        }
    }
    return 1;
}
