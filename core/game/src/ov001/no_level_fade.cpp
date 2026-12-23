#include "ov001/no_level_fade.h"
#include "ov001/startup_screen.h"
#include "ov001/main_bg0_char_data.h"
#include "ov001/main_bg_palette.h"
#include "ov001/main_bg0_scr_data.h"
#include "ov001/sub_bg2_char_data.h"
#include "ov001/sub_bg_palette.h"
#include "ov001/sub_bg2_scr_data.h"
#include "types.h"
#include "main/system_init_and_sleep.h"
#include "autoload_2/process_create_delete.h"
#include "ov001/common.h"

NoLevelFade::NoLevelFade() {
    StartFadeIn(0, 0);
}

void NoLevelFade::NopUpdateFade() {}

s32 NoLevelFade::StartFadeIn(s32 stepDivisor, s32 unusedArgument) {
    mState = NO_LEVEL_FADE_STATE_CLEAR;
    return 1;
}

s32 NoLevelFade::StartFadeOut() {
    mState = NO_LEVEL_FADE_STATE_FADED;
    return 1;
}

BOOL NoLevelFade::IsFadeClear() {
    if (mState == NO_LEVEL_FADE_STATE_CLEAR) {
        return TRUE;
    }
    return FALSE;
}

BOOL NoLevelFade::IsFaded() {
    if (mState == NO_LEVEL_FADE_STATE_FADED) {
        return TRUE;
    }
    return FALSE;
}

s32 NoLevelFade::IsNotFadeClear() {
    if (mState != NO_LEVEL_FADE_STATE_CLEAR) {
        return 1;
    }
    return 0;
}

void NoLevelFade::NopSetFaded() {}

void NoLevelFade::NopSetFadeClear() {}

u8 gSecondStartupThreadDone;

ProcessKind gSecondStartupScreenRecord = {CreateSecondStartupScreen, 0x146, 0x146};

Process *CreateSecondStartupScreen(void) {
    return new SecondStartupScreen();
}

// The methods of SecondStartupScreen are compiled here too: this file holds its vtable and destructors.
#include "main/second_startup_screen_body.h"
#pragma dont_inline off
