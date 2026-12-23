#pragma once

#include "types.h"
#include "ov130/mgvs_sound_ids.h"

struct ParentSessionInfo;

extern ParentSessionInfo gMinigamesParentInfoRegion45;
extern ParentSessionInfo gMinigamesParentInfoRegion4a;
extern ParentSessionInfo gMinigamesParentInfoOtherRegion;

void SetPlayableSeqCounts(void);
void StopSeqsAndClearCountsExceptOne(void);
void StartSound(s32 soundId);
void StopMusic(s32 frameCount);
void AdvanceSound(void);

void ShowTextScreenAndRestoreLcd(u32 textIndex, u32 subBg1ScrollY, BOOL useFullSetup);
void SetupTextScreenByMultiBootRole(void);
s32 AdvanceSoundAndHideScreensOnPressed(void);
void SetupScreensAndRenderText(u32 textIndex, u32 subBg1ScrollY);
void LoadTextScreenBackgrounds(void);
void SuspendAndAdvanceSound(void);
void AddLinkLevelOamEntry(u32 tile, u32 palette);
BOOL SetMinigamesGgidAndTryStartFakeScan(void);
BOOL SetMinigamesGgidAndTryStartParent(void);
void SetMinigamesGgidAndTryParentEntry(void);
void RegisterTextScreenCallbacks(void);
ParentSessionInfo *GetMinigamesParentInfoForRegionCode(void);
u32 GetMinigamesGgidForRegionCode(void);
