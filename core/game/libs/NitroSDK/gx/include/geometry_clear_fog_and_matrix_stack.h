#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

void G3X_SetClearColor(u32 rgb, u32 alpha, u16 depth, u32 polygonID, s32 fog);
void G3X_SetToonTable(const u16 *toonTable);
void G3X_SetFogTable(const void *fogTable);
s32 G3X_GetVectorMtx(void *dest);
s32 G3X_GetClipMtx(void *dest);
void G3X_SetFog(s32 enable, u32 fogMode, u32 fogSlope, u32 fogOffset);
void G3X_ResetMtxStack(void);
void G3X_InitMtxStack(void);
void G3X_ClearFifo(void);
void G3X_Reset(void);
void G3X_Init(void);

#ifdef __cplusplus
}
#endif
