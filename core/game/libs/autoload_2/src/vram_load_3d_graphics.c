#include "vram_load_3d_graphics.h"
#include "dma_copy_fill_wait_6.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "interrupt_control.h"
#include "vram_bank_display_setup_4.h"
#include "autoload_2/texture_vram_bank_and_sound_volume_tables.h"

extern u8 gWordBase[];
#include "autoload_3/vram_bank_masks.h"
#include "autoload_3/thread_and_vram_state.h"
#include "geometry_render_state_2.h"
#include "dma_copy_fill_wait_4.h"

void GX_BeginLoadTex(void) {
    s32 r = GX_ResetBankForTex();

    gTextureLoadBankMask = r;
    // PORT: DS addresses to PC addresses; 0 (no second block) stays 0.
    sTexLCDCBlk1 = HW_ADDR(gTextureBlockTable[r].mUnk_00 << 12);
    sTex = HW_ADDR(gTextureBlockTable[r].mUnk_02 << 12);
    sTexLCDCBlk2 = gTextureBlockTable[r].mUnk_04 << 12;
}

void GX_LoadTex(const void *src, u32 offset, u32 size) {
    u32 e;
    u32 f;
    u8 *d = (u8 *) sTex;

    if (d == 0) {
        f = sTexLCDCBlk1 + offset;
    } else {
        e = sTexLCDCBlk2;
        if (offset + size < e) {
            f = sTexLCDCBlk1 + offset;
        } else if (offset >= e) {
            f = (u32) d + offset - e;
        } else {
            u32 n = e - offset;

            f = sTexLCDCBlk1 + offset;
            if (GXi_DmaId != -1 && n > 0x30) {
                MI_DmaCopy32(GXi_DmaId, src, (void *) f, n);
            } else {
                MIi_CpuCopy32(src, (void *) f, n);
            }
            if (GXi_DmaId != -1) {
                MI_DmaCopy32Async(GXi_DmaId, src + n, d, size - n, 0, 0);
            } else {
                MIi_CpuCopy32(src + n, d, size - n);
            }
            return;
        }
    }
    if (GXi_DmaId != -1) {
        MI_DmaCopy32Async(GXi_DmaId, src, (void *) f, size, 0, 0);
    } else {
        MIi_CpuCopy32(src, (void *) f, size);
    }
}

void GX_EndLoadTex(void) {
    if (GXi_DmaId != -1) {
        MI_WaitDma(GXi_DmaId);
    }
    GX_SetBankForTex(gTextureLoadBankMask);
    sTexLCDCBlk2 = 0;
    sTex = 0;
    sTexLCDCBlk1 = 0;
    gTextureLoadBankMask = 0;
}

void GX_BeginLoadTexPltt(void) {
    s32 r = GX_ResetBankForTexPltt();

    gTexturePaletteLoadBankMask = r;
    sTexPltt = HW_ADDR(gTexturePaletteBaseTable[r >> 4] << 12);  // PORT: PC address
}

void GX_LoadTexPltt(const void *src, u32 offset, u32 size) {
    u32 d = sTexPltt + offset;

    if (GXi_DmaId != -1) {
        MI_DmaCopy32Async(GXi_DmaId, src, (void *) d, size, 0, 0);
    } else {
        MIi_CpuCopy32(src, (void *) d, size);
    }
}

void GX_EndLoadTexPltt(void) {
    if (GXi_DmaId != -1) {
        MI_WaitDma(GXi_DmaId);
    }
    GX_SetBankForTexPltt(gTexturePaletteLoadBankMask);
    gTexturePaletteLoadBankMask = 0;
    sTexPltt = 0;
}
