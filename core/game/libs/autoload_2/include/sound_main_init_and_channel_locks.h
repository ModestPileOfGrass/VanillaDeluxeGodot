#pragma once

#include "types.h"

typedef struct NNSSndSeqPlayer NNSSndSeqPlayer;
typedef struct Unk0205d6e4B Unk0205d6e4B;

#ifdef __cplusplus
extern "C" {
#endif

void BeginSleep(void *arg);
void NNS_SndMain(void);
void NNS_SndInit(void);
void NNSi_SndInitResourceMgr(void);
void NNS_SndFreeAlarm(s32 alarm);
s32 NNS_SndAllocAlarm(void);
void NNS_SndUnlockCapture(u32 captures);
BOOL NNS_SndLockCapture(u32 captures);
void NNS_SndUnlockChannel(u32 channels);
BOOL NNS_SndLockChannel(u32 channels);
void SetPlayerPriority(NNSSndSeqPlayer *seq, u32 priority);
void PlayerHeapDisposeCallback(Unk0205d6e4B *a);

#ifdef __cplusplus
}
#endif
