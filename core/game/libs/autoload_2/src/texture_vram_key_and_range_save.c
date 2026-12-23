#include "texture_vram_key_and_range_save.h"
#include "font_file_parse.h"
#include "archive_memory_load.h"

#include "main/halt_with_registers.h"

#include "autoload_3/texture_and_palette_vram_manager_state.h"
#include "linked_list_ops.h"
extern u32 (*gAllocTextureVramKeyFunc)(u32, u32);
extern u32 (*gAllocPaletteVramKeyFunc)(u32, u32, u32);

u32 (*gAllocTextureVramKeyFunc)(u32, u32) = (u32(*)(u32, u32)) NopAlwaysZeroAllocTexVramKey;
s32 (*NNS_GfdDefaultFuncFreeTexVram)(void) = NopAlwaysMinusOneFreeTexVramKey;
s32 (*NNS_GfdDefaultFuncFreePlttVram)(void) = NopAlwaysMinusOneFreePlttVramKey;
u32 (*gAllocPaletteVramKeyFunc)(u32, u32, u32) = (u32(*)(u32, u32, u32)) NopAlwaysZeroAllocPlttVramKey;
Unk02056c7cA *tex4x4SearchArray_[2] = {&vramRegions_[0], &vramRegions_[3]};
Unk02056c7cA *texNrmSearchArray_[5] = {&vramRegions_[4], &vramRegions_[3], &vramRegions_[0],
                                  &vramRegions_[2], &vramRegions_[1]};
Unk02056c7cA vramRegions_[5] = {{-1, -1, 0, 0, 0, -1, 0},
                                     {-1, -1, 0, 1, 1, -1, 0x20000},
                                     {-1, -1, 0, 1, 2, -1, 0x30000},
                                     {-1, -1, 0, 0, 3, -1, 0x40000},
                                     {-1, -1, 0, 0, 4, -1, 0x60000}};
static inline BOOL func_02057520_inline1(NNSiFndArchiveHeader *a, u32 s) {
    if (a != 0 && a->mSignature == s) {
        return 1;
    }
    return 0;
}
static inline BOOL func_02057520_inline2(NNSiFndArchiveHeader *a, u32 s) {
    if (a != 0 && a->mVersion >= s) {
        return 1;
    }
    return 0;
}
static inline BOOL func_02057520_inline3(NNSiFndArchiveHeader *a, u32 s, u32 v) {
    BOOL r;
    if (a != 0) {
        r = func_02057520_inline1(a, s) ? 1 : 0;
        if (r) {
            r = func_02057520_inline2(a, v) ? 1 : 0;
        }
    } else {
        r = 0;
    }
    return r;
}
u32 NNSi_G2dGetUnpackedFont(NNSiFndArchiveHeader *file, NNSG2dFont *fontOut) {
    u32 c;
    NNSG2dBinaryBlockHeader *d;

    if (func_02057520_inline3(file, 0x4e465452, 0x100)) {
        c = 0;
    } else if (func_02057520_inline3(file, 0x4e465452, 1)) {
        c = 1;
    } else {
        HaltWithRegisters();
    }
    NNSi_G2dUnpackNFT(file);
    d = FindPartByTag(file, 0x46494e46);
    if (d == 0) {
        fontOut->mUnk_00 = 0;
        return 0;
    }
    fontOut->mUnk_00 = (Unk02057268B *) (d + 1);
    if (c != 0) {
        fontOut->mUnk_00->mUnk_07 = fontOut->mUnk_00->mUnk_06;
        fontOut->mUnk_00->mUnk_06 = 0;
    }
    return c + 1;
}

void NNSi_G2dUnpackNFT(NNSiFndArchiveHeader *file) {
    NNSG2dBinaryBlockHeader *b;
    Unk02057430A *c;
    s32 d;
    s32 e;

    b = PTR_AT(NNSG2dBinaryBlockHeader, file, file->mHeaderSize);
    e = file->mDataBlocks;
    d = 0;
    if (e <= 0) {
        return;
    }
    do {
        switch (b->mUnk_00) {
        case 0x46494e46:
            c = (Unk02057430A *) (b + 1);
            c->mUnk_08 += (u32) file;
            if (c->mUnk_0c != 0) {
                c->mUnk_0c += (u32) file;
            }
            if (c->mUnk_10 != 0) {
                c->mUnk_10 += (u32) file;
            }
            break;
        case 0x43574448:
            c = (Unk02057430A *) (b + 1);
            if (c->mUnk_04 != 0) {
                c->mUnk_04 += (u32) file;
            }
            break;
        case 0x434d4150:
            c = (Unk02057430A *) (b + 1);
            if (c->mUnk_08 != 0) {
                c->mUnk_08 += (u32) file;
            }
            break;
        case 0x43474c50:
            break;
        }
        b = PTR_AT(NNSG2dBinaryBlockHeader, b, b->mUnk_04);
        d++;
    } while (d < file->mDataBlocks);
}

u16 GetGlyphIndex(NNSG2dFontCodeMap *pMap, u32 code) {
    u16 c;

    c = 0xffff;
    switch (pMap->mMappingMethod) {
        case 0:
            c = pMap->mMapInfo + (code - pMap->mCcodeBegin);
            break;
        case 1:
            c = (&pMap->mMapInfo)[code - pMap->mCcodeBegin];
            break;
        case 2: {
            Unk0205735cB *q;
            Unk0205735cA *d;
            Unk0205735cA *e;
            Unk0205735cA *f;
            q = (Unk0205735cB *) &pMap->mMapInfo;
            d = q->mUnk_02;
            e = &q->mUnk_02[q->mUnk_00 - 1];
            while (d <= e) {
                f = d + (e - d) / 2;
                if (f->mUnk_00 < code) {
                    d = f + 1;
                } else if (code < f->mUnk_00) {
                    e = f - 1;
                } else {
                    c = f->mUnk_02;
                    break;
                }
            }
            break;
        }
    }
    return c;
}

void NNS_G2dFontInitUTF16(NNSG2dFont *pFont, void *pNftrFile) {
    pFont->mUnk_08 = NNSi_G2dGetUnpackedFont(pNftrFile, pFont) - 1;
    pFont->mWidthEntrySize = pFont->mUnk_08 != 0 ? 2 : 3;
    pFont->mUnk_04 = NNSi_G2dSplitCharUTF16;
}

u16 NNS_G2dFontFindGlyphIndex(NNSG2dFont *pFont, u32 code) {
    NNSG2dFontCodeMap *c;

    c = pFont->mUnk_00->mUnk_10;
    while (c != 0) {
        if (c->mCcodeBegin <= code && code <= c->mCcodeEnd) {
            return GetGlyphIndex(c, code);
        }
        c = c->mNext;
    }
    return 0xffff;
}

void *NNS_G2dFontGetCharWidthsFromIndex(NNSG2dFont *pFont, u32 idx) {
    Unk02057268C *d;
    Unk02057268B *c;

    c = pFont->mUnk_00;
    d = c->mUnk_0c;
    while (d != 0) {
        if (d->mUnk_00 <= idx && idx <= d->mUnk_02) {
            return (u8 *) (d + 1) + pFont->mWidthEntrySize * (idx - d->mUnk_00);
        }
        d = d->mUnk_04;
    }
    return &c->mUnk_04;
}

NNSG2dBinaryBlockHeader *FindPartByTag(NNSiFndArchiveHeader *a, u32 b) {
    NNSG2dBinaryBlockHeader *c;
    u16 e;
    u16 d;

    c = PTR_AT(NNSG2dBinaryBlockHeader, a, a->mHeaderSize);
    d = a->mDataBlocks;
    e = 0;
    while (e < d) {
        if (c->mUnk_00 == b) {
            return c;
        }
        e++;
        c = PTR_AT(NNSG2dBinaryBlockHeader, c, c->mUnk_04);
    }
    return 0;
}

void NNS_GfdInitFrmPlttVramManager(u32 szByte, u32 useAsDefault) {
    s_managerState_.mSzTotal = szByte;
    NNS_GfdResetFrmPlttVramState();
    if (useAsDefault != 0) {
        gAllocPaletteVramKeyFunc = NNS_GfdAllocFrmPlttVram;
        NNS_GfdDefaultFuncFreePlttVram = NNS_GfdFreeFrmPlttVram;
    }
}

static inline BOOL func_0205708c_inline(u32 a, u32 b, u32 *d) {
    u32 j;
    s32 f;
    s32 g;
    u32 e;
    e = s_managerState_.mLoAddr;
    if (b != 0) {
        g = (8 - (e & 7)) & 7;
    } else {
        g = (16 - (e & 15)) & 15;
    }
    f = a + g;
    if (s_managerState_.mHiAddr - e >= f) {
        j = e + f;
        if (b != 0 && j > 0x10000) {
            return 0;
        }
        s_managerState_.mLoAddr += f;
        *d = e + g;
        return 1;
    }
    return 0;
}

static inline BOOL func_0205708c_inline2(u32 a, u32 b, u32 *d) {
    u32 i;
    s32 g;
    s32 f;
    u32 e;
    e = s_managerState_.mHiAddr;
    if (e >= a) {
        i = e - a;
        if (b != 0) {
            g = i & 7;
        } else {
            g = i & 15;
        }
        f = a + g;
        if (e - s_managerState_.mLoAddr >= f) {
            if (b != 0 && e > 0x10000) {
                return 0;
            }
            s_managerState_.mHiAddr -= f;
            *d = s_managerState_.mHiAddr;
            return 1;
        }
    }
    return 0;
}

u32 NNS_GfdAllocFrmPlttVram(u32 szByte, u32 bPltt4, u32 allocFrom) {
    BOOL h;
    u32 d = 0;
    if (szByte == 0) {
        szByte = 8;
    } else {
        szByte = (szByte + 7) & ~7;
    }
    if (szByte >= 0x7fff8) {
        return 0;
    }
    if (allocFrom == 1) {
        h = func_0205708c_inline(szByte, bPltt4, &d);
    } else {
        h = func_0205708c_inline2(szByte, bPltt4, &d);
    }
    if (h) {
        return ((szByte >> 3) << 16) | ((d >> 3) & 0xffff);
    }
    return 0;
}

s32 NNS_GfdFreeFrmPlttVram(void) {
    return 0;
}

void NNS_GfdGetFrmPlttVramState(u32 *a) {
    a[0] = s_managerState_.mLoAddr;
    a[1] = s_managerState_.mHiAddr;
}

void NNS_GfdSetFrmPlttVramState(u32 *a) {
    s_managerState_.mLoAddr = a[0];
    s_managerState_.mHiAddr = a[1];
}

void NNS_GfdResetFrmPlttVramState(void) {
    s_managerState_.mLoAddr = 0;
    s_managerState_.mHiAddr = s_managerState_.mSzTotal;
}

void NNSi_GfdSetTexNrmSearchArray(u32 idx1st, u32 idx2nd, u32 idx3rd, u32 idx4th, u32 idx5th) {
    texNrmSearchArray_[0] = &vramRegions_[idx1st];
    texNrmSearchArray_[1] = &vramRegions_[idx2nd];
    texNrmSearchArray_[2] = &vramRegions_[idx3rd];
    texNrmSearchArray_[3] = &vramRegions_[idx4th];
    texNrmSearchArray_[4] = &vramRegions_[idx5th];
}

void NNS_GfdInitFrmTexVramManager(u32 numBanks, u32 useAsDefault) {
    if (numBanks <= 2) {
        NNSi_GfdSetTexNrmSearchArray(4, 3, 2, 0, 1);
    } else {
        NNSi_GfdSetTexNrmSearchArray(4, 3, 0, 2, 1);
    }
    frmExVramMan_ = numBanks;
    NNS_GfdResetFrmTexVramState();
    if (useAsDefault != 0) {
        gAllocTextureVramKeyFunc = NNS_GfdAllocFrmTexVram;
        NNS_GfdDefaultFuncFreeTexVram = NopAlwaysZeroFreeTexVramKey;
    }
}

void NNS_GfdResetFrmTexVramState(void) {
    u32 a;
    s32 b;

    a = frmExVramMan_;
    if (a > 1) {
        a++;
    }
    for (b = 0; b < 5; b++) {
        if (b < (s32) a) {
            vramRegions_[b].mUnk_08 = 1;
        } else {
            vramRegions_[b].mUnk_08 = 0;
        }
        if (vramRegions_[b].mUnk_0c != 0) {
            vramRegions_[b].mUnk_00 = 0;
            vramRegions_[b].mUnk_04 = 0x10000;
        } else {
            vramRegions_[b].mUnk_00 = 0;
            vramRegions_[b].mUnk_04 = 0x20000;
        }
    }
}

static inline BOOL func_02056d3c_inline(u32 *i, u32 c, u32 d) {
    s32 e;
    u32 a;
    volatile Unk02056c7cA *f;
    volatile Unk02056c7cA *g;

    for (e = 0; e < 2; e++) {
        f = tex4x4SearchArray_[e];
        if (f->mUnk_08 == 0) {
            continue;
        }
        if (f->mUnk_04 - f->mUnk_00 < c) {
            continue;
        }
        switch (f->mUnk_10) {
            case 0:
                g = &vramRegions_[1];
                break;

            case 3:
                g = &vramRegions_[2];
                break;

            default:
                g = 0;
                break;
        }

        if (g->mUnk_08 == 0) {
            continue;
        }
        if (g->mUnk_04 - g->mUnk_00 < d) {
            continue;
        }
        a = f->mUnk_00;
        f->mUnk_00 = a + c;
        g->mUnk_00 += d;
        *i = a + f->mUnk_14;
        return TRUE;
    }
    return FALSE;
}

static inline BOOL func_02056d3c_inline2(u32 *i, u32 c) {
    s32 e;
    volatile Unk02056c7cA *f;

    for (e = 0; e < 5; e++) {
        f = texNrmSearchArray_[e];
        if (f->mUnk_08 == 0) {
            continue;
        }
        if (f->mUnk_04 - f->mUnk_00 < c) {
            continue;
        }
        f->mUnk_04 -= c;
        *i = f->mUnk_04 + f->mUnk_14;
        return TRUE;
    }
    return FALSE;
}

u32 NNS_GfdAllocFrmTexVram(u32 a, u32 b) {
    u32 i;
    u32 c;

    if (a == 0) {
        c = 16;
    } else {
        u32 j = 15;
        j += a;
        c = j & ~15;
    }
    if (c >= 524272) {
        return 0;
    }
    if (b != 0) {
        a = func_02056d3c_inline(&i, c, c >> 1);
    } else {
        a = func_02056d3c_inline2(&i, c);
    }
    if (a) {
        return i >> 3 & 0xffff | c >> 4 << 16 | b << 31;
    }
    return 0;
}

s32 NopAlwaysZeroFreeTexVramKey(void) {
    return 0;
}

void SaveFrmTexVramRanges(u32 *a) {
    s32 b;

    for (b = 0; b < 5; b++) {
        a[b * 2] = vramRegions_[b].mUnk_00;
        a[b * 2 + 1] = vramRegions_[b].mUnk_04;
    }
}

void RestoreFrmTexVramRanges(u32 *a) {
    s32 b;

    for (b = 0; b < 5; b++) {
        vramRegions_[b].mUnk_00 = a[b * 2];
        vramRegions_[b].mUnk_04 = a[b * 2 + 1];
    }
}

s32 NopAlwaysZeroAllocPlttVramKey(void) {
    return 0;
}

s32 NopAlwaysMinusOneFreePlttVramKey(void) {
    return -1;
}

s32 NopAlwaysZeroAllocTexVramKey(void) {
    return 0;
}

s32 NopAlwaysMinusOneFreeTexVramKey(void) {
    return -1;
}
