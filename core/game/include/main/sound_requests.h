#pragma once

#include "types.h"

class Vector;

extern s32 gCurrentSlot;

class TileMapView;

extern TileMapView *gTileMapView;

extern s32 gZoom[];

extern s32 gViewLeft[];

extern s32 gViewTop[];

extern u32 gSoundSeqArcTable[451][2];

extern u8 gSoundArchiveMemory[];

extern "C" {
BOOL StartSoundId(u32 soundId, Vector *position);
}

s32 GetSlotSeqId(s32 slot);

void CreatePlayerHeapOrLoadSequences(void);

void LoadSlotSeqIfPending(void);

void ResetHeapAndLoadGroupOne(void);

void LoadGroupWhenIdDiffers(void);

void ResetHeapLoadSeqListAndGroupZero(u32 *sequenceIds);

void ResetHeapAndLoadSeqAndGroupZero(s32 sequenceId);

void LoadGroupSixAndSetPlayableCountTwo(void);

void ResetHeapAndLoadSeqAndGroupLists(const u32 *sequenceIds, const u32 *groupIds);

void ResetHeapAndLoadSeqAndGroup(s32 sequenceId, s32 groupId);

void ResetHeapAndLoadGroup(s32 groupId);

void StopSeqAndAllSeqArcSlots(void);

s32 TrySetTempoRatio(u16 ratio);

void RequestSoundEndIfLastRequest(s32 requestId);

void SetSoundRequest(s32 request);

BOOL IsCurrentSeqSlotEmpty(void);

void StopSeqIfNoRequestAndSetLoadPending(s32 fadeFrames);

void StopSeqAndClearRequest(s32 fadeFrames);

s32 StartSeqUnlessCurrent(s32 sequenceId, s32 force);

s32 StartSeqRememberingId(s32 sequenceIdAndFlag);

void RefreshSoundBounds(void);

BOOL StartSeqArcIfWithinBounds(u32 seqArc, u32 index, Vector *position, s32 volume, s32 level);

void StopSoundId(u32 soundId);

void StartSoundIdUnlessRunning2(u32 soundId, Vector *position);

void StartSoundIdStackedWithVolume(u32 soundId, Vector *position, s32 volume);

void StartSoundIdStacked(u32 soundId, Vector *position);

void StartSoundIdUnlessRunningWithVolume(u32 soundId, Vector *position, s32 volume);

void StartSoundIdUnlessRunning(u32 soundId, Vector *position);

void StartSoundIdWithVolume(u32 soundId, Vector *position, s32 volume);

void UpdateSoundRequest(void);

void SetCurrentSoundArchiveToZero(void);

void InitSoundArchiveOnMemory(void);

void InitSoundHeapAndCapture(void);

void ClearUnreadSoundWord(void);

void UpdateSoundRequest(void);
