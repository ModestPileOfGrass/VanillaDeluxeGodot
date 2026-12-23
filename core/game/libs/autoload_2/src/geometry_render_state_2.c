#include "geometry_render_state_2.h"
#include "registers.h"
#include "dma_copy_fill_wait_6.h"
#include "cpu_clear_copy_fill_bytes.h"

u32 GXi_DmaId = 3;

void G3X_InitTable(void) {
    s32 i;
    u16 a;
    if (GXi_DmaId != -1) {
        MI_DmaFill32Async(GXi_DmaId, (void *) HW_PTR(0x04000330), 0, 16, 0, 0);
        MI_DmaFill32(GXi_DmaId, (void *) HW_PTR(0x04000360), 0, 96);
    } else {
        MIi_CpuClear32(0, (void *) HW_PTR(0x04000330), 16);
        MIi_CpuClear32(0, (void *) HW_PTR(0x04000360), 96);
    }
    i = 0;
    i = (s16) i;
    a = i;
    i = a;
    if (i < 32) {
        do {
            reg_G3_SHININESS = a;
            i = i + 1;
        } while (i < 32);
    }
}

s32 G3X_GetMtxStackLevelPV(s32 *level) {
    if (reg_G3X_GXSTAT & 0x4000) {
        return -1;
    }
    *level = (reg_G3X_GXSTAT & 0x1f00) >> 8;
    return 0;
}

// Reads the projection matrix stack level (GXSTAT bit 13) into *level. Returns -1 while the stack is busy
// (GXSTAT bit 14 set).
s32 G3X_GetMtxStackLevelPJ(s32 *level) {
    if (reg_G3X_GXSTAT & 0x4000) {
        return -1;
    }
    *level = (reg_G3X_GXSTAT & 0x2000) >> 13;
    return 0;
}

void G2Bg0OfsWrite(u32 offset) {
    reg_G2_BG0OFS = offset;
}
