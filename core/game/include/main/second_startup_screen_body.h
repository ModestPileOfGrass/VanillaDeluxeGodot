// The methods of SecondStartupScreen. Two files compile this text: the main file that keeps the functions, and the
// overlay 1 file that holds the class vtable and destructors.
#include "registers.h"
#include "ov001/common.h"
#include "ov001/startup_screen.h"
#include "types.h"
#include "main/system_init_and_sleep.h"
#include "vram_bank_display_setup.h"

#pragma dont_inline on

// PORT: inline, so that the linker accepts the copies of both files.

#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "main/remembered_game_state.h"
#include "vram_load_2d_graphics.h"

__attribute__((used)) inline s32 SecondStartupScreen::TryInitOnCreate() {
    u16 paletteEntry;

    paletteEntry = 0;
    GX_LoadBGPltt(&paletteEntry, 0, 2);
    GXS_LoadBGPltt(&paletteEntry, 0, 2);
    gMainDispcntFlags = 0;
    gSubDispcntFlags = 0;
    reg_GX_DISPCNT &= ~0x1f00;
    reg_GXS_DB_DISPCNT &= ~0x1f00;
    mTimer = 0;
    mState = 0;
    mUnk_66 = 0;
    SetIrqsPerFrame(1);
    gObjectFade.mIsPositiveBrightness = 0;
    SetActiveObjectFade(&mFade);
    gSecondStartupThreadDone = StartThreadOrRunDirectly((void (*)(u32)) LoadOverlayAndSetHandlers, 0, 15, NULL, 0x1000);
    return TRUE;
}

__attribute__((used)) inline s32 SecondStartupScreen::AdvanceOnExecute() {
    if (gSecondStartupThreadDone == 0) {
        gSecondStartupThreadDone = TryFreeThreadStackIfTerminated();
        if (gSecondStartupThreadDone == 0) {
            return 1;
        }
        InitTextRendering();
    }
    if (mFade.IsFadeClear() != 0) {
        switch (mState) {
            case 0:
                switch (ReadValueTableBlock(&gSaveCache.mValueTableBlock)) {
                    case 0:
                        break;
                    case BACKUP_READ_RESULT_RESET_AND_WRITE:
                        TryResetAndWriteMarkedValueTable();
                        break;
                }
                break;
            case SECOND_STARTUP_SCREEN_STATE_READ_DONE:
                break;
        }
        mState = SECOND_STARTUP_SCREEN_STATE_READ_DONE;
        if (DecrementHalfwordUnlessZero(&mTimer) == 0) {
            RequestObjectIfChangedWithValue(0x148, 0, 0);
        }
    }
    return 1;
}

__attribute__((used)) inline void SecondStartupScreen::ProcessDeleteResult(s32 deleteResult) {
    if (deleteResult == 2) {
        gEndFadeRequestBlocked = 0;
    }
    reg_GX_POWCNT = (reg_GX_POWCNT & ~0x20e) | 0x20e;
    GX_DispOn();
    reg_GXS_DB_DISPCNT |= 0x10000;
    EndFadeProcess::ProcessDeleteResult(deleteResult);
}
