#pragma once

#include "types.h"

class Process;
typedef s32 (Process::*ProcessS32NoArgFn)();
typedef void (Process::*ProcessVoidS32ArgFn)(s32);

class TileMapView;
extern TileMapView *gTileMapView;

extern u32 gProcessExecuteResultMethod[2];
extern u32 gDrawObjectMethod[2];
extern u32 gTryPassDrawGateMethod[2];
extern u32 gAdvanceOnExecuteMethod[2];
extern u32 gTryPassExecuteGateMethod[2];
extern u32 gProcessDrawResultMethod[2];

void IrqWakeThreads(void);
void IrqWakeThreadsAndStopOrResetDma(void);
void IrqWakeThreadsAndWriteScroll(void);
void NopBeforeResetDisplayRegisters(void);
