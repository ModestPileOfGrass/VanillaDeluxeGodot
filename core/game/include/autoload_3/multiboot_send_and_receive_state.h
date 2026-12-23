#pragma once

#include "types.h"

extern u32 gNextSendBlockSetMask;

typedef struct GameInfoBlock GameInfoBlock;
typedef struct Unk02097ee8 Unk02097ee8;

extern u8 gNextSeqNoFixed;
extern void (*sSendVolatCallback)(u32);
extern void (*sUnlockFunc)(void);
extern void (*sLockFunc)(void *a);
extern GameInfoBlock *brecvBuffp;
extern u32 sSendVolatCallbackTimming;
extern Unk02097ee8 mbss;

extern GameInfoBlock gGameInfoBlock;

typedef struct WMBssDesc WMBssDesc;

extern WMBssDesc bssDescbuf;
