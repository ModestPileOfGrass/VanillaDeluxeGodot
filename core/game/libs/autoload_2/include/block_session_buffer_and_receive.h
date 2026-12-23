#pragma once

#include "types.h"

struct FSFile;
struct Unk02048120;

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Unk0204873c {
    /* 00 */ u32 mUnk_00 : 4;
    /* 00 */ u32 mUnk_0b : 4;
    /* 00 */ u32 mUnk_0c : 24;
    /* 04 */ s32 mUnk_04;
} Unk0204873c;

typedef struct Unk020484b0 {
    /* 00 */ s32 mUnk_00;
    /* 04 */ s32 mUnk_04;
    /* 08 */ u16 mUnk_08;
    /* 0a */ u16 mUnk_0a;
    /* 0c */ u8 mUnk_0c[8];
    /* 14 */ union {
        Unk0204873c mUnk_0a;
        struct {
            u16 mUnk_14;
            s16 mUnk_16;
            s16 mUnk_18;
        } mUnk_0b;
    } mUnk_14;
} Unk020484b0;

void ReallocBlockSessionBuffer(Unk02048120 *a, s32 b);
void ProcessBlockReceiveMessage(Unk020484b0 *a);
void InitBlockSession(u32 a, void (*b)(s32 a), void *(*c)(void *, s32, void *), void *d);
void StartParentBlockSession(u16 a, void (*b)(s32 a), void *(*c)(void *, s32, void *), void *d, s32 e, FSFile *f,
                             s32 g);
void StartChildBlockSession(u16 a, void (*b)(s32 a), void *(*c)(void *, s32, void *), void *d);

#ifdef __cplusplus
}
#endif
