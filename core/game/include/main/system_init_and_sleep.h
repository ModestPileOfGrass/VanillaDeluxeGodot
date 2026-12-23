#pragma once

#include "types.h"

struct OSThread;

class Process;

extern u16 gHeapOptionFlags;

extern const s32 gIdentityAffineMatrix[4];

extern u8 gMario2dBackupString[8];

extern void *gKindRecordTable[385];

extern s32 (*gSleepInHook)(void);

extern s32 (*gSleepOutHook)(void);

extern s32 (*gAfterIrqWaitHook)(void);

extern "C" {
void InitFileIdRangeFromBuildtime(void);
s32 PM_GetLCDPower(void);
s32 PM_SetLCDPower(u32 sw);
}

class Vector;

void UpdateSoundRequest(void);

void SetupKindOverlayHooks(void);

void NopAfterInitGlobalDefaults(void);

void UpdateTouchRecords(void);

void ResetOamBuffersWrapper(void);

Process *CreateMainLoopRequestedObject(void);

void AdvanceConnection(void);

void WriteBgScrollThenBuildAndUploadOam(void);

void InitTouchAndClearSourcePointers(void);

void ClearTouchState(void);

void SetupScreenTransitionAndFirstKind(void);

void ResetDisplayRegisters(void);

void DisableEachVramBank(void);

void RunInitFunctionByIndex(void);

BOOL TryFreeThreadStackIfTerminated(void);

BOOL StartThreadOrRunDirectly(void (*threadFunction)(u32), u32 threadArgument, u32 priority, void *stackBlock,
                              u32 stackSize);

void InitSoundLoadOverlayFilesAndHooks(s32 isMultiBootChild);

void InitFileIdRangeInsideOverlay(u32 unusedArg);

void InitOsCardCallbackAndMainHeap(void);

void InitTickThenSystemAndMainLoop(void);

void InitTickAlarmThreadThenSetHandler(void);

void MainLoop(void);

void InitSystem(void);

BOOL StopAllDma(void);

void NopAfterOsInit(void);

s32 UpdateSoundRequestWrapper(void);

s32 StartSleepOutSoundGetFrameCount(void);

s32 StartSleepInSoundGetFrameCount(void);

s32 StartSoundGetFrameCountUnlessState9(u32 soundId, u32 returnValue);

u8 IsRecentlySlept(void);

void UpdateSleepWhileStateThenForward(u32 startupWord);

void ClearSleepStateDelayedUpdateLoop(void);

void EnableLcdPowerAndRestoreBacklight(void);

void EnableLcdPowerAndRestoreBacklight(void);

void ClearSleepStateDelayedUpdateLoop(void);

void UpdateSleepWhileStateThenForward(u32 forwardedArgument);
