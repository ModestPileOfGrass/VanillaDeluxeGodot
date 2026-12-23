// Video memory banks. hw_vram has one fixed place for every address of the DS: the windows of the backgrounds and sprites
// and, behind them, the banks as the CPU sees them. On the DS a window shows whatever bank is mapped there, and a bank
// takes its contents along. So when the game changes a mapping, the contents are moved between the two places.
#include "platform.h"
#include "types.h"

extern "C" {
void *memcpy(void *dst, const void *src, __SIZE_TYPE__ size);

struct VramWindow {
    u32 mPlace, mSize;  // offset in hw_vram, 0 bytes = not in a window (CPU, textures, palettes, second CPU, off)
};
static u8 sControl[9];  // the mappings at the last call

static const u32 kHome[9] = {0x800000, 0x820000, 0x840000, 0x860000, 0x880000, 0x890000, 0x894000, 0x898000, 0x8a0000};
static u32 control_of(u32 bank) { return hw_io[0x240 + bank + (bank >= 7)]; }  // 0x247 belongs to the work memory

static VramWindow window_of(u32 bank, u32 control) {
    VramWindow w = {0, 0};
    u32 use = control & 7, slot = control >> 3 & 3;
    if ((control & 0x80) == 0) return w;
    if (bank < 4) {  // A to D, 128 KB
        if (bank < 2) use &= 3;
        if (use == 1) w.mPlace = slot * 0x20000;
        else if (use == 2 && bank < 2) w.mPlace = 0x400000 + (slot & 1) * 0x20000;
        else if (use == 4) w.mPlace = bank == 2 ? 0x200000 : 0x600000;
        else return w;
        w.mSize = 0x20000;
    } else if (bank < 7) {  // E 64 KB, F and G 16 KB
        if (use != 1 && use != 2) return w;
        w.mPlace = use == 1 ? 0 : 0x400000;
        if (bank != 4) w.mPlace += (slot & 1) * 0x4000 + (slot >> 1) * 0x10000;
        w.mSize = bank == 4 ? 0x10000 : 0x4000;
    } else {  // H 32 KB, I 16 KB
        use &= 3;
        if (use == 1) w.mPlace = bank == 7 ? 0x200000 : 0x208000;
        else if (use == 2 && bank == 8) w.mPlace = 0x600000;
        else return w;
        w.mSize = bank == 7 ? 0x8000 : 0x4000;
    }
    return w;
}

// The SDK's functions call this after they wrote the bank registers.
void vram_banks_changed(void) {
    for (u32 i = 0; i < 9; i++) {
        if (sControl[i] == control_of(i)) continue;
        VramWindow w = window_of(i, sControl[i]);
        if (w.mSize != 0) memcpy(hw_vram + kHome[i], hw_vram + w.mPlace, w.mSize);
    }
    for (u32 i = 0; i < 9; i++) {
        if (sControl[i] == control_of(i)) continue;
        sControl[i] = control_of(i);
        VramWindow w = window_of(i, sControl[i]);
        if (w.mSize != 0) memcpy(hw_vram + w.mPlace, hw_vram + kHome[i], w.mSize);
    }
}

void vram_reset(void) {
    for (u32 i = 0; i < 9; i++) sControl[i] = 0;
}

}  // extern "C"
