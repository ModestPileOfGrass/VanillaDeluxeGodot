#include "vram_load_2d_graphics.h"
#include "cpu_copy_clear_16.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "geometry_render_state_2.h"
#include "dma_copy_fill_wait_6.h"
#include "vram_bank_display_setup_4.h"
#include "autoload_3/vram_bank_masks.h"
#include "autoload_3/thread_and_vram_state.h"
#include "dma_copy_fill_wait_4.h"
#include "background_pointer_getters.h"
#include "registers.h"
#include "model_draw_state.h"
#include "fixed_vector_math_3.h"
#include "fixed_vector_math.h"

void GX_LoadBGPltt(const void *src, u32 offset, u32 size) {
    if (GXi_DmaId != -1 && size > 0x1c) {
        MI_DmaCopy16(GXi_DmaId, src, (void *) (HW_ADDR(0x5000000) + offset), size);
    } else {
        MIi_CpuCopy16(src, (void *) (HW_ADDR(0x5000000) + offset), size);
    }
}

void GXS_LoadBGPltt(const void *src, u32 offset, u32 size) {
    if (GXi_DmaId != -1 && size > 0x1c) {
        MI_DmaCopy16(GXi_DmaId, src, (void *) (HW_ADDR(0x5000400) + offset), size);
    } else {
        MIi_CpuCopy16(src, (void *) (HW_ADDR(0x5000400) + offset), size);
    }
}

void GX_LoadOBJPltt(const void *src, u32 offset, u32 size) {
    if (GXi_DmaId != -1 && size > 0x1c) {
        MI_DmaCopy16(GXi_DmaId, src, (void *) (HW_ADDR(0x5000200) + offset), size);
    } else {
        MIi_CpuCopy16(src, (void *) (HW_ADDR(0x5000200) + offset), size);
    }
}

void GXS_LoadOBJPltt(const void *src, u32 offset, u32 size) {
    if (GXi_DmaId != -1 && size > 0x1c) {
        MI_DmaCopy16(GXi_DmaId, src, (void *) (HW_ADDR(0x5000600) + offset), size);
    } else {
        MIi_CpuCopy16(src, (void *) (HW_ADDR(0x5000600) + offset), size);
    }
}

void GX_LoadOAM(const void *src, u32 offset, u32 size) {
    if (GXi_DmaId != -1 && size > 0x30) {
        MI_DmaCopy32(GXi_DmaId, src, (void *) (HW_ADDR(0x7000000) + offset), size);
    } else {
        MIi_CpuCopy32(src, (void *) (HW_ADDR(0x7000000) + offset), size);
    }
}

void GXS_LoadOAM(const void *src, u32 offset, u32 size) {
    if (GXi_DmaId != -1 && size > 0x30) {
        MI_DmaCopy32(GXi_DmaId, src, (void *) (HW_ADDR(0x7000400) + offset), size);
    } else {
        MIi_CpuCopy32(src, (void *) (HW_ADDR(0x7000400) + offset), size);
    }
}

void GXS_LoadOBJ(const void *src, u32 offset, u32 size) {
    u32 base = HW_ADDR(0x6600000);  // PORT: was an enum variable

    if (GXi_DmaId != -1 && size > 0x30) {
        MI_DmaCopy32(GXi_DmaId, src, (void *) (base + offset), size);
    } else {
        MIi_CpuCopy32(src, (void *) (base + offset), size);
    }
}

void GXS_LoadBG0Scr(const void *src, u32 offset, u32 size) {
    u8 *p = (u8 *) G2S_GetBG0ScrPtr();

    if (GXi_DmaId != -1 && size > 0x1c) {
        MI_DmaCopy16(GXi_DmaId, src, p + offset, size);
    } else {
        MIi_CpuCopy16(src, p + offset, size);
    }
}

void GX_LoadBG1Scr(const void *src, u32 offset, u32 size) {
    u8 *p = (u8 *) G2_GetBG1ScrPtr();

    if (GXi_DmaId != -1 && size > 0x1c) {
        MI_DmaCopy16(GXi_DmaId, src, p + offset, size);
    } else {
        MIi_CpuCopy16(src, p + offset, size);
    }
}

void GX_LoadBG2Scr(const void *src, u32 offset, u32 size) {
    u8 *p = (u8 *) G2_GetBG2ScrPtr();

    if (GXi_DmaId != -1 && size > 0x1c) {
        MI_DmaCopy16(GXi_DmaId, src, p + offset, size);
    } else {
        MIi_CpuCopy16(src, p + offset, size);
    }
}

void GXS_LoadBG2Scr(const void *src, u32 offset, u32 size) {
    u8 *p = (u8 *) G2S_GetBG2ScrPtr();

    if (GXi_DmaId != -1 && size > 0x1c) {
        MI_DmaCopy16(GXi_DmaId, src, p + offset, size);
    } else {
        MIi_CpuCopy16(src, p + offset, size);
    }
}

void GX_LoadBG3Scr(const void *src, u32 offset, u32 size) {
    u8 *p = (u8 *) G2_GetBG3ScrPtr();

    if (GXi_DmaId != -1 && size > 0x1c) {
        MI_DmaCopy16(GXi_DmaId, src, p + offset, size);
    } else {
        MIi_CpuCopy16(src, p + offset, size);
    }
}

void GXS_LoadBG3Scr(const void *src, u32 offset, u32 size) {
    u8 *p = (u8 *) G2S_GetBG3ScrPtr();

    if (GXi_DmaId != -1 && size > 0x1c) {
        MI_DmaCopy16(GXi_DmaId, src, p + offset, size);
    } else {
        MIi_CpuCopy16(src, p + offset, size);
    }
}

void GXS_LoadBG0Char(const void *src, u32 offset, u32 size) {
    u8 *p = (u8 *) G2S_GetBG0CharPtr();

    if (GXi_DmaId != -1 && size > 0x30) {
        MI_DmaCopy32(GXi_DmaId, src, p + offset, size);
    } else {
        MIi_CpuCopy32(src, p + offset, size);
    }
}

void GX_LoadBG1Char(const void *src, u32 offset, u32 size) {
    u8 *p = (u8 *) G2_GetBG1CharPtr();

    if (GXi_DmaId != -1 && size > 0x30) {
        MI_DmaCopy32(GXi_DmaId, src, p + offset, size);
    } else {
        MIi_CpuCopy32(src, p + offset, size);
    }
}

void GX_BeginLoadBGExtPltt(void) {
    s32 r = GX_ResetBankForBGExtPltt();

    sBGExtPltt = r;
    switch (r) {
    case 0:
        break;
    case 16:
        gBgExtPaletteLoadBase = HW_ADDR(0x06880000);
        gBgExtPaletteLoadBaseOffset = 0;
        break;
    case 64:
        gBgExtPaletteLoadBase = HW_ADDR(0x06894000);
        gBgExtPaletteLoadBaseOffset = 0x4000;
        break;
    case 32:
    case 96:
        gBgExtPaletteLoadBase = HW_ADDR(0x06890000);
        gBgExtPaletteLoadBaseOffset = 0;
        break;
    }
}

void GX_LoadBGExtPltt(const void *src, u32 offset, u32 size) {
    u32 d = gBgExtPaletteLoadBase + offset - gBgExtPaletteLoadBaseOffset;

    if (GXi_DmaId != -1) {
        MI_DmaCopy32Async(GXi_DmaId, src, (void *) d, size, 0, 0);
    } else {
        MIi_CpuCopy32(src, (void *) d, size);
    }
}

void GX_EndLoadBGExtPltt(void) {
    if (GXi_DmaId != -1) {
        MI_WaitDma(GXi_DmaId);
    }
    GX_SetBankForBGExtPltt(sBGExtPltt);
    sBGExtPltt = 0;
    gBgExtPaletteLoadBase = 0;
    gBgExtPaletteLoadBaseOffset = 0;
}

void GX_BeginLoadOBJExtPltt(void) {
    s32 r = GX_ResetBankForOBJExtPltt();

    sOBJExtPltt = r;
    if (r == 0) {
        return;
    }
    switch (r) {
    case 32:
        gObjExtPaletteLoadBase = HW_ADDR(0x06890000);
        break;
    case 64:
        gObjExtPaletteLoadBase = HW_ADDR(0x06894000);
        break;
    }
}

void GX_LoadOBJExtPltt(const void *src, u32 offset, u32 size) {
    u32 d = gObjExtPaletteLoadBase + offset;

    if (GXi_DmaId != -1) {
        MI_DmaCopy32Async(GXi_DmaId, src, (void *) d, size, 0, 0);
    } else {
        MIi_CpuCopy32(src, (void *) d, size);
    }
}

void GX_EndLoadOBJExtPltt(void) {
    if (GXi_DmaId != -1) {
        MI_WaitDma(GXi_DmaId);
    }
    GX_SetBankForOBJExtPltt(sOBJExtPltt);
    sOBJExtPltt = 0;
    gObjExtPaletteLoadBase = 0;
}

void GXS_BeginLoadBGExtPltt(void) {
    sSubBGExtPltt = GX_ResetBankForSubBGExtPltt();
}

void GXS_LoadBGExtPltt(const void *src, u32 offset, u32 size) {
    if (GXi_DmaId != -1) {
        MI_DmaCopy32Async(GXi_DmaId, src, (void *) (offset + HW_ADDR(0x6898000)), size, 0, 0);
    } else {
        MIi_CpuCopy32(src, (void *) (offset + HW_ADDR(0x6898000)), size);
    }
}

void GXS_EndLoadBGExtPltt(void) {
    if (GXi_DmaId != -1) {
        MI_WaitDma(GXi_DmaId);
    }
    GX_SetBankForSubBGExtPltt(sSubBGExtPltt);
    sSubBGExtPltt = 0;
}

// PORT: writes the command port by name instead of through a pointer.
void LoadOrWriteMatrix44(s32 a, s32 b, s32 c, s32 d, s32 e, s32 f, s32 g, MtxFx44 *h) {
    s64 n;
    s64 m;
    s32 l;
    s32 k;
    s32 j;
    s32 i;
    i = FX_Div(b, a);
    if (f != 0x1000) {
        i = i * f / 0x1000;
    }
    reg_CP_DIV_NUMER = (u64) ((u32) i) << 32;
    reg_CP_DIV_DENOM = (u32) c;
    if (g != 0) {
        reg_G3_MTX_MODE = 0;
    }
    if (h != 0) {
        h->mRows[0].y = 0;
        h->mRows[0].z = 0;
        h->mRows[0].wComponent = 0;
        h->mRows[1].x = 0;
        h->mRows[1].z = 0;
        h->mRows[1].wComponent = 0;
        h->mRows[2].x = 0;
        h->mRows[2].y = 0;
        h->mRows[2].wComponent = -f;
        h->mRows[3].x = 0;
        h->mRows[3].y = 0;
        h->mRows[3].wComponent = 0;
    }
    j = FX_GetDivResult();
    reg_CP_DIV_NUMER = 0x100000000000ULL;
    reg_CP_DIV_DENOM = (u32) (d - e);
    if (g != 0) {
        reg_G3_MTX_LOAD_4x4 = j;
        reg_G3_MTX_LOAD_4x4 = 0;
        reg_G3_MTX_LOAD_4x4 = 0;
        reg_G3_MTX_LOAD_4x4 = 0;
        reg_G3_MTX_LOAD_4x4 = 0;
        reg_G3_MTX_LOAD_4x4 = i;
        reg_G3_MTX_LOAD_4x4 = 0;
        reg_G3_MTX_LOAD_4x4 = 0;
        reg_G3_MTX_LOAD_4x4 = 0;
        reg_G3_MTX_LOAD_4x4 = 0;
    }
    if (h != 0) {
        h->mRows[0].x = j;
        h->mRows[1].y = i;
    }
    m = FX_GetDivResultFx64c();
    if (f != 0x1000) {
        m = m * f / 0x1000;
    }
    n = (s64) (d << 1) * e + 0x800 >> 12;
    k = m * (e + d) + 0x80000000 >> 32;
    l = m * (s32) n + 0x80000000 >> 32;
    if (g != 0) {
        reg_G3_MTX_LOAD_4x4 = k;
        reg_G3_MTX_LOAD_4x4 = -f;
        reg_G3_MTX_LOAD_4x4 = 0;
        reg_G3_MTX_LOAD_4x4 = 0;
        reg_G3_MTX_LOAD_4x4 = l;
        reg_G3_MTX_LOAD_4x4 = 0;
    }
    if (h != 0) {
        h->mRows[2].z = k;
        h->mRows[3].z = l;
    }
}
