#include "background_pointer_getters.h"
#include "registers.h"
#include "vram_bank_display_setup_3.h"
#include "vram_load_3d_graphics.h"
#include "cpu_clear_copy_fill_bytes.h"

// Sends the load 4x3 matrix command and the 12 words of mtx to the geometry FIFO.
void G3_LoadMtx43(const void *mtx) {
    reg_G3X_GXFIFO = 0x17;
    GX_SendFifo48B(mtx, (void *) &reg_G3X_GXFIFO);
}

// Sends the multiply by 4x3 matrix command and the 12 words of mtx to the geometry FIFO.
void G3_MultMtx43(const void *mtx) {
    reg_G3X_GXFIFO = 0x19;
    GX_SendFifo48B(mtx, (void *) &reg_G3X_GXFIFO);
}

// Sends the multiply by 3x3 matrix command and the 9 words of mtx to the geometry FIFO.
void G3_MultMtx33(const void *mtx) {
    reg_G3X_GXFIFO = 0x1a;
    MI_Copy36B(mtx, (void *) &reg_G3X_GXFIFO);
}

void G2x_SetBGyAffine_(vu16 *reg, const s32 *mtx, s32 centerX, s32 centerY, s32 x1, s32 y1) {
    vu32 *words = (vu32 *) reg; // the block is written as 32-bit words: PA|PB, PC|PD, X, Y
    s32 affineX;
    s32 affineY;

    words[0] = (u16) (s16) (mtx[0] >> 4) | ((u16) (s16) (mtx[1] >> 4) << 16);
    words[1] = (u16) (s16) (mtx[2] >> 4) | ((u16) (s16) (mtx[3] >> 4) << 16);
    affineX = mtx[0] * (x1 - centerX) + mtx[1] * (y1 - centerY) + INT_TO_Q12(centerX);
    affineY = mtx[2] * (x1 - centerX) + mtx[3] * (y1 - centerY) + INT_TO_Q12(centerY);
    words[2] = affineX >> 4;
    words[3] = affineY >> 4;
}

// Writes the alpha blend control word: the first and second target planes, then the two blend coefficients.
void G2x_SetBlendAlpha_(vu16 *reg, u32 plane1, int plane2, u32 ev1, int ev2) {
    *(vu32 *) reg = (plane1 | 0x40 | (plane2 << 8)) | ((ev1 | (ev2 << 8)) << 16);
}

// Writes the brightness effect for the target planes in plane: increase for a positive brightness, decrease for a
// negative one, with the amount as its absolute value.
void G2x_SetBlendBrightness_(vu16 *reg, u32 plane, s32 brightness) {
    if (brightness < 0) {
        reg[0] = plane | 0xc0;
        reg[2] = -brightness;
    } else {
        reg[0] = plane | 0x80;
        reg[2] = brightness;
    }
}

void *G2_GetBG0ScrPtr(void) {
    u32 control;
    u32 offset;

    control = reg_G2_BG0CNT;
    offset = (reg_GX_DISPCNT & 0x38000000) >> 27;
    control &= 0x1f00;
    offset <<= 16;
    control = (s32) control >> 8;
    return (void *) (offset + HW_ADDR(0x6000000) + (control << 11));
}

void *G2S_GetBG0ScrPtr(void) {
    u32 control;

    control = reg_G2S_DB_BG0CNT;
    control &= 0x1f00;
    control = (s32) control >> 8;
    return (void *) ((control << 11) + HW_ADDR(0x6200000));
}

void *G2_GetBG1ScrPtr(void) {
    u32 control;
    u32 offset;

    control = reg_G2_BG1CNT;
    offset = (reg_GX_DISPCNT & 0x38000000) >> 27;
    control &= 0x1f00;
    offset <<= 16;
    control = (s32) control >> 8;
    return (void *) (offset + HW_ADDR(0x6000000) + (control << 11));
}

void *G2S_GetBG1ScrPtr(void) {
    u32 control;

    control = reg_G2S_DB_BG1CNT;
    control &= 0x1f00;
    control = (s32) control >> 8;
    return (void *) ((control << 11) + HW_ADDR(0x6200000));
}

void *G2_GetBG2ScrPtr(void) {
    u32 mode;
    u32 control;
    u32 offset;
    u32 block;

    mode = reg_GX_DISPCNT & 0x7;
    control = reg_G2_BG2CNT;
    offset = ((reg_GX_DISPCNT & 0x38000000) >> 27) << 16;
    block = (control & 0x1f00) >> 8;
    switch (mode) {
        case BGMODE_ID_0:
        case BGMODE_ID_1:
        case BGMODE_ID_2:
        case BGMODE_ID_3:
        case BGMODE_ID_4:
            return (void *) (offset + HW_ADDR(0x6000000) + (block << 11));
        case BGMODE_ID_5:
            if (control & 0x80) {
                return (void *) ((block << 14) + HW_ADDR(0x6000000));
            }
            return (void *) (offset + HW_ADDR(0x6000000) + (block << 11));
        case BGMODE_ID_6:
            return (void *) HW_PTR(0x06000000);
    }
    return 0;
}

// Returns the sub engine BG VRAM address of the screen base block set in BG2CNT.
void *G2S_GetBG2ScrPtr(void) {
    u32 mode;
    u32 control;
    u32 block;

    mode = reg_GXS_DB_DISPCNT & 0x7;
    control = reg_G2S_DB_BG2CNT;
    block = (control & 0x1f00) >> 8;
    switch (mode) {
        case BGMODE_ID_0:
        case BGMODE_ID_1:
        case BGMODE_ID_2:
        case BGMODE_ID_3:
        case BGMODE_ID_4:
            return (void *) ((block << 11) + HW_ADDR(0x6200000));
        case BGMODE_ID_5:
            if (control & 0x80) {
                return (void *) ((block << 14) + HW_ADDR(0x6200000));
            }
            return (void *) ((block << 11) + HW_ADDR(0x6200000));
        case BGMODE_ID_6:
            return 0;
    }
    return 0;
}

// Returns the main engine BG VRAM address of the screen base block set in BG3CNT.
void *G2_GetBG3ScrPtr(void) {
    u32 mode;
    u32 control;
    u32 offset;
    u32 block;

    mode = reg_GX_DISPCNT & 0x7;
    control = reg_G2_BG3CNT;
    offset = ((reg_GX_DISPCNT & 0x38000000) >> 27) << 16;
    block = (control & 0x1f00) >> 8;
    switch (mode) {
        case BGMODE_ID_0:
        case BGMODE_ID_1:
        case BGMODE_ID_2:
            return (void *) (offset + HW_ADDR(0x6000000) + (block << 11));
        case BGMODE_ID_3:
        case BGMODE_ID_4:
        case BGMODE_ID_5:
            if (control & 0x80) {
                return (void *) ((block << 14) + HW_ADDR(0x6000000));
            }
            return (void *) (offset + HW_ADDR(0x6000000) + (block << 11));
        case BGMODE_ID_6:
            return 0;
    }
    return 0;
}

// Returns the sub engine BG VRAM address of the screen base block set in BG3CNT.
void *G2S_GetBG3ScrPtr(void) {
    u32 mode;
    u32 control;
    u32 block;

    mode = reg_GXS_DB_DISPCNT & 0x7;
    control = reg_G2S_DB_BG3CNT;
    block = (control & 0x1f00) >> 8;
    switch (mode) {
        case BGMODE_ID_0:
        case BGMODE_ID_1:
        case BGMODE_ID_2:
            return (void *) ((block << 11) + HW_ADDR(0x6200000));
        case BGMODE_ID_3:
        case BGMODE_ID_4:
        case BGMODE_ID_5:
            if (control & 0x80) {
                return (void *) ((block << 14) + HW_ADDR(0x6200000));
            }
            return (void *) ((block << 11) + HW_ADDR(0x6200000));
        case BGMODE_ID_6:
            return 0;
    }
    return 0;
}

// Returns the main engine BG VRAM address of the character base block set in BG0CNT.
void *G2_GetBG0CharPtr(void) {
    u32 control;
    u32 offset;

    control = reg_G2_BG0CNT;
    offset = (reg_GX_DISPCNT & 0x7000000) >> 24;
    control &= 0x3c;
    offset <<= 16;
    control = (s32) control >> 2;
    return (void *) (offset + HW_ADDR(0x6000000) + (control << 14));
}

void *G2S_GetBG0CharPtr(void) {
    u32 control;

    control = reg_G2S_DB_BG0CNT;
    control &= 0x3c;
    control = (s32) control >> 2;
    return (void *) ((control << 14) + HW_ADDR(0x6200000));
}

void *G2_GetBG1CharPtr(void) {
    u32 control;
    u32 offset;

    control = reg_G2_BG1CNT;
    offset = (reg_GX_DISPCNT & 0x7000000) >> 24;
    control &= 0x3c;
    offset <<= 16;
    control = (s32) control >> 2;
    return (void *) (offset + HW_ADDR(0x6000000) + (control << 14));
}

void *G2S_GetBG1CharPtr(void) {
    u32 control;

    control = reg_G2S_DB_BG1CNT;
    control &= 0x3c;
    control = (s32) control >> 2;
    return (void *) ((control << 14) + HW_ADDR(0x6200000));
}

void *G2_GetBG2CharPtr(void) {
    s32 mode;
    u32 control;

    mode = reg_GX_DISPCNT & 0x7;
    control = reg_G2_BG2CNT;
    if (mode < 5 || !(control & 0x80)) {
        return (void *) ((((reg_GX_DISPCNT & 0x7000000) >> 24) << 16) + HW_ADDR(0x6000000) + (((control & 0x3c) >> 2) << 14));
    }
    return 0;
}

// Returns the sub engine BG VRAM address of the character base block set in BG2CNT,
// or 0 in mode 5 or 6 with the 256 color bit set.
void *G2S_GetBG2CharPtr(void) {
    s32 mode;
    u32 control;

    mode = reg_GXS_DB_DISPCNT & 0x7;
    control = reg_G2S_DB_BG2CNT;
    if (mode < 5 || !(control & 0x80)) {
        return (void *) ((((control & 0x3c) >> 2) << 14) + HW_ADDR(0x6200000));
    }
    return 0;
}

// Returns the main engine BG VRAM address of the character base block set in BG3CNT,
// or 0 when the mode is 6 or higher or in mode 3 to 5 with the 256 color bit set.
void *G2_GetBG3CharPtr(void) {
    s32 mode;
    u32 control;

    mode = reg_GX_DISPCNT & 0x7;
    control = reg_G2_BG3CNT;
    if (mode < 3 || (mode < 6 && !(control & 0x80))) {
        return (void *) ((((reg_GX_DISPCNT & 0x7000000) >> 24) << 16) + HW_ADDR(0x6000000) + (((control & 0x3c) >> 2) << 14));
    }
    return 0;
}

// Returns the sub engine BG VRAM address of the character base block set in BG3CNT,
// or 0 when the mode is 6 or higher or in mode 3 to 5 with the 256 color bit set.
void *G2S_GetBG3CharPtr(void) {
    s32 mode;
    u32 control;

    mode = reg_GXS_DB_DISPCNT & 0x7;
    control = reg_G2S_DB_BG3CNT;
    if (mode < 3 || (mode < 6 && !(control & 0x80))) {
        return (void *) ((((control & 0x3c) >> 2) << 14) + HW_ADDR(0x6200000));
    }
    return 0;
}

#ifdef __cplusplus
extern "C"
#endif
void vram_banks_changed(void);  // PORT: core/platform/sys_vram.cpp

void GX_VRAMCNT_SetLCDC_(u32 lcdc) {
    if (lcdc & VRAM_BANK_BIT_A) {
        reg_GX_VRAMCNT_A = 0x80;
    }
    if (lcdc & VRAM_BANK_BIT_B) {
        reg_GX_VRAMCNT_B = 0x80;
    }
    if (lcdc & VRAM_BANK_BIT_C) {
        reg_GX_VRAMCNT_C = 0x80;
    }
    if (lcdc & VRAM_BANK_BIT_D) {
        reg_GX_VRAMCNT_D = 0x80;
    }
    if (lcdc & VRAM_BANK_BIT_E) {
        reg_GX_VRAMCNT_E = 0x80;
    }
    if (lcdc & VRAM_BANK_BIT_F) {
        reg_GX_VRAMCNT_F = 0x80;
    }
    if (lcdc & VRAM_BANK_BIT_G) {
        reg_GX_VRAMCNT_G = 0x80;
    }
    if (lcdc & VRAM_BANK_BIT_H) {
        reg_GX_VRAMCNT_H = 0x80;
    }
    if (lcdc & VRAM_BANK_BIT_I) {
        reg_GX_VRAMCNT_I = 0x80;
    }
    vram_banks_changed();  // PORT
}
