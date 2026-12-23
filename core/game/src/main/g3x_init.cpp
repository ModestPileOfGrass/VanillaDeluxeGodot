#include "main/g3x_init.h"
#include "registers.h"
#include "geometry_clear_fog_and_matrix_stack.h"
#include "autoload_3/transition_view_and_toon_state.h"
#include "autoload_3/sound_engine_flags.h"
#include "matrix_4x3_basic_2.h"
#include "billboard_opcodes_and_draw_setup.h"
#include "stream_main_and_output_effects.h"
#include "vram_bank_display_setup_4.h"
#include "geometry_render_state_2.h"
#include "vram_load_2d_graphics.h"
#include "geometry_flush_and_node_opcodes.h"

void SetCaptureOutputEffect(u32 effectType) {
    if (gIsSoundEngineReady == 0) {
        return;
    }
    NNS_SndCaptureChangeOutputEffect(effectType);
    gGuardedCaptureOutputEffect = effectType;
}

void InitG3xAndG3d(u32 clearAlpha) {
    NNS_G3dGeUseFastDma(1);
    NNS_G3dGeFlushBuffer();
    G3X_Init();
    G3X_InitTable();
    G3X_InitMtxStack();
    reg_G3X_DISP3DCNT = reg_G3X_DISP3DCNT & 0xffffcffd;
    reg_G3X_DISP3DCNT = (reg_G3X_DISP3DCNT & ~0x3000) | 0x10;
    reg_G3X_DISP3DCNT = (reg_G3X_DISP3DCNT & ~0x3000) | 8;
    reg_G3X_DISP3DCNT = reg_G3X_DISP3DCNT & 0xcfdf;
    G3X_SetClearColor(0, clearAlpha, 0x7fff, 63, 0);
    reg_G3_VIEWPORT = 0xbfff0000;
    LoadOrWriteMatrix44(0x579, 0xf09, 0x1555, 0x1000, 0x3e8000, 0x1000, 1, NULL);
    reg_G3_MTX_STORE = 0;
    reg_G3_SWAP_BUFFERS = 3;
    NNS_G3dInit();
}

void InitG3xTextureBanksAndMatrix(void) {
    InitG3xAndG3d(0);
    GX_SetBankForTex(3);
    GX_SetBankForTexPltt(0x30);
    gViewMatrix = gNoRotationMatrix;
    MTX_Inverse43(&gViewMatrix, &gViewMatrixInverse);
}

void ResetG3xAndSetIdentity(void) {
    G3X_Reset();
    reg_G3_MTX_MODE = 3;
    reg_G3_MTX_IDENTITY = 0;
    reg_G3_MTX_MODE = 2;
}

void NopAfterG3xInit(void) {}

void NopBeforeUpdateActiveEndFade(void) {}
