#include "main/brightness_fade.h"
#include "main/end_fade_process.h"
#include "types.h"
#include "main/kind_overlays.h"
#include "main/main_oam_entries.h"
#include "main/system_init_and_sleep.h"
#include "main/file_loading.h"
#include "main/g3x_init.h"
#include "main/screen_oam.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "fixed_vector_math_3.h"
#include "geometry_flush_and_node_opcodes.h"
#include "fixed_point_graphics_setup.h"
#include "background_pointer_getters.h"
#include "vram_load_2d_graphics.h"
#include "autoload_2/approach_target_values.h"
#include "geometry_render_state_2.h"
#include "registers.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "main/archive_slots.h"

#pragma thumb on
BrightnessFade::~BrightnessFade() {}

void BrightnessFade::UpdateFade() {
    s32 previousFadeLevel = mFadeLevel;
    AdvanceFadeLevel();
    if (mFadeLevel != previousFadeLevel) {
        previousFadeLevel = -(mFadeLevel << 4) >> 12;
        GXx_SetMasterBrightness_(&reg_GX_MASTER_BRIGHT, previousFadeLevel);
        GXx_SetMasterBrightness_(&reg_GXS_DB_MASTER_BRIGHT, previousFadeLevel);
        if (previousFadeLevel <= -16) {
            FlushCacheRangeOrAll(&gBrightnessFadeBgPlttEntry, 2);
            GX_LoadBGPltt(&gBrightnessFadeBgPlttEntry, 0, 2);
            GXS_LoadBGPltt(&gBrightnessFadeBgPlttEntry, 0, 2);
        }
    }
}

s32 BrightnessFade::StartFadeIn(s32 stepDivisor, s32 unusedArgument) {
    if (stepDivisor == 0) {
        mFadeLevelPerFrame = -0x1000;
    } else {
        mFadeLevelPerFrame = FX_Div(-0x1000, stepDivisor << 12);
    }
    return IsFadeClear();
}

s32 BrightnessFade::StartFadeOut(s32 stepDivisor, s32 unusedArgument) {
    if (stepDivisor == 0) {
        mFadeLevelPerFrame = 0x1000;
    } else {
        mFadeLevelPerFrame = FX_Div(0x1000, stepDivisor << 12);
    }
    return IsFaded();
}

BOOL BrightnessFade::IsFadeClear() {
    if (mFadeLevel == 0) {
        return TRUE;
    }
    return FALSE;
}

BOOL BrightnessFade::IsFaded() {
    if (mFadeLevel == 0x1000) {
        return TRUE;
    }
    return FALSE;
}

BOOL BrightnessFade::IsFading() {
    if (IsFadeClear() == 0 && IsFaded() == 0) {
        return TRUE;
    }
    return FALSE;
}

void BrightnessFade::SetFaded() {
    mFadeLevel = 0x1000;
}

void BrightnessFade::SetFadeClear() {
    mFadeLevel = 0;
}

void BrightnessFade::AdvanceFadeLevel() {
    s32 fadeStep = mFadeLevelPerFrame;
    s32 targetValue = fadeStep >= 0 ? 0x1000 : 0;
    if (fadeStep < 0) {
        fadeStep = -fadeStep;
    }
    ApproachTargetValue(&mFadeLevel, targetValue, fadeStep);
}

BlendBrightnessFade::~BlendBrightnessFade() {}

void BlendBrightnessFade::UpdateFade() {
    s32 previousFadeLevel = mFadeLevel;
    AdvanceFadeLevel();
    if (mFadeLevel != previousFadeLevel) {
        s32 scale = mIsPositiveBrightness != 0 ? 16 : -16;
        previousFadeLevel = (mFadeLevel * scale) >> 12;
        if (previousFadeLevel != 0) {
            G2x_SetBlendBrightness_(&reg_G2_BLDCNT, 63, previousFadeLevel);
            G2x_SetBlendBrightness_(&reg_G2S_DB_BLDCNT, 63, previousFadeLevel);
        } else {
            reg_G2_BLDCNT = 0;
            reg_G2S_DB_BLDCNT = 0;
        }
    }
}
#pragma thumb off

u16 gBrightnessFadeBgPlttEntry;
