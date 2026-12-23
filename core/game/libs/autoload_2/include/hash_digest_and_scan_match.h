#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Unk0207ce20 {
    /* 00 */ u8 mUnk_00[0x3c];
    /* 3c */ u16 mUnk_3c;
    /* 3e */ u8 mUnk_3e[6];
    /* 44 */ s32 mUnk_44;
    /* 48 */ u8 mUnk_48[8];
    /* 50 */ u8 mUnk_50[8];
} Unk0207ce20;

void ComputeHashDigest(void *digest, const void *source, u32 size);
s32 IsScanGameInfoMatch(Unk0207ce20 *a);

#ifdef __cplusplus
}
#endif
