#include "ov130/sound_engine.h"
#include "ov130/object_archive_loading.h"
#include "types.h"
#include "ov130/mgvs_sound_ids.h"
#include "main/archive_slots.h"
#include "main/kind_overlays.h"
#include "main/sub_oam_entries.h"
#include "main/display_and_geometry_init.h"
#include "main/second_startup_screen.h"
#include "main/connection_callback_queue.h"
#include "main/save_blocks.h"
#include "main/screen_transition_process.h"
#include "main/course_table.h"
#include "main/g3x_init.h"
#include "main/minigames_text_screen.h"
#include "main/set_next_and_loaded_object_id.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "autoload_2/approach_target_values.h"
#include "sound_main_init_and_channel_locks.h"
#include "sound_archive_item_loading.h"
#include "stream_main_and_output_effects.h"
#include "sound_command_queue_7.h"
#include "ov130/animation_file.h"
#include "ov130/menu_widgets.h"
#include "main/nameplate_screen.h"
#include "main/textured_strip.h"
#include "main/remembered_game_state.h"
#include "main/slot_players.h"
#include "main/file_slot_loading.h"
#include "main/common.h"
#include "autoload_2/vector.h"
#include "geometry_buffer_op_write.h"
#include "fixed_vector_math_3.h"
#include "billboard_opcodes_and_draw_setup.h"
#include "model_material_set.h"
#include "animation_object_calc.h"
#include "render_object_animation_objects.h"
#include "model_draw_state.h"
#include "parent_start_and_heap_forwarding.h"
#include "ov130/frame_sequence.h"
#include "ov130/model_render_default_scale.h"
#include "main/screen_oam.h"
#include "main/entry_menu_bg_data.h"
#include "main/model_render.h"
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "render_object_resources.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "render_object_init_function.h"
#include "ov000/tile_map_view_ov000.h"
#include "fixed12.h"
#include "ov000/reactive_object.h"
#include "main/file_slot.h"
#include "flush_memcmp_raise_and_string_copy.h"
#include "autoload_3/sound_engine_flags.h"
#include "ov130/common.h"
#include "sound_archive_load.h"

inline SoundEntryPool::SoundEntryPool() {
    InitEntries();
}

s8 gSavedMusicVolumeTarget = -1;
u8 gUnreadSoundGroupSecondArg = 0xff;
s8 gSavedJingleVolumeTarget = -1;
s8 gMusicVolumeTarget = 127;
s32 gUnreadSetAtMusicJingleResetFirst = -1;
s32 gLastStartedMusicId = -1;
s32 gJingleId = -1;
s32 gUnreadSetAtMusicJingleResetSecond = -1;
PlayableSeqCountRow gPlayableSeqCounts[22] = {
    {2, 4},  {3, 4},  {4, 1},  {5, 1},  {6, 1},  {7, 1},  {8, 1},  {9, 6},  {10, 3}, {11, 2}, {12, 2},
    {13, 3}, {14, 4}, {15, 2}, {16, 1}, {17, 2}, {19, 1}, {21, 2}, {24, 1}, {29, 2}, {30, 1}, {31, 1},
};
SoundEntryPool gSoundEntryPool;
u8 gLoadedGroupId;
s8 gJingleVolumeTarget;
u8 gUnreadSoundEngine;
u8 gIsVolumeMuted;
NNSSndHeap *gSoundHeap;
s32 gVolumeStep;
s32 gUnreadClearedAtMusicStart;
NNSSndHandle gMusicHandle;
NNSSndHandle gSoundHandle;
s32 gUnreadLowMusicStepFlag;
s32 gLaterGroupHeapState;
s32 gMusicId;
s32 gMusicVolume;
s32 gSavedHeapState;
NNSSndHandle gJingleHandle;
s32 gJingleVolume;
NNSSndArc gSoundArc;
u8 gCaptureBuffer[0x1000];

void MoveVolumeUnlessMuted(NNSSndHandle *handle, s32 targetVolume, s32 stepCount) {
    if (gIsVolumeMuted != 0) {
        targetVolume = 0;
        stepCount = targetVolume;
    }
    NNS_SndPlayerMoveVolume(handle, targetVolume, stepCount);
}

s32 LoadArcGroup(u32 groupId, void *heap) {
    return NNS_SndArcLoadGroup(groupId, heap);
}

void InitSoundEngineWithZero(void) {
    InitSoundEngine(0);
}

void InitSoundEngine(s32 pathSelector) {
    NNS_SndInit();
    gSoundHeap = NNS_SndHeapCreate(AllocFromCurrentHeap(SOUND_HEAP_BYTES), SOUND_HEAP_BYTES);
    if (NNS_SndArcInit(&gSoundArc, pathSelector ? "/mgvs_sound_data.sdat" : "/mgvs_sound_data.sdat", gSoundHeap, 0) ==
        0) {
        if (ConnectionMB_IsMultiBootChild() != 0) {
            OS_ExitThread();
        }
    }
    NNS_SndArcPlayerSetup(gSoundHeap);
    ConnectionMB_IsMultiBootChild();
    NNS_SndHandleInit(&gMusicHandle);
    NNS_SndHandleInit(&gJingleHandle);
    NNS_SndHandleInit(&gSoundHandle);
    gSoundEntryPool.InitEntrySndHandles();
    NNS_SndCaptureCreateThread(2);
    NNS_SndCaptureStartOutputEffect(gCaptureBuffer, (void *) 0x1000, 0);
    gGuardedCaptureOutputEffect = 0;
    gIsSoundEngineReady = 1;
}

void AdvanceSound(void) {
    if (gIsSoundEngineReady == 0) {
        return;
    }
    AdvanceMusicVolume();
    if (gJingleId >= 0) {
        ApproachTargetValue(&gJingleVolume, gJingleVolumeTarget << 12, gVolumeStep);
        MoveVolumeUnlessMuted(&gJingleHandle, gJingleVolume >> 12, 0);
        if (gJingleVolume == 0) {
            gJingleId = -1;
            NNS_SndPlayerStopSeq(&gJingleHandle, 0);
        }
    }
    gSoundEntryPool.ExpireEntriesNotRenewed();
    NNS_SndMain();
}

void StartMusicOrStopIfNegative(s32 musicId) {
    gUnreadLowMusicStepFlag = 0;
    gUnreadClearedAtMusicStart = 0;
    if (musicId < 0) {
        NNS_SndPlayerStopSeq(&gMusicHandle, 0);
    } else {
        if (gJingleId < 0 || gMusicId < 0 || gLastStartedMusicId != musicId) {
            StartArcPlayerSeq(&gMusicHandle, musicId);
        }
        MoveVolumeUnlessMuted(&gMusicHandle, 127, 0);
        NNS_SndPlayerStopSeq(&gJingleHandle, 0);
    }
    gMusicId = musicId;
    gLastStartedMusicId = musicId;
    ResetMusicAndJingleState();
}

void StopMusic(s32 frameCount) {
    gMusicId = -1;
    NNS_SndPlayerStopSeq(&gMusicHandle, frameCount);
}

// Keeps both volume targets once, then sets both to 64 with step 0xc999.
void SaveAndEqualizeVolumeTargets(void) {
    if (gSavedMusicVolumeTarget >= 0) {
        return;
    }
    s8 musicVolumeTarget = gMusicVolumeTarget;
    s8 jingleVolumeTarget = gJingleVolumeTarget;
    gSavedMusicVolumeTarget = musicVolumeTarget;
    gSavedJingleVolumeTarget = jingleVolumeTarget;
    gMusicVolumeTarget = 64;
    gJingleVolumeTarget = 64;
    gVolumeStep = 0xc999;
}

void RestoreSavedVolumeTargets(void) {
    s8 savedMusicVolumeTarget = gSavedMusicVolumeTarget;
    if (savedMusicVolumeTarget < 0) {
        return;
    }
    s8 savedJingleVolumeTarget = gSavedJingleVolumeTarget;
    gMusicVolumeTarget = savedMusicVolumeTarget;
    gJingleVolumeTarget = savedJingleVolumeTarget;
    gSavedMusicVolumeTarget = -1;
}

void StopSeqsOfFivePlayers(s32 frameCount) {
    StopAllSeqsOfPlayer(0, frameCount);
    StopAllSeqsOfPlayer(1, frameCount);
    StopAllSeqsOfPlayer(14, frameCount);
    StopAllSeqsOfPlayer(21, frameCount);
    StopAllSeqsOfPlayer(31, frameCount);
}

void AdvanceMusicVolume(void) {
    ApproachTargetValue(&gMusicVolume, gMusicVolumeTarget << 12, gVolumeStep);
    MoveVolumeUnlessMuted(&gMusicHandle, gMusicVolume >> 12, 0);
}

BOOL SetMusicVolumeTargetAndIsReached(s32 volume, s32 amount) {
    gMusicVolumeTarget = volume;
    gVolumeStep = amount;
    return gMusicVolume == gMusicVolumeTarget << 12;
}

BOOL TryStartJingleAndSetVolumeTargets(s32 jingleId, s32 musicVolumeTarget, s32 jingleVolumeTarget, s32 amount,
                                       s32 overrideCurrentJingle) {
    if (jingleVolumeTarget == 0) {
        if (overrideCurrentJingle == 0) {
            s32 currentJingleId = gJingleId;
            if ((currentJingleId >= 0 && currentJingleId != jingleId) ||
                (gJingleVolume == 0 && gMusicVolumeTarget == musicVolumeTarget &&
                 gMusicVolume == musicVolumeTarget << 12)) {
                return TRUE;
            }
        }
    } else {
        s32 activeJingleId = gJingleId;
        if (activeJingleId < 0 || overrideCurrentJingle != 0) {
            if (activeJingleId != jingleId) {
                gJingleId = jingleId;
                StartArcPlayerSeq(&gJingleHandle, jingleId);
            }
        } else if (activeJingleId != jingleId) {
            return FALSE;
        }
    }
    s32 musicVolume = gMusicVolume;
    gMusicVolumeTarget = musicVolumeTarget;
    gJingleVolumeTarget = jingleVolumeTarget;
    gVolumeStep = amount;
    if (musicVolume == musicVolumeTarget << 12 && gJingleVolume == jingleVolumeTarget << 12) {
        return TRUE;
    }
    return FALSE;
}

void SetupTrackVolumePitchAndPan(NNSSndHandle *handle, s32 flags, s32 volume, s32 pitch, s32 pan) {
    if (flags & 1) {
        NNS_SndPlayerSetTrackVolume(handle, 0xffff, volume);
    }
    if (flags & 2) {
        NNS_SndPlayerSetTrackPitch(handle, 0xffff, pitch);
    }
    if (flags & 4) {
        NNS_SndPlayerSetTrackPan(handle, 0xffff, pan - 0x40);
    }
}

s32 StartSoundSeqArc(s32 archiveIndex, s32 index) {
    return StartSeqArcGated(&gSoundHandle, archiveIndex, index);
}

void StartSoundSeqArcAndSetupTracks(s32 archiveIndex, s32 index, s32 flags, s32 volume, s32 pitch, s32 pan) {
    StartSeqArcGated(&gSoundHandle, archiveIndex, index);
    SetupTrackVolumePitchAndPan(&gSoundHandle, flags, volume, pitch, pan);
}

void StartSoundSeqArcAndSetTrackPan(s32 archiveIndex, s32 index, s32 tracks, s32 pan) {
    StartSeqArcGated(&gSoundHandle, archiveIndex, index);
    NNS_SndPlayerSetTrackPan(&gSoundHandle, tracks, pan);
}

void StartSound(s32 soundId) {
    StartSoundSeqArc(1, soundId);
}

void StartSound2(s32 soundId) {
    StartSoundSeqArc(1, soundId);
}

void StartSoundWithPanFromFixedX(s32 soundId, s32 positionX) {
    s32 pan = ComputeSoundPanFromFixedX(positionX);
    StartSoundSeqArcAndSetupTracks(1, soundId, 4, 0, 0, pan);
}

void StartSoundWithVolumeAndFixedXPan(s32 soundId, s32 positionX, s32 volume) {
    s32 pan = ComputeSoundPanFromFixedX(positionX);
    StartSoundSeqArcAndSetupTracks(1, soundId, 5, volume, 0, pan);
}

s32 ComputeSoundPanFromFixedX(s32 positionX) {
    s32 pan = positionX * 76 / 0x100000 + 26;
    if (pan < 26) {
        return 26;
    }
    if (pan > 102) {
        return 102;
    }
    return pan;
}

void StartSoundAndSetupTracks(s32 soundId, s32 flags, s32 volume, s32 pitch, s32 pan) {
    StartSoundSeqArcAndSetupTracks(1, soundId, flags, volume, pitch, pan);
}

// Sets the renewed flag of the entry found by id, or starts a new entry from the other arguments when none exists.
s32 StartOrRenewEntryId(s32 entryId, s32 archiveIndex, s32 index, s16 frameCount) {
    SoundEntry *entryById = gSoundEntryPool.FindEntryById(entryId);
    if (entryById != NULL) {
        entryById->mIsRenewed = 1;
        return entryById->mId;
    }
    return gSoundEntryPool.StartEntryInFreeSlot(archiveIndex, index, frameCount);
}

s32 StartOrRenewEntryIdAndSetupTracks(s32 entryId, s32 archiveIndex, s32 index, s32 flags, s32 volume, s32 pitch,
                                      s32 pan, s16 frameCount) {
    s32 renewedEntryId;
    SoundEntry *soundEntryCopy;
    SoundEntry *soundEntry;
    index = StartOrRenewEntryId(entryId, archiveIndex, index, frameCount);
    renewedEntryId = index;
    soundEntry = gSoundEntryPool.FindEntryById(renewedEntryId);
    soundEntryCopy = soundEntry;
    if (soundEntryCopy != NULL) {
        SetupTrackVolumePitchAndPan(&soundEntryCopy->mHandle, flags, volume, pitch, pan);
    }
    return renewedEntryId;
}

s32 StartOrRenewSoundEntryId(s32 entryId, s32 index, s16 frameCount) {
    return StartOrRenewEntryId(entryId, 1, index, frameCount);
}

// Not on the child path: group 0 is loaded, its heap state kept, then group 1; later groups restore it first.
void SetupSoundGroup(s32 groupId, u8 unreadValue) {
    if (ConnectionMB_IsMultiBootChild() != 0) {
        if (groupId < 3) {
            return;
        }
        if (groupId >= 21) {
            return;
        }
        SetStatusBitsIfZero(LoadArcGroup(groupId, gSoundHeap));
        gUnreadSoundGroupSecondArg = unreadValue;
        gLoadedGroupId = groupId;
        return;
    }
    if (groupId == 0) {
        LoadArcGroup(groupId, gSoundHeap);
        gSavedHeapState = NNS_SndHeapSaveState(gSoundHeap);
        LoadArcGroup(1, gSoundHeap);
    } else if (groupId == 1) {
        NNS_SndHeapLoadState(gSoundHeap, gSavedHeapState);
        LoadArcGroup(groupId, gSoundHeap);
    } else if (groupId == 2) {
        NNS_SndHeapLoadState(gSoundHeap, gSavedHeapState);
        LoadArcGroup(groupId, gSoundHeap);
    } else if (gLoadedGroupId != groupId) {
        NNS_SndHeapLoadState(gSoundHeap, gSavedHeapState);
        LoadArcGroup(groupId, gSoundHeap);
        gLaterGroupHeapState = NNS_SndHeapSaveState(gSoundHeap);
    }
    gUnreadSoundGroupSecondArg = unreadValue;
    gLoadedGroupId = groupId;
    gUnreadSoundEngine = 0;
}

void SetupSoundGroupWithOne(s32 groupId) {
    SetupSoundGroup(groupId, 1);
}

void ClearUnreadSoundEngineByte(void) {
    gUnreadSoundEngine = 0;
}

s32 StartSeqArcGated(void *handle, u32 archiveIndex, s32 index) {
    if (gIsSoundEngineReady == 0) {
        return 1;
    }
    return NNS_SndArcPlayerStartSeqArc(handle, archiveIndex, index);
}

s32 StartArcPlayerSeq(void *handle, u32 sequenceIndex) {
    return NNS_SndArcPlayerStartSeq(handle, sequenceIndex);
}

void ClearPlayableSeqCounts(void) {
    u32 rowIndex;
    for (rowIndex = 0; rowIndex < 22; rowIndex++) {
        NNS_SndPlayerSetPlayableSeqCount(gPlayableSeqCounts[rowIndex].mPlayerNo, 0);
    }
}

void StopSeqsAndClearCountsExceptOne(void) {
    u32 rowIndex;
    for (rowIndex = 0; rowIndex < 22; rowIndex++) {
        s32 playerNo = gPlayableSeqCounts[rowIndex].mPlayerNo;
        if (playerNo != 13) {
            StopAllSeqsOfPlayer(playerNo, 0);
            NNS_SndPlayerSetPlayableSeqCount(playerNo, 0);
        }
        SND_FlushCommand(1);
    }
}

void SetPlayableSeqCounts(void) {
    u32 rowIndex;
    for (rowIndex = 0; rowIndex < 22; rowIndex++) {
        NNS_SndPlayerSetPlayableSeqCount(gPlayableSeqCounts[rowIndex].mPlayerNo,
                                         gPlayableSeqCounts[rowIndex].mPlayableSeqCount);
    }
}

void ResetMusicAndJingleState(void) {
    s32 jingleId = gJingleId;
    gMusicVolume = 0x7f000;
    gMusicVolumeTarget = 127;
    gVolumeStep = 0x7f000;
    if (jingleId >= 0) {
        gJingleId = -1;
        NNS_SndPlayerStopSeq(&gJingleHandle, 0);
    }
    gUnreadSetAtMusicJingleResetFirst = -1;
    gUnreadSetAtMusicJingleResetSecond = -1;
    gJingleVolume = 0;
    gJingleVolumeTarget = 0;
    gSavedMusicVolumeTarget = -1;
}

void StopAndStartOutputEffect(void) {
    NNS_SndCaptureStopOutputEffect();
    NNS_SndCaptureStartOutputEffect(gCaptureBuffer, ((void *) 0x1000), gGuardedCaptureOutputEffect);
}

s32 CountPlayingSeqsOfPlayerOne(void) {
    return NNS_SndPlayerCountPlayingSeqByPlayerNo(1);
}

BOOL SetLowMusicTargetBigStepFlagOn(void) {
    gUnreadLowMusicStepFlag = 1;
    return SetMusicVolumeTargetAndIsReached(30, 0x6777);
}

BOOL SetLowMusicTargetSmallStepFlagOff(void) {
    gUnreadLowMusicStepFlag = 0;
    return SetMusicVolumeTargetAndIsReached(30, 0x555);
}

void SoundEntry::StartEntry(s32 entryId, s32 archiveIndex, s32 index, s16 frameCount) {
    mId = entryId;
    mStopFrameCount = frameCount;
    mIsRenewed = 1;
    mPrev = NULL;
    mNext = NULL;
    StartSeqArcGated(&mHandle, archiveIndex, index);
}

void SoundEntry::StopEntry() {
    NNS_SndPlayerStopSeq(&mHandle, mStopFrameCount);
    mId = 0;
}

void SoundEntryPool::InitEntries() {
    SoundEntry *entry;
    s32 bucketIndex;
    entry = mEntries;
    do {
        entry->mId = 0;
        entry++;
    } while (entry != mEntries + 64);
    mLastId = 0;
    mFreeSearchIndex = 0;
    for (bucketIndex = 0; bucketIndex < 16; bucketIndex++) {
        mBucketHeads[bucketIndex] = NULL;
    }
}

void SoundEntryPool::InitEntrySndHandles() {
    SoundEntry *entry = mEntries;
    s32 entryIndex;
    for (entryIndex = 0; entryIndex < 64; entryIndex++, entry++) {
        NNS_SndHandleInit(&entry->mHandle);
    }
}

// Clears the renewed flag of each entry that has it; removes each entry that has an id and no flag.
void SoundEntryPool::ExpireEntriesNotRenewed() {
    SoundEntry *entry = mEntries;
    s32 entryIndex;
    for (entryIndex = 0; entryIndex < 64; entryIndex++, entry++) {
        if (entry->mId != 0) {
            if (entry->mIsRenewed == 1) {
                entry->mIsRenewed = 0;
            } else {
                RemoveEntry(entry);
                mFreeSearchIndex = entryIndex;
            }
        }
    }
}

void RemoveAllSoundEntries(SoundEntryPool *soundEntryPool) {
    SoundEntry *entry = soundEntryPool->mEntries;
    s32 entryIndex;
    for (entryIndex = 0; entryIndex < 64; entryIndex++, entry++) {
        if (entry->mId != 0) {
            entry->mIsRenewed = 0;
            soundEntryPool->RemoveEntry(entry);
            soundEntryPool->mFreeSearchIndex = entryIndex;
        }
    }
}

SoundEntry *SoundEntryPool::FindEntryById(s32 entryId) {
    SoundEntry *entry;
    if (entryId == 0) {
        return NULL;
    }
    entry = mBucketHeads[entryId & 15];
    while (entry != NULL) {
        if (entryId == entry->mId) {
            return entry;
        }
        entry = entry->mNext;
    }
    return NULL;
}

s32 SoundEntryPool::StartEntryInFreeSlot(s32 archiveIndex, s32 index, s16 frameCount) {
    s32 slotsTried;
    for (slotsTried = 0; slotsTried < 64; slotsTried++) {
        if (mEntries[mFreeSearchIndex].mId == 0) {
            mLastId = mLastId + 1;
            if (mLastId == 0) {
                mLastId = mLastId + 1;
            }
            mEntries[mFreeSearchIndex].StartEntry(mLastId, archiveIndex, index, frameCount);
            AddEntryToBucket(&mEntries[mFreeSearchIndex]);
            return mLastId;
        }
        mFreeSearchIndex = (mFreeSearchIndex + 1) % 64;
    }
    return 0;
}

void SoundEntryPool::AddEntryToBucket(SoundEntry *entry) {
    s32 bucket = entry->mId & 15;
    if (mBucketHeads[bucket] == NULL) {
        mBucketHeads[bucket] = entry;
    } else {
        mBucketHeads[bucket]->mPrev = entry;
        entry->mNext = mBucketHeads[bucket];
        mBucketHeads[bucket] = entry;
    }
}

void SoundEntryPool::RemoveEntry(SoundEntry *entry) {
    SoundEntry *prevEntry = entry->mPrev;
    SoundEntry *nextEntry = entry->mNext;
    if (prevEntry == NULL) {
        mBucketHeads[entry->mId & 15] = nextEntry;
    } else {
        prevEntry->mNext = nextEntry;
    }
    if (nextEntry != NULL) {
        nextEntry->mPrev = prevEntry;
    }
    entry->StopEntry();
}
