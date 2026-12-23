#include "main/scene_hooks.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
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
#include "types.h"
#include "geometry_render_state_2.h"
#include "registers.h"
#include "main/brightness_fade.h"
#include "main/end_fade_process.h"
#include "main/kind_overlays.h"
#include "main/main_oam_entries.h"
#include "vram_bank_display_setup_2.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "vram_bank_display_setup_4.h"

u8 gIsG3xEnabled = 1;  // PORT: C++ linkage, as in the header

#pragma thumb on
void InitDisplayAndG3x(void) {
    NopInitDisplay();
    reg_GX_POWCNT = (reg_GX_POWCNT & 0xfffffdf1) | 0x20e;
    GX_VBlankIntr(1);
    GX_SetBankForLCDC(0x1ff);
    MIi_CpuClearFast(0, (u32 *) HW_PTR(0x06800000), 0xa4000);
    GX_DisableBankForLCDC();
    MIi_CpuClearFast(0xc0, (u32 *) HW_PTR(0x07000000), 0x400);
    MIi_CpuClearFast(0, BG_PLTT_PTR, 0x400);
    gSceneHooks = NULL;
    gActiveObjectFade = NULL;
    gActiveBrightnessFade = NULL;
    gActiveEndFade = NULL;
    InitG3xTextureBanksAndMatrix();
    NopAfterG3xInit();
}

void UpdateSceneHooksBeforeFlush(void) {
    if (gSceneHooks != NULL) {
        gSceneHooks->UpdateBeforeGeometryFlush();
    }
}

void ResetFrameAndUpdateFades(void) {
    if (gSceneHooks != NULL) {
        if (gSceneHooks->TryContinueFrameStart() == 0) {
            UpdateActiveEndFade();
            UpdateActiveObjectFade();
            return;
        }
    }
    ResetScreenOamBuffers();
    if (gIsG3xEnabled != 0) {
        ResetG3xAndSetIdentity();
    }
    NopBeforeUpdateActiveEndFade();
    UpdateActiveEndFade();
    UpdateActiveObjectFade();
    UpdateActiveBrightnessFade();
}

void WriteVBlankRegisters(void) {
    if (gSceneHooks != NULL) {
        if (gSceneHooks->TryContinueVBlankWrite() == 0) {
            return;
        }
    }
    FlushScreenOamBuffers();
    UploadOam();
    reg_GX_DISPCNT = (reg_GX_DISPCNT & 0xffffe0ff) | (gMainDispcntFlags << 8);
    reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & 0xffffe0ff) | (gSubDispcntFlags << 8);
    if ((reg_GX_DISPCNT & 8) == 0) {
        reg_G2_BG0OFS = (gMainBg0ScrollX & 0x1ff) | ((gMainBg0ScrollY << 16) & 0x01ff0000);
    } else {
        G2Bg0OfsWrite(gMainBg0ScrollX);
    }
    reg_G2_BG1OFS = (gMainBg1ScrollX & 0x1ff) | ((gMainBg1ScrollY << 16) & 0x01ff0000);
    reg_G2_BG2OFS = (gMainBg2ScrollX & 0x1ff) | ((gMainBg2ScrollY << 16) & 0x01ff0000);
    reg_G2_BG3OFS = (gMainBg3ScrollX & 0x1ff) | ((gMainBg3ScrollY << 16) & 0x01ff0000);
    reg_GXS_DB_DISPCNT;
    reg_G2S_DB_BG0OFS = (gSubBg0ScrollX & 0x1ff) | ((gSubBg0ScrollY << 16) & 0x01ff0000);
    reg_G2S_DB_BG1OFS = (gSubBg1ScrollX & 0x1ff) | ((gSubBg1ScrollY << 16) & 0x01ff0000);
    reg_G2S_DB_BG2OFS = (gSubBg2ScrollX & 0x1ff) | ((gSubBg2ScrollY << 16) & 0x01ff0000);
    reg_G2S_DB_BG3OFS = (gSubBg3ScrollX & 0x1ff) | ((gSubBg3ScrollY << 16) & 0x01ff0000);
}

void UpdateSceneHooksOnVBlank(void) {
    if (gSceneHooks != NULL) {
        gSceneHooks->UpdateOnVBlank();
    }
    gIsBufferSwappedThisVBlank = 0;
}

void FlushAndSwapBuffersIfEnabled(void) {
    if (gIsG3xEnabled != 0) {
        NNS_G3dGeFlushBuffer();
        reg_G3_SWAP_BUFFERS = 3;
        gIsBufferSwappedThisVBlank = 1;
    }
}

void FlushAndEnableG3x(void) {
    FlushAndSwapBuffersIfEnabled();
    reg_GX_POWCNT |= 8;
    reg_GX_POWCNT |= 4;
    gIsG3xEnabled = 1;
}

void FlushAndDisableG3x(void) {
    FlushAndSwapBuffersIfEnabled();
    reg_GX_POWCNT &= ~8;
    reg_GX_POWCNT &= ~4;
    gIsG3xEnabled = 0;
}

void SetMainBg0Scroll(u32 horizontal, u32 vertical) {
    gMainBg0ScrollX = horizontal;
    gMainBg0ScrollY = vertical;
}

void SetMainBg1Scroll(u32 horizontal, u32 vertical) {
    gMainBg1ScrollX = horizontal;
    gMainBg1ScrollY = vertical;
}

void SetMainBg2Scroll(u32 horizontal, u32 vertical) {
    gMainBg2ScrollX = horizontal;
    gMainBg2ScrollY = vertical;
}

void SetMainBg3Scroll(u32 horizontal, u32 vertical) {
    gMainBg3ScrollX = horizontal;
    gMainBg3ScrollY = vertical;
}

void SetSubBg0Scroll(u32 horizontal, u32 vertical) {
    gSubBg0ScrollX = horizontal;
    gSubBg0ScrollY = vertical;
}

void SetSubBg1Scroll(u32 horizontal, u32 vertical) {
    gSubBg1ScrollX = horizontal;
    gSubBg1ScrollY = vertical;
}

void SetSubBg2Scroll(u32 horizontal, u32 vertical) {
    gSubBg2ScrollX = horizontal;
    gSubBg2ScrollY = vertical;
}

void SetSubBg3Scroll(u32 horizontal, u32 vertical) {
    gSubBg3ScrollX = horizontal;
    gSubBg3ScrollY = vertical;
}

void UpdateActiveObjectFade(void) {
    if (gActiveObjectFade != NULL) {
        gActiveObjectFade->UpdateFade();
    }
}

void UpdateActiveBrightnessFade(void) {
    if (gActiveBrightnessFade != NULL) {
        gActiveBrightnessFade->UpdateFade();
    }
}

void UpdateActiveEndFade(void) {
    if (gActiveEndFade != NULL) {
        gActiveEndFade->UpdateFade();
    }
}

s32 SceneHooks::TryContinueFrameStart() {
    return 1;
}

s32 SceneHooks::UpdateBeforeGeometryFlush() {
    return 1;
}

s32 SceneHooks::TryContinueVBlankWrite() {
    return 1;
}

s32 SceneHooks::UpdateOnVBlank() {
    return 1;
}
#pragma thumb off
