#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

// Whole number to fixed-point and back (12 fraction bits).
#define INT_TO_Q12(x) ((x) << 12)

typedef enum { BGMODE_ID_0, BGMODE_ID_1, BGMODE_ID_2, BGMODE_ID_3, BGMODE_ID_4, BGMODE_ID_5, BGMODE_ID_6 } GXBGMode;

void GX_VRAMCNT_SetLCDC_(u32 lcdc);
void *G2S_GetBG3CharPtr(void);
void *G2_GetBG3CharPtr(void);
void *G2S_GetBG2CharPtr(void);
void *G2_GetBG2CharPtr(void);
void *G2S_GetBG1CharPtr(void);
void *G2_GetBG1CharPtr(void);
void *G2S_GetBG0CharPtr(void);
void *G2_GetBG0CharPtr(void);
void *G2S_GetBG3ScrPtr(void);
void *G2_GetBG3ScrPtr(void);
void *G2S_GetBG2ScrPtr(void);
void *G2_GetBG2ScrPtr(void);
void *G2S_GetBG1ScrPtr(void);
void *G2_GetBG1ScrPtr(void);
void *G2S_GetBG0ScrPtr(void);
void *G2_GetBG0ScrPtr(void);
void G2x_SetBlendBrightness_(vu16 *reg, u32 plane, s32 brightness);
void G2x_SetBlendAlpha_(vu16 *reg, u32 plane1, int plane2, u32 ev1, int ev2);
void G2x_SetBGyAffine_(vu16 *reg, const s32 *mtx, s32 centerX, s32 centerY, s32 x1, s32 y1);
void G3_MultMtx33(const void *mtx);
void G3_MultMtx43(const void *mtx);
void G3_LoadMtx43(const void *mtx);

#ifdef __cplusplus
}
#endif
