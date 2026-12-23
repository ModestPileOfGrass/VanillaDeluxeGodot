#pragma once

#include "types.h"

struct NNSSndHandle;

struct SoundEntryPool;

void RemoveAllSoundEntries(SoundEntryPool *soundEntryPool);

BOOL SetLowMusicTargetSmallStepFlagOff(void);

BOOL SetLowMusicTargetBigStepFlagOn(void);

s32 CountPlayingSeqsOfPlayerOne(void);

void StopAndStartOutputEffect(void);
void ResetMusicAndJingleState(void);
void SetPlayableSeqCounts(void);
void StopSeqsAndClearCountsExceptOne(void);
void ClearPlayableSeqCounts(void);

s32 StartArcPlayerSeq(void *handle, u32 sequenceIndex);
s32 StartSeqArcGated(void *handle, u32 archiveIndex, s32 index);

void ClearUnreadSoundEngineByte(void);
void SetupSoundGroupWithOne(s32 groupId);
void SetupSoundGroup(s32 groupId, u8 unreadValue);

s32 StartOrRenewSoundEntryId(s32 entryId, s32 index, s16 frameCount);

s32 StartOrRenewEntryIdAndSetupTracks(s32 entryId, s32 archiveIndex, s32 index, s32 flags, s32 volume, s32 pitch,
                                      s32 pan, s16 frameCount);

s32 StartOrRenewEntryId(s32 entryId, s32 archiveIndex, s32 index, s16 frameCount);

void StartSoundAndSetupTracks(s32 soundId, s32 flags, s32 volume, s32 pitch, s32 pan);

s32 ComputeSoundPanFromFixedX(s32 positionX);

void StartSoundWithVolumeAndFixedXPan(s32 soundId, s32 positionX, s32 volume);
void StartSoundWithPanFromFixedX(s32 soundId, s32 positionX);
void StartSound2(s32 soundId);
void StartSound(s32 soundId);
void StartSoundSeqArcAndSetTrackPan(s32 archiveIndex, s32 index, s32 tracks, s32 pan);
void StartSoundSeqArcAndSetupTracks(s32 archiveIndex, s32 index, s32 flags, s32 volume, s32 pitch, s32 pan);

s32 StartSoundSeqArc(s32 archiveIndex, s32 index);

void SetupTrackVolumePitchAndPan(NNSSndHandle *handle, s32 flags, s32 volume, s32 pitch, s32 pan);

BOOL TryStartJingleAndSetVolumeTargets(s32 jingleId, s32 musicVolumeTarget, s32 jingleVolumeTarget, s32 amount,
                                       s32 overrideCurrentJingle);

BOOL SetMusicVolumeTargetAndIsReached(s32 volume, s32 amount);

void AdvanceMusicVolume(void);
void StopSeqsOfFivePlayers(s32 frameCount);
void RestoreSavedVolumeTargets(void);
void SaveAndEqualizeVolumeTargets(void);
void StopMusic(s32 frameCount);
void StartMusicOrStopIfNegative(s32 musicId);
void AdvanceSound(void);
void InitSoundEngine(s32 pathSelector);
void InitSoundEngineWithZero(void);

s32 LoadArcGroup(u32 groupId, void *heap);

void MoveVolumeUnlessMuted(NNSSndHandle *handle, s32 targetVolume, s32 stepCount);

struct NNSSndHeap;

struct NNSSndArc;

typedef struct PlayableSeqCountRow {
    /* 00 */ s32 mPlayerNo;
    /* 04 */ s32 mPlayableSeqCount;
} PlayableSeqCountRow;

extern PlayableSeqCountRow gPlayableSeqCounts[];
extern s32 gJingleId;
extern u8 gUnreadSoundEngine;
extern s32 gMusicVolume;
extern s32 gJingleVolume;
extern s32 gUnreadLowMusicStepFlag;
extern s32 gMusicId;
extern s32 gVolumeStep;
// Bytes allocated from the current heap and given to the sound heap (InitSoundEngine).
#define SOUND_HEAP_BYTES 0x100000

extern NNSSndHeap *gSoundHeap;
extern s8 gSavedJingleVolumeTarget;
extern s8 gSavedMusicVolumeTarget;
extern u8 gUnreadSoundGroupSecondArg;
extern s8 gMusicVolumeTarget;
extern s32 gUnreadSetAtMusicJingleResetSecond;
extern s32 gLastStartedMusicId;
extern s32 gUnreadSetAtMusicJingleResetFirst;
extern s8 gJingleVolumeTarget;
extern u8 gIsVolumeMuted;
extern u8 gLoadedGroupId;
extern s32 gUnreadClearedAtMusicStart;
extern NNSSndHandle gMusicHandle;
extern NNSSndHandle gSoundHandle;
extern s32 gSavedHeapState;
extern NNSSndHandle gJingleHandle;
extern s32 gLaterGroupHeapState;
extern NNSSndArc gSoundArc;
extern u8 gCaptureBuffer[];
