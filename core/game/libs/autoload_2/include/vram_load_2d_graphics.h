#pragma once

#include "types.h"

typedef struct MtxFx44 MtxFx44;

#ifdef __cplusplus
extern "C" {
#endif

void LoadOrWriteMatrix44(s32 a, s32 b, s32 c, s32 d, s32 e, s32 f, s32 g, MtxFx44 *h);
void GXS_EndLoadBGExtPltt(void);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*MIDmaCallback)(void *arg);

void GXS_LoadBGExtPltt(const void *src, u32 offset, u32 size);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

void GXS_BeginLoadBGExtPltt(void);
void GX_EndLoadOBJExtPltt(void);
void GX_LoadOBJExtPltt(const void *src, u32 offset, u32 size);
void GX_BeginLoadOBJExtPltt(void);
void GX_EndLoadBGExtPltt(void);
void GX_LoadBGExtPltt(const void *src, u32 offset, u32 size);
void GX_BeginLoadBGExtPltt(void);
void GX_LoadBG1Char(const void *src, u32 offset, u32 size);
void GXS_LoadBG0Char(const void *src, u32 offset, u32 size);
void GXS_LoadBG3Scr(const void *src, u32 offset, u32 size);
void GX_LoadBG3Scr(const void *src, u32 offset, u32 size);
void GXS_LoadBG2Scr(const void *src, u32 offset, u32 size);
void GX_LoadBG2Scr(const void *src, u32 offset, u32 size);
void GX_LoadBG1Scr(const void *src, u32 offset, u32 size);
void GXS_LoadBG0Scr(const void *src, u32 offset, u32 size);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

void GXS_LoadOBJ(const void *src, u32 offset, u32 size);
void GXS_LoadOAM(const void *src, u32 offset, u32 size);
void GX_LoadOAM(const void *src, u32 offset, u32 size);
void GXS_LoadOBJPltt(const void *src, u32 offset, u32 size);
void GX_LoadOBJPltt(const void *src, u32 offset, u32 size);
void GXS_LoadBGPltt(const void *src, u32 offset, u32 size);
void GX_LoadBGPltt(const void *src, u32 offset, u32 size);

#ifdef __cplusplus
}
#endif
