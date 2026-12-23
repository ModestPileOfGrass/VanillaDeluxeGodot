#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Unk0207fec0 {
    /* 00 */ struct Unk0207fec0 *mUnk_00;
    /* 04 */ u32 mUnk_04;
    /* 08 */ u32 mUnk_08;
} Unk0207fec0;

extern Unk0207fec0 *gGlobalDestructorChain;
extern void (*gAbortFunc)(void);

BOOL MatchEncodedTypeStrings(const u8 *a, const u8 *b, u32 *c);
void __register_global_object(u32 a, u32 b, Unk0207fec0 *c);
void CTRDG_EraseAgbFlashChip(void);

#ifdef __cplusplus
}
#endif
