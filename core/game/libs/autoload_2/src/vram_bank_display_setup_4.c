#include "vram_bank_display_setup_4.h"
#include "registers.h"
#include "background_pointer_getters.h"
#include "autoload_3/vram_bank_masks.h"
#include "hblank_interrupt_and_texture_palette_size.h"
#include "autoload_3/display_mode_values.h"
#include "model_texture_bind_2.h"

void GX_SetBankForBG(s32 bg) {
    u16 b = gVramBankMasks.mUnk_02;
    u16 c = gVramBankMasks.mUnk_00;

    gVramBankMasks.mUnk_00 = ~bg & (c | b);
    gVramBankMasks.mUnk_02 = bg;
    switch (bg) {
    case 8:
        reg_GX_VRAMCNT_D = 0x81;
        break;
    case 12:
        reg_GX_VRAMCNT_D = 0x89;
    case 4:
        reg_GX_VRAMCNT_C = 0x81;
        break;
    case 14:
        reg_GX_VRAMCNT_D = 0x91;
    case 6:
        reg_GX_VRAMCNT_C = 0x89;
    case 2:
        reg_GX_VRAMCNT_B = 0x81;
        break;
    case 15:
        reg_GX_VRAMCNT_D = 0x99;
    case 7:
        reg_GX_VRAMCNT_C = 0x91;
    case 3:
        reg_GX_VRAMCNT_B = 0x89;
    case 1:
        reg_GX_VRAMCNT_A = 0x81;
        break;
    case 11:
        reg_GX_VRAMCNT_A = 0x81;
        reg_GX_VRAMCNT_B = 0x89;
        reg_GX_VRAMCNT_D = 0x91;
        break;
    case 13:
        reg_GX_VRAMCNT_D = 0x91;
    case 5:
        reg_GX_VRAMCNT_A = 0x81;
        reg_GX_VRAMCNT_C = 0x89;
        break;
    case 9:
        reg_GX_VRAMCNT_A = 0x81;
        reg_GX_VRAMCNT_D = 0x89;
        break;
    case 10:
        reg_GX_VRAMCNT_B = 0x81;
        reg_GX_VRAMCNT_D = 0x89;
        break;
    case 112:
        reg_GX_VRAMCNT_G = 0x99;
    case 48:
        reg_GX_VRAMCNT_F = 0x91;
    case 16:
        reg_GX_VRAMCNT_E = 0x81;
        break;
    case 80:
        reg_GX_VRAMCNT_G = 0x91;
        reg_GX_VRAMCNT_E = 0x81;
        break;
    case 96:
        reg_GX_VRAMCNT_G = 0x89;
    case 32:
        reg_GX_VRAMCNT_F = 0x81;
        break;
    case 64:
        reg_GX_VRAMCNT_G = 0x81;
        break;
    }
    GX_VRAMCNT_SetLCDC_(gVramBankMasks.mUnk_00);
}

void GX_SetBankForOBJ(s32 obj) {
    gVramBankMasks.mUnk_00 = ~obj & (gVramBankMasks.mUnk_00 | gVramBankMasks.mUnk_04);
    gVramBankMasks.mUnk_04 = obj;
    switch (obj) {
        case 0:
            break;
        case 0x40:
            reg_GX_VRAMCNT_G = 0x82;
            break;
        case 3:
            reg_GX_VRAMCNT_B = 0x8a;
        case 1:
            reg_GX_VRAMCNT_A = 0x82;
            break;
        case 2:
            reg_GX_VRAMCNT_B = 0x82;
            break;
        case 0x70:
            reg_GX_VRAMCNT_G = 0x9a;
        case 0x30:
            reg_GX_VRAMCNT_F = 0x92;
        case 0x10:
            reg_GX_VRAMCNT_E = 0x82;
            break;
        case 0x50:
            reg_GX_VRAMCNT_G = 0x92;
            reg_GX_VRAMCNT_E = 0x82;
            break;
        case 0x60:
            reg_GX_VRAMCNT_G = 0x8a;
        case 0x20:
            reg_GX_VRAMCNT_F = 0x82;
            break;
    }
    GX_VRAMCNT_SetLCDC_(gVramBankMasks.mUnk_00);
}

void GX_SetBankForBGExtPltt(s32 bgExtPltt) {
    gVramBankMasks.mUnk_00 = ~bgExtPltt & (gVramBankMasks.mUnk_00 | gVramBankMasks.mUnk_0e);
    gVramBankMasks.mUnk_0e = bgExtPltt;
    switch (bgExtPltt) {
        case 0:
            reg_GX_DISPCNT &= ~0x40000000;
            break;
        case 0x10:
            reg_GX_DISPCNT |= 0x40000000;
            reg_GX_VRAMCNT_E = 0x84;
            break;
        case 0x40:
            reg_GX_DISPCNT |= 0x40000000;
            reg_GX_VRAMCNT_G = 0x8c;
            break;
        case 0x60:
            reg_GX_VRAMCNT_G = 0x8c;
        case 0x20:
            reg_GX_VRAMCNT_F = 0x84;
            reg_GX_DISPCNT |= 0x40000000;
            break;
    }
    GX_VRAMCNT_SetLCDC_(gVramBankMasks.mUnk_00);
}

void GX_SetBankForOBJExtPltt(s32 objExtPltt) {
    gVramBankMasks.mUnk_00 = ~objExtPltt & (gVramBankMasks.mUnk_00 | gVramBankMasks.mUnk_10);
    gVramBankMasks.mUnk_10 = objExtPltt;
    switch (objExtPltt) {
        case 0x20:
            reg_GX_DISPCNT |= 0x80000000;
            reg_GX_VRAMCNT_F = 0x85;
            break;
        case 0x40:
            reg_GX_DISPCNT |= 0x80000000;
            reg_GX_VRAMCNT_G = 0x85;
            break;
        case 0:
            reg_GX_DISPCNT &= ~0x80000000;
            break;
    }
    GX_VRAMCNT_SetLCDC_(gVramBankMasks.mUnk_00);
}

void GX_SetBankForTex(s32 tex) {
    gVramBankMasks.mUnk_00 = ~tex & (gVramBankMasks.mUnk_00 | gVramBankMasks.mUnk_08);
    gVramBankMasks.mUnk_08 = tex;
    if (tex == 0) {
        reg_G3X_DISP3DCNT &= 0xcffe;
    } else {
        reg_G3X_DISP3DCNT = (reg_G3X_DISP3DCNT & ~0x3000) | 1;
        switch (tex) {
            case 5:
                reg_GX_VRAMCNT_A = 0x83;
                reg_GX_VRAMCNT_C = 0x8b;
                break;
            case 9:
                reg_GX_VRAMCNT_A = 0x83;
                reg_GX_VRAMCNT_D = 0x8b;
                break;
            case 10:
                reg_GX_VRAMCNT_B = 0x83;
                reg_GX_VRAMCNT_D = 0x8b;
                break;
            case 11:
                reg_GX_VRAMCNT_A = 0x83;
                reg_GX_VRAMCNT_B = 0x8b;
                reg_GX_VRAMCNT_D = 0x93;
                break;
            case 13:
                reg_GX_VRAMCNT_A = 0x83;
                reg_GX_VRAMCNT_C = 0x8b;
                reg_GX_VRAMCNT_D = 0x93;
                break;
            case 8:
                reg_GX_VRAMCNT_D = 0x83;
                break;
            case 12:
                reg_GX_VRAMCNT_D = 0x8b;
            case 4:
                reg_GX_VRAMCNT_C = 0x83;
                break;
            case 14:
                reg_GX_VRAMCNT_D = 0x93;
            case 6:
                reg_GX_VRAMCNT_C = 0x8b;
            case 2:
                reg_GX_VRAMCNT_B = 0x83;
                break;
            case 15:
                reg_GX_VRAMCNT_D = 0x9b;
            case 7:
                reg_GX_VRAMCNT_C = 0x93;
            case 3:
                reg_GX_VRAMCNT_B = 0x8b;
            case 1:
                reg_GX_VRAMCNT_A = 0x83;
                break;
        }
    }
    GX_VRAMCNT_SetLCDC_(gVramBankMasks.mUnk_00);
}

void GX_SetBankForTexPltt(s32 texPltt) {
    gVramBankMasks.mUnk_00 = ~texPltt & (gVramBankMasks.mUnk_00 | gVramBankMasks.mUnk_0a);
    gVramBankMasks.mUnk_0a = texPltt;
    switch (texPltt) {
        case 0x40:
            reg_GX_VRAMCNT_G = 0x83;
            break;
        case 0x60:
            reg_GX_VRAMCNT_G = 0x8b;
        case 0x20:
            reg_GX_VRAMCNT_F = 0x83;
            break;
        case 0x70:
            reg_GX_VRAMCNT_G = 0x9b;
        case 0x30:
            reg_GX_VRAMCNT_F = 0x93;
        case 0x10:
            reg_GX_VRAMCNT_E = 0x83;
            break;
        case 0:
            break;
    }
    GX_VRAMCNT_SetLCDC_(gVramBankMasks.mUnk_00);
}

void GX_SetBankForLCDC(u32 lcdc) {
    gVramBankMasks.mUnk_00 |= lcdc;
    GX_VRAMCNT_SetLCDC_(lcdc);
}

void GX_SetBankForSubBG(s32 subBg) {
    gVramBankMasks.mUnk_00 = ~subBg & (gVramBankMasks.mUnk_00 | gVramBankMasks.mUnk_12);
    gVramBankMasks.mUnk_12 = subBg;
    switch (subBg) {
        case 0:
            break;
        case 4:
            reg_GX_VRAMCNT_C = 0x84;
            break;
        case 0x180:
            reg_GX_VRAMCNT_I = 0x81;
        case 0x80:
            reg_GX_VRAMCNT_H = 0x81;
            break;
    }
    GX_VRAMCNT_SetLCDC_(gVramBankMasks.mUnk_00);
}

void GX_SetBankForSubOBJ(s32 subObj) {
    gVramBankMasks.mUnk_00 = ~subObj & (gVramBankMasks.mUnk_00 | gVramBankMasks.mUnk_14);
    gVramBankMasks.mUnk_14 = subObj;
    switch (subObj) {
        case 0:
            break;
        case 0x100:
            reg_GX_VRAMCNT_I = 0x82;
            break;
        case 8:
            reg_GX_VRAMCNT_D = 0x84;
            break;
    }
    GX_VRAMCNT_SetLCDC_(gVramBankMasks.mUnk_00);
}

void GX_SetBankForSubBGExtPltt(s32 subBgExtPltt) {
    gVramBankMasks.mUnk_00 = ~subBgExtPltt & (gVramBankMasks.mUnk_00 | gVramBankMasks.mUnk_16);
    gVramBankMasks.mUnk_16 = subBgExtPltt;
    switch (subBgExtPltt) {
        case 0x80:
            reg_GXS_DB_DISPCNT |= 0x40000000;
            reg_GX_VRAMCNT_H = 0x82;
            break;
        case 0:
            reg_GXS_DB_DISPCNT &= ~0x40000000;
            break;
    }
    GX_VRAMCNT_SetLCDC_(gVramBankMasks.mUnk_00);
}

u32 resetBankForX_(u16 *group) {
    u16 r;

    r = *group;
    *group = 0;
    gVramBankMasks.mUnk_00 |= r;
    GX_VRAMCNT_SetLCDC_(r);
    return r;
}
u32 GX_ResetBankForBG(void) {
    return resetBankForX_(&gVramBankMasks.mUnk_02);
}

u32 GX_ResetBankForOBJ(void) {
    return resetBankForX_(&gVramBankMasks.mUnk_04);
}

u32 GX_ResetBankForBGExtPltt(void) {
    reg_GX_DISPCNT &= ~0x40000000;
    return resetBankForX_(&gVramBankMasks.mUnk_0e);
}

u32 GX_ResetBankForOBJExtPltt(void) {
    reg_GX_DISPCNT &= ~0x80000000;
    return resetBankForX_(&gVramBankMasks.mUnk_10);
}

u32 GX_ResetBankForTex(void) {
    return resetBankForX_(&gVramBankMasks.mUnk_08);
}

u32 GX_ResetBankForTexPltt(void) {
    return resetBankForX_(&gVramBankMasks.mUnk_0a);
}

u32 GX_ResetBankForClearImage(void) {
    return resetBankForX_(&gVramBankMasks.mUnk_0c);
}

u32 GX_ResetBankForSubBG(void) {
    return resetBankForX_(&gVramBankMasks.mUnk_12);
}

u32 GX_ResetBankForSubOBJ(void) {
    return resetBankForX_(&gVramBankMasks.mUnk_14);
}

u32 GX_ResetBankForSubBGExtPltt(void) {
    reg_GXS_DB_DISPCNT &= ~0x40000000;
    return resetBankForX_(&gVramBankMasks.mUnk_16);
}

u32 GX_ResetBankForSubOBJExtPltt(void) {
    reg_GXS_DB_DISPCNT &= ~0x80000000;
    return resetBankForX_(&gVramBankMasks.mUnk_18);
}

#ifdef __cplusplus
extern "C"
#endif
void vram_banks_changed(void);  // PORT: core/platform/sys_vram.cpp

u32 disableBankForX_(u16 *group) {
    u32 r;

    r = *group;
    *group = 0;
    if (r & 1) {
        reg_GX_VRAMCNT_A = 0;
    }
    if (r & 2) {
        reg_GX_VRAMCNT_B = 0;
    }
    if (r & 4) {
        reg_GX_VRAMCNT_C = 0;
    }
    if (r & 8) {
        reg_GX_VRAMCNT_D = 0;
    }
    if (r & 0x10) {
        reg_GX_VRAMCNT_E = 0;
    }
    if (r & 0x20) {
        reg_GX_VRAMCNT_F = 0;
    }
    if (r & 0x40) {
        reg_GX_VRAMCNT_G = 0;
    }
    if (r & 0x80) {
        reg_GX_VRAMCNT_H = 0;
    }
    if (r & 0x100) {
        reg_GX_VRAMCNT_I = 0;
    }
    vram_banks_changed();  // PORT
    OSi_UnlockVram(r, gVramLockId);
    return r;
}

u32 GX_DisableBankForBG(void) {
    return disableBankForX_(&gVramBankMasks.mUnk_02);
}

u32 GX_DisableBankForOBJ(void) {
    return disableBankForX_(&gVramBankMasks.mUnk_04);
}

u32 GX_DisableBankForBGExtPltt(void) {
    reg_GX_DISPCNT &= ~0x40000000;
    return disableBankForX_(&gVramBankMasks.mUnk_0e);
}

u32 GX_DisableBankForOBJExtPltt(void) {
    reg_GX_DISPCNT &= ~0x80000000;
    return disableBankForX_(&gVramBankMasks.mUnk_10);
}

u32 GX_DisableBankForTex(void) {
    return disableBankForX_(&gVramBankMasks.mUnk_08);
}

u32 GX_DisableBankForTexPltt(void) {
    return disableBankForX_(&gVramBankMasks.mUnk_0a);
}

u32 GX_DisableBankForClearImage(void) {
    return disableBankForX_(&gVramBankMasks.mUnk_0c);
}

u32 GX_DisableBankForARM7(void) {
    return disableBankForX_(&gVramBankMasks.mUnk_06);
}

u32 GX_DisableBankForLCDC(void) {
    return disableBankForX_(&gVramBankMasks.mUnk_00);
}

u32 GX_DisableBankForSubBG(void) {
    return disableBankForX_(&gVramBankMasks.mUnk_12);
}

u32 GX_DisableBankForSubOBJ(void) {
    return disableBankForX_(&gVramBankMasks.mUnk_14);
}

u32 GX_DisableBankForSubBGExtPltt(void) {
    reg_GXS_DB_DISPCNT &= ~0x40000000;
    return disableBankForX_(&gVramBankMasks.mUnk_16);
}

u32 GX_DisableBankForSubOBJExtPltt(void) {
    reg_GXS_DB_DISPCNT &= ~0x80000000;
    return disableBankForX_(&gVramBankMasks.mUnk_18);
}

u32 GX_GetBankForTex(void) {
    return gVramBankMasks.mUnk_08;
}

u32 GX_GetBankForSubBG(void) {
    return gVramBankMasks.mUnk_12;
}

u32 GX_GetBankForSubOBJ(void) {
    return gVramBankMasks.mUnk_14;
}
