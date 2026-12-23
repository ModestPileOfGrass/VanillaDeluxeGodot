#pragma once

#include "types.h"

extern u16 gTempoRatio;
extern u16 gForcedSeqStartCount;
extern u32 gUnreadClearedBySoundReset;
extern s32 gEndRequestedSoundId;
extern s32 gSoundRequest;
extern s32 gLastSoundRequest;
extern s32 gSeqResumeTimer;
extern s32 gIsSeqResumeAllowed;
extern s32 gIsPlayerHeapCreated;
extern s32 gRememberedSeqId;
extern s32 gIsSlotSeqLoaded;
extern s32 gCurrentSeqId;
extern s32 gIsSlotSeqLoadPending;
extern s32 gCurrentGroupId;
extern s32 gSoundRequestBlockFlags;
extern s32 gUnreadSound;
extern u32 gIsSoundRequestSkippedForSlot[2];
extern s32 gSeqVariables[4];
extern s32 gSoundBounds[4];
extern char gBuildtimeText[32];
