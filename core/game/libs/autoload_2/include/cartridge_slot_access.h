#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Unk020980c0 {
    /* 00 */ u8 mUnk_00[4];
    /* 04 */ u8 mUnk_04[0xa8];
    /* ac */ u32 mUnk_ac;
    /* b0 */ u16 mUnk_b0;
    /* b2 */ u8 mUnk_b2[3];
    /* b5 */ u8 mUnk_b5[3];
    /* b8 */ u8 mUnk_b8[6];
    /* be */ u16 mUnk_be;
} Unk020980c0;

s32 CTRDG_IsExisting(void);
void CTRDGi_InitCommon(void);
void CTRDG_TerminateForPulledOut(void);
void CTRDGi_PulledOutCallback(s32 a, u32 b, s32 c);
void CTRDGi_CallbackForInitModuleInfo(s32 a, u32 b, s32 c);
void CTRDGi_InitModuleInfo(void);
void CTRDG_Init(void);

#ifdef __cplusplus
}
#endif
