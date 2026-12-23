#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

void OSi_FreeCardBus(void);
void OSi_AllocateCardBus(void);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

s32 OS_UnlockCard(u16 lockID);
s32 OS_LockCard(u16 lockID);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

void OSi_FreeCartridgeBus(void);
void OSi_AllocateCartridgeBus(void);

#ifdef __cplusplus
}
#endif

typedef struct OSLockWord OSLockWord;

#ifdef __cplusplus
extern "C" {
#endif

s32 OS_TryLockCartridge(u16 lockID);
s32 OS_UnlockCartridge(u16 lockID);
s32 OSi_DoTryLockByWord(u16 lockID, OSLockWord *lockp, void (*ctrlFuncp)(void), s32 disableFiq);
s32 OS_UnlockByWord(u16 lockID, OSLockWord *lockp, void (*ctrlFuncp)(void));
s32 OSi_DoUnlockByWord(u16 lockID, OSLockWord *lockp, void (*ctrlFuncp)(void), s32 disableFiq);
s32 OS_LockByWord(u16 lockID, OSLockWord *lockp, void (*ctrlFuncp)(void));
s32 OSi_DoLockByWord(u16 a, OSLockWord *b, void (*c)(void), s32 d);
void OS_InitLock(void);

#ifdef __cplusplus
}
#endif
