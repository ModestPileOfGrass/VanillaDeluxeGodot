#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

u32 GX_GetBankForSubOBJ(void);
u32 GX_GetBankForSubBG(void);
u32 GX_GetBankForTex(void);
u32 GX_DisableBankForSubOBJExtPltt(void);
u32 GX_DisableBankForSubBGExtPltt(void);
u32 GX_DisableBankForSubOBJ(void);
u32 GX_DisableBankForSubBG(void);
u32 GX_DisableBankForLCDC(void);
u32 GX_DisableBankForARM7(void);
u32 GX_DisableBankForClearImage(void);
u32 GX_DisableBankForTexPltt(void);
u32 GX_DisableBankForTex(void);
u32 GX_DisableBankForOBJExtPltt(void);
u32 GX_DisableBankForBGExtPltt(void);
u32 GX_DisableBankForOBJ(void);
u32 GX_DisableBankForBG(void);
u32 disableBankForX_(u16 *group);
u32 GX_ResetBankForSubOBJExtPltt(void);
u32 GX_ResetBankForSubBGExtPltt(void);
u32 GX_ResetBankForSubOBJ(void);
u32 GX_ResetBankForSubBG(void);
u32 GX_ResetBankForClearImage(void);
u32 GX_ResetBankForTexPltt(void);
u32 GX_ResetBankForTex(void);
u32 GX_ResetBankForOBJExtPltt(void);
u32 GX_ResetBankForBGExtPltt(void);
u32 GX_ResetBankForOBJ(void);
u32 GX_ResetBankForBG(void);
u32 resetBankForX_(u16 *group);
void GX_SetBankForSubBGExtPltt(s32 subBgExtPltt);
void GX_SetBankForSubOBJ(s32 subObj);
void GX_SetBankForSubBG(s32 subBg);
void GX_SetBankForLCDC(u32 lcdc);
void GX_SetBankForTexPltt(s32 texPltt);
void GX_SetBankForTex(s32 tex);
void GX_SetBankForOBJExtPltt(s32 objExtPltt);
void GX_SetBankForBGExtPltt(s32 bgExtPltt);
void GX_SetBankForOBJ(s32 obj);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

void GX_SetBankForBG(s32 bg);

#ifdef __cplusplus
}
#endif
