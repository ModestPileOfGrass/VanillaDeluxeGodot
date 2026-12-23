#pragma once

#include "types.h"
#include "wireless_system_commands.h"

#ifdef __cplusplus
extern "C" {
#endif

void OS_Init(void);
void *OS_AllocFromArenaLo(OSArenaId id, u32 size, u32 align);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

void OS_SetArenaLo(OSArenaId id, void *newLo);
void OS_SetArenaHi(OSArenaId id, void *newHi);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

void *OS_GetInitArenaLo(u32 id);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

void *OS_GetInitArenaHi(s32 id);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

void *OS_GetArenaLo(OSArenaId id);
void *OS_GetArenaHi(OSArenaId id);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

void OS_InitArenaEx(void);
void OS_InitArena(void);

#ifdef __cplusplus
}
#endif
