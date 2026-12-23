#pragma once

#include "types.h"
#include "main/entry_menu_bg_data.h"

struct SubBgScrollRequests;

extern u8 gSleepIrqsPerFrame;
extern void (*gSleepStartHook)(void);
extern s32 (*gSleepInHook)(void);
extern s32 (*gSleepOutHook)(void);
extern void (*gSleepEndHook)(void);
extern void (*gMainFunctions[2])(void);
extern void (*gMainInitFunctions[2])(void);
extern u8 gWordBase[];
extern u16 gHaltScreenBgPalette[48];

#ifdef __cplusplus
extern "C" {
#endif

u32 OS_DisableInterrupts_IrqAndFiq(void);
u32 EnableIrqAndFiq(void);
u32 OS_GetProcMode(void);
#ifdef __cplusplus
}
#endif

void HaltWithRegisters(void);
void UpdateSceneHooksOnVBlank(void);
void WriteVBlankRegisters(void);
void FillWordsFast(u32 value, void *destination, u32 size);

void UpdateSleep(void);
void StopDmaByStartTiming(void);
void RestoreBacklightOrHalt(void);
void SaveBacklight(void);
void NopAfterSystemInit(void);
s32 NopHook(void);
void SetStartupUnreadValue(u32 startupUnreadValue);
BOOL GetStartupScreenValue(void);
void SetStartupScreenValue(u32 startupScreenValue);
BOOL GetMainFunctionIndex(void);
void SetMainFunctionIndex(u32 functionIndex);
void RunMainFunction(void);
void RunMainInitFunction(void);
void RequestSubBgScroll(s32 bgIndex, u32 horizontal, u32 vertical);
void StopSubBgScrollWrites(void);
void StartSubBgScrollWrites(void);
void WriteGlobalRequestedSubBgScrolls(void);
void WriteRequestedSubBgScrolls(SubBgScrollRequests *requests);
void ClearIrqCountCallbackPointer(void);
void SetIrqCountCallback(void (*countCallback)(void));
void SuspendUntilIrqCountThenCallback(void);
void SuspendUntilIrqCountReached(void);
void SuspendUntilNextIrq(void);
void SetIrqCount(s32 irqCount);
void ResetIrqQueuesAndSetCountHandler(void);
void CountIrqWakeThreadsUpdateSceneHooks(void);
void SetIrqWriteScrollHandler(void);
void SetIrqStopOrResetDmaHandler(void);
void SetIrqWakeThreadsHandler(void);
void ResetIrqQueuesAndSetWakeHandler(void);
void RunHaltScreenLoop(u32 *unusedRegisterSnapshot);
void UpdateHaltScreen(void);
void BusyLoopUntilVBlankStart(void);
void InitHaltScreen(void);
void FillHaltScreenMaps(void);
