#pragma once

#include "types.h"

typedef struct NNSiFndArchiveHeader NNSiFndArchiveHeader;

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Unk02056c7cA {
    /* 00 */ u32 mUnk_00;
    /* 04 */ u32 mUnk_04;
    /* 08 */ u32 mUnk_08;
    /* 0c */ u32 mUnk_0c;
    /* 10 */ u16 mUnk_10;
    /* 12 */ s16 mUnk_12;
    /* 14 */ u32 mUnk_14;
} Unk02056c7cA;

extern s32 (*NNS_GfdDefaultFuncFreeTexVram)(void);
extern Unk02056c7cA vramRegions_[5];
extern s32 (*NNS_GfdDefaultFuncFreePlttVram)(void);

typedef struct NNSGfdFrmPlttVramManager {
    /* 00 */ u32 mLoAddr;
    /* 04 */ u32 mHiAddr;
    /* 08 */ u32 mSzTotal;
} NNSGfdFrmPlttVramManager;

typedef struct NNSG2dBinaryBlockHeader {
    /* 00 */ u32 mUnk_00;
    /* 04 */ u32 mUnk_04;
} NNSG2dBinaryBlockHeader;

typedef struct Unk02057268C {
    /* 00 */ u16 mUnk_00;
    /* 02 */ u16 mUnk_02;
    /* 04 */ struct Unk02057268C *mUnk_04;
} Unk02057268C;

typedef struct Unk0205735cA {
    /* 00 */ u16 mUnk_00;
    /* 02 */ u16 mUnk_02;
} Unk0205735cA;

typedef struct Unk0205735cB {
    /* 00 */ u16 mUnk_00;
    /* 02 */ Unk0205735cA mUnk_02[1];
} Unk0205735cB;

typedef struct NNSG2dFontCodeMap {
    /* 00 */ u16 mCcodeBegin;
    /* 02 */ u16 mCcodeEnd;
    /* 04 */ u16 mMappingMethod;
    /* 08 */ struct NNSG2dFontCodeMap *mNext;
    /* 0c */ u16 mMapInfo;
} NNSG2dFontCodeMap;

typedef struct Unk02057268B {
    /* 00 */ u8 pad_00[2];
    /* 02 */ u16 mUnk_02;
    /* 04 */ u16 mUnk_04;
    /* 06 */ s8 mUnk_06;
    /* 07 */ u8 mUnk_07;
    /* 08 */ struct GlyphBitmapInfo *mUnk_08;
    /* 0c */ Unk02057268C *mUnk_0c;
    /* 10 */ NNSG2dFontCodeMap *mUnk_10;
} Unk02057268B;

typedef struct NNSG2dFont {
    /* 00 */ Unk02057268B *mUnk_00;
    /* 04 */ u16 (*mUnk_04)(u16 **);
    /* 08 */ u16 mUnk_08;
    /* 0a */ u16 mWidthEntrySize;
} NNSG2dFont;

typedef struct Unk02057430A {
    /* 00 */ u32 mUnk_00;
    /* 04 */ u32 mUnk_04;
    /* 08 */ u32 mUnk_08;
    /* 0c */ u32 mUnk_0c;
    /* 10 */ u32 mUnk_10;
} Unk02057430A;

s32 NopAlwaysMinusOneFreeTexVramKey(void);
s32 NopAlwaysZeroAllocTexVramKey(void);
s32 NopAlwaysMinusOneFreePlttVramKey(void);
s32 NopAlwaysZeroAllocPlttVramKey(void);
void RestoreFrmTexVramRanges(u32 *a);
void SaveFrmTexVramRanges(u32 *a);
s32 NopAlwaysZeroFreeTexVramKey(void);
u32 NNS_GfdAllocFrmTexVram(u32 a, u32 b);
void NNS_GfdResetFrmTexVramState(void);
void NNS_GfdInitFrmTexVramManager(u32 numBanks, u32 useAsDefault);
void NNSi_GfdSetTexNrmSearchArray(u32 idx1st, u32 idx2nd, u32 idx3rd, u32 idx4th, u32 idx5th);
void NNS_GfdResetFrmPlttVramState(void);
void NNS_GfdSetFrmPlttVramState(u32 *a);
void NNS_GfdGetFrmPlttVramState(u32 *a);
s32 NNS_GfdFreeFrmPlttVram(void);
u32 NNS_GfdAllocFrmPlttVram(u32 szByte, u32 bPltt4, u32 allocFrom);
void NNS_GfdInitFrmPlttVramManager(u32 szByte, u32 useAsDefault);
NNSG2dBinaryBlockHeader *FindPartByTag(NNSiFndArchiveHeader *a, u32 b);
void *NNS_G2dFontGetCharWidthsFromIndex(NNSG2dFont *pFont, u32 idx);
u16 NNS_G2dFontFindGlyphIndex(NNSG2dFont *pFont, u32 code);
void NNS_G2dFontInitUTF16(NNSG2dFont *pFont, void *pNftrFile);
u16 GetGlyphIndex(NNSG2dFontCodeMap *pMap, u32 code);
void NNSi_G2dUnpackNFT(NNSiFndArchiveHeader *file);
u32 NNSi_G2dGetUnpackedFont(NNSiFndArchiveHeader *file, NNSG2dFont *fontOut);

#ifdef __cplusplus
}
#endif
