#pragma once

#include "types.h"

extern const s32 gRankRowLayoutYByCount[];

struct RankRow {
    /* 00 */ s32 mValue;
    /* 04 */ s32 mUnk_04;
    /* 08 */ s32 mUnk_08;
    /* 0c */ s32 mSecondValue;
    /* 10 */ u16 mPosX;
    /* 12 */ u16 mPosY;
    /* 14 */ u8 mUnk_14;
    /* 15 */ u8 mIsShown;
    /* 16 */ u8 pad_16[0x1];
    /* 17 */ u8 mRank;
    /* 18 */ s8 mDrawMode;
    /* 19 */ u8 mGlyphBase;
    /* 1a */ s8 mDrawArg;
    /* 1b */ u8 mAlignment;
    /* 1c */ u8 mHasSecondValue;
    /* 1d */ u8 pad_1d[0x3];
};
