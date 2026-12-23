#include "sound_player_control.h"
#include "sound_main_init_and_channel_locks.h"
#include "linked_list_ops.h"
#include "linked_list_init.h"
#include "sound_fader_init.h"
#include "sound_fader.h"
#include "thread_sync_and_console_info_6.h"
#include "thread_scheduler_2.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "microphone_start_stop_and_sleep_callbacks.h"
#include "cache_range_operations.h"
#include "sound_command_requests.h"
#include "sound_command_requests_3.h"
#include "sound_command_requests_2.h"
#include "sound_command_queue_5.h"
#include "sound_archive_load.h"
#include "autoload_3/sound_capture_state.h"
#include "autoload_3/sound_sequence_players_and_locks.h"
#include "autoload_3/sound_players.h"
#include "finished_command_and_player_status.h"
#include "sequence_pause.h"
#include "player_global_variable_set.h"
#include "autoload_2/texture_vram_bank_and_sound_volume_tables.h"

// Sets NNSSndPlayer.mPlayableSeqCount.
void NNS_SndPlayerSetPlayableSeqCount(s32 index, s32 seqCount) {
    sPlayer[index].mPlayableSeqCount = (u16) seqCount;
}

// Sets NNSSndPlayer.mAllocChBitFlag.
void NNS_SndPlayerSetAllocatableChannel(s32 index, s32 channels) {
    sPlayer[index].mAllocChBitFlag = channels;
}

s32 NNS_SndPlayerCreateHeap(s32 index, void *heap, s32 size) {
    Unk0205d6e4B *p = NNS_SndHeapAlloc(heap, size + 20,
                                       (void (*)(void *, s32, void *, s32)) PlayerHeapDisposeCallback, 0, 0);
    void *h;

    if (p == 0) {
        return 0;
    }
    p->mUnk_0c = 0;
    p->mUnk_10 = index;
    p->mUnk_08 = 0;
    h = NNS_SndHeapCreate(p->mUnk_14, size);
    if (h == 0) {
        return 0;
    }
    p->mUnk_08 = h;
    NNS_FndAppendListObject(&sPlayer[index].mHeapList, p);
    return 1;
}

void NNS_SndPlayerStopSeq(NNSSndHandle *handle, s32 fadeSteps) {
    NNSi_SndPlayerStopSeq(handle->mPlayer, fadeSteps);
}

void StopAllSeqsOfPlayer(s32 a, s32 b) {
    s32 i;
    NNSSndSeqPlayer *p;
    NNSSndPlayer *g;

    g = &sPlayer[a];
    p = sSeqPlayer;
    for (i = 0; i < 16; i++, p++) {
        if (p->mStatus != 0 && p->mPlayer == g) {
            NNSi_SndPlayerStopSeq(p, b);
        }
    }
}

void StopSeqPlayersBySeqNoAndArc(s32 a, s32 b, s32 c) {
    s32 i;
    NNSSndSeqPlayer *p = sSeqPlayer;

    for (i = 0; i < 16; i++, p++) {
        if (p->mStatus != 0 && p->mSeqType == 2 && p->mSeqNo == a && p->mSeqArcIndex == b) {
            NNSi_SndPlayerStopSeq(p, c);
        }
    }
}

void NNS_SndPlayerPause(NNSSndHandle *a, s32 b) {
    NNSi_SndPlayerPause(a->mPlayer, b);
}

void SetAllPriorityListPlayersPaused(s32 a) {
    NNSSndSeqPlayer *p = NNS_FndGetNextListObject(&sPrioList, 0);
    NNSSndSeqPlayer *n;

    if (p == 0) {
        return;
    }
    do {
        n = NNS_FndGetNextListObject(&sPrioList, p);
        NNSi_SndPlayerPause(p, a);
        p = n;
    } while (n != 0);
}

void NNS_SndHandleInit(NNSSndHandle *handle) {
    handle->mPlayer = 0;
}

void NNS_SndHandleReleaseSeq(NNSSndHandle *handle) {
    NNSSndSeqPlayer *p = handle->mPlayer;

    if (p != 0) {
        p->mHandle = 0;
        handle->mPlayer = 0;
    }
}

u16 NNS_SndPlayerCountPlayingSeqByPlayerNo(s32 a) {
    return sPlayer[a].mPlayerList.mCount;
}

void NNS_SndPlayerSetVolume(NNSSndHandle *handle, s32 volume) {
    if (handle->mPlayer != 0) {
        handle->mPlayer->mExtVolume = volume;
    }
}

void NNS_SndPlayerSetInitialVolume(NNSSndHandle *handle, s32 volume) {
    if (handle->mPlayer != 0) {
        handle->mPlayer->mInitVolume = volume;
    }
}

void NNS_SndPlayerMoveVolume(NNSSndHandle *handle, s32 target, s32 steps) {
    NNSSndSeqPlayer *p = handle->mPlayer;

    if (p == 0) {
        return;
    }
    if (p->mStatus == 2) {
        return;
    }
    NNSi_SndFaderSet(&p->mFader, target << 8, steps);
}

void NNS_SndPlayerSetChannelPriority(NNSSndHandle *handle, s32 priority) {
    if (handle->mPlayer != 0) {
        SND_SetPlayerChannelPriority(handle->mPlayer->mPlayerNo, priority);
    }
}

void NNS_SndPlayerSetTrackMuteEx(NNSSndHandle *handle, s32 tracks, s32 mute) {
    if (handle->mPlayer != 0) {
        SND_SetTrackMuteEx(handle->mPlayer->mPlayerNo, tracks, mute);
    }
}

void NNS_SndPlayerSetTrackVolume(NNSSndHandle *handle, s32 tracks, s32 volume) {
    if (handle->mPlayer != 0) {
        SND_SetTrackVolume(handle->mPlayer->mPlayerNo, tracks, sStrmPlayer[volume]);
    }
}

void NNS_SndPlayerSetTrackPitch(NNSSndHandle *handle, s32 tracks, s32 pitch) {
    if (handle->mPlayer != 0) {
        SND_SetTrackPitch(handle->mPlayer->mPlayerNo, tracks, pitch);
    }
}

void NNS_SndPlayerSetTrackPan(NNSSndHandle *handle, s32 tracks, s32 pan) {
    if (handle->mPlayer != 0) {
        SND_SetTrackPan(handle->mPlayer->mPlayerNo, tracks, pan);
    }
}

void NNS_SndPlayerSetTempoRatio(NNSSndHandle *handle, s32 ratio) {
    if (handle->mPlayer != 0) {
        SND_SetPlayerTempoRatio(handle->mPlayer->mPlayerNo, ratio);
    }
}

void NNS_SndPlayerSetSeqNo(NNSSndHandle *handle, s32 number) {
    if (handle->mPlayer != 0) {
        handle->mPlayer->mSeqType = 1;
        handle->mPlayer->mSeqNo = number;
    }
}

void NNS_SndPlayerSetSeqArcNo(NNSSndHandle *handle, s32 archive, s32 index) {
    if (handle->mPlayer == 0) {
        return;
    }
    handle->mPlayer->mSeqType = 2;
    handle->mPlayer->mSeqNo = archive;
    handle->mPlayer->mSeqArcIndex = index;
}

s32 NNS_SndPlayerReadVariable(NNSSndHandle *handle, s32 variable, s16 *value) {
    NNSSndSeqPlayer *p = handle->mPlayer;

    if (p == 0) {
        return 0;
    }
    if (p->mStartFlag == 0) {
        *value = -1;
        return 1;
    }
    *value = SND_GetPlayerLocalVariable(p->mPlayerNo, variable);
    return 1;
}

s32 NNS_SndPlayerWriteVariable(NNSSndHandle *handle, s32 variable, s32 value) {
    if (handle->mPlayer == 0) {
        return 0;
    }
    SND_SetPlayerLocalVariable(handle->mPlayer->mPlayerNo, variable, value);
    return 1;
}

s32 NNS_SndPlayerWriteGlobalVariable(s32 a, s16 b) {
    SND_SetPlayerGlobalVariable(a, b);
    return 1;
}

void NNSi_SndPlayerInit(void) {
    s32 i;
    NNSSndSeqPlayer *p;
    NNSSndPlayer *g;

    NNS_FndInitList(&sPrioList, 20);
    NNS_FndInitList(&gFreeSeqPlayerList, 20);
    p = sSeqPlayer;
    for (i = 0; i < 16; i++, p++) {
        p->mStatus = 0;
        p->mPlayerNo = i;
        NNS_FndAppendListObject(&gFreeSeqPlayerList, p);
    }
    g = sPlayer;
    for (i = 0; i < 32; i++, g++) {
        NNS_FndInitList(&g->mPlayerList, 12);
        NNS_FndInitList(&g->mHeapList, 0);
        g->mVolume = 127;
        g->mPlayableSeqCount = 1;
        g->mAllocChBitFlag = 0;
    }
}

void NNSi_SndPlayerMain(void) {
    u32 mask = SND_GetPlayerStatus();
    NNSSndSeqPlayer *p = NNS_FndGetNextListObject(&sPrioList, 0);
    NNSSndSeqPlayer *n;
    s32 v;

    if (p == 0) {
        return;
    }
    do {
        n = NNS_FndGetNextListObject(&sPrioList, p);
        if (p->mStartFlag == 0) {
            if (SND_IsFinishedCommandTag(p->mCommandTag) != 0) {
                p->mStartFlag = 1;
            }
        }
        if (p->mStartFlag != 0 && (mask & (1 << p->mPlayerNo)) == 0) {
            ShutdownPlayer(p);
        } else {
            NNSi_SndFaderUpdate(&p->mFader);
            {
                s32 v1 = sStrmPlayer[p->mExtVolume];
                s32 v2 = sStrmPlayer[p->mInitVolume];
                s32 v3 = sStrmPlayer[p->mPlayer->mVolume];
                s32 v4 = sStrmPlayer[NNSi_SndFaderGet(&p->mFader) >> 8];
                v = v4 + (v3 + (v2 + v1));
            }
            if (v < -723) {
                v = -723;
            } else if (v > 0) {
                v = 0;
            }
            if (v != p->mVolume) {
                SND_SetPlayerVolume(p->mPlayerNo, v);
                p->mVolume = v;
            }
            if (p->mStatus == 2 && NNSi_SndFaderIsFinished(&p->mFader) != 0) {
                ForceStopSeq(p);
            }
            if (p->mPrepareFlag != 0) {
                SND_StartPreparedSeq(p->mPlayerNo);
                p->mPrepareFlag = 0;
            }
        }
        p = n;
    } while (n != 0);
}

NNSSndSeqPlayer *NNSi_SndPlayerAllocSeqPlayer(NNSSndHandle *handle, s32 index, s32 priority) {
    NNSSndPlayer *g = &sPlayer[index];
    NNSSndSeqPlayer *p;

    if (handle->mPlayer != 0) {
        NNS_SndHandleReleaseSeq(handle);
    }
    if (g->mPlayerList.mCount >= g->mPlayableSeqCount) {
        p = NNS_FndGetNextListObject(&g->mPlayerList, 0);
        if (p == 0) {
            return 0;
        }
        if (priority < p->mPrio) {
            return 0;
        }
        ForceStopSeq(p);
    }
    p = AllocSeqPlayer(priority);
    if (p == 0) {
        return 0;
    }
    InsertPlayerList(g, p);
    p->mHandle = handle;
    handle->mPlayer = p;
    return p;
}

void NNSi_SndPlayerFreeSeqPlayer(NNSSndSeqPlayer *seq) {
    ShutdownPlayer(seq);
}

void NNSi_SndPlayerStartSeq(NNSSndSeqPlayer *seq, const void *data, u32 offset, const void *bank) {
    NNSSndPlayer *g = seq->mPlayer;
    s32 n;

    SND_PrepareSeq(seq->mPlayerNo, data, offset, bank);
    n = g->mAllocChBitFlag;
    if (n != 0) {
        SND_SetTrackAllocatableChannel(seq->mPlayerNo, 65535, n);
    }
    InitPlayer(seq);
    seq->mCommandTag = SND_GetCurrentCommandTag();
    seq->mPrepareFlag = 1;
    seq->mStatus = 1;
}

void NNSi_SndPlayerStopSeq(NNSSndSeqPlayer *seq, s32 fadeSteps) {
    if (seq == 0) {
        return;
    }
    if (seq->mStatus == 0) {
        return;
    }
    if (fadeSteps == 0) {
        ForceStopSeq(seq);
        return;
    }
    NNSi_SndFaderSet(&seq->mFader, 0, fadeSteps);
    SetPlayerPriority(seq, 0);
    seq->mStatus = 2;
}

void NNSi_SndPlayerPause(NNSSndSeqPlayer *a, s32 b) {
    if (a == 0) {
        return;
    }
    if (b == a->mPauseFlag) {
        return;
    }
    SND_PauseSeq(a->mPlayerNo, b);
    a->mPauseFlag = b;
}

void *NNSi_SndPlayerAllocHeap(s32 index, NNSSndSeqPlayer *seq) {
    NNSSndPlayer *g = &sPlayer[index];
    Unk0205d6e4B *p = NNS_FndGetNextListObject(&g->mHeapList, 0);

    if (p == 0) {
        return 0;
    }
    NNS_FndRemoveListObject(&g->mHeapList, p);
    p->mUnk_0c = seq;
    seq->mHeap = p;
    NNS_SndHeapClear(p->mUnk_08);
    return p->mUnk_08;
}

void InitPlayer(NNSSndSeqPlayer *seq) {
    seq->mPauseFlag = 0;
    seq->mStartFlag = 0;
    seq->mPrepareFlag = 0;
    seq->mSeqType = 0;
    seq->mVolume = 0;
    seq->mInitVolume = 127;
    seq->mExtVolume = 127;
    NNSi_SndFaderInit(&seq->mFader);
    NNSi_SndFaderSet(&seq->mFader, 32512, 1);
}

void InsertPlayerList(NNSSndPlayer *player, NNSSndSeqPlayer *seq) {
    NNSSndSeqPlayer *p;

    for (p = NNS_FndGetNextListObject(&player->mPlayerList, 0); p != 0;
         p = NNS_FndGetNextListObject(&player->mPlayerList, p)) {
        if (seq->mPrio < p->mPrio) {
            break;
        }
    }
    NNS_FndInsertListObject(&player->mPlayerList, p, seq);
    seq->mPlayer = player;
}

void InsertPrioList(NNSSndSeqPlayer *seq) {
    NNSSndSeqPlayer *p;

    for (p = NNS_FndGetNextListObject(&sPrioList, 0); p != 0; p = NNS_FndGetNextListObject(&sPrioList, p)) {
        if (seq->mPrio < p->mPrio) {
            break;
        }
    }
    NNS_FndInsertListObject(&sPrioList, p, seq);
}

void ForceStopSeq(NNSSndSeqPlayer *seq) {
    if (seq->mStatus == 2) {
        SND_SetPlayerVolume(seq->mPlayerNo, -723);
    }
    SND_StopSeq(seq->mPlayerNo);
    ShutdownPlayer(seq);
}

NNSSndSeqPlayer *AllocSeqPlayer(s32 priority) {
    NNSSndSeqPlayer *p = NNS_FndGetNextListObject(&gFreeSeqPlayerList, 0);

    if (p == 0) {
        p = NNS_FndGetNextListObject(&sPrioList, 0);
        if (priority < p->mPrio) {
            return 0;
        }
        ForceStopSeq(p);
    }
    NNS_FndRemoveListObject(&gFreeSeqPlayerList, p);
    p->mPrio = priority;
    InsertPrioList(p);
    return p;
}

void ShutdownPlayer(NNSSndSeqPlayer *seq) {
    NNSSndHandle *h = seq->mHandle;
    NNSSndPlayer *g;

    if (h != 0) {
        h->mPlayer = 0;
        seq->mHandle = 0;
    }
    g = seq->mPlayer;
    NNS_FndRemoveListObject(&g->mPlayerList, seq);
    seq->mPlayer = 0;
    if (seq->mHeap != 0) {
        NNS_FndAppendListObject(&g->mHeapList, seq->mHeap);
        seq->mHeap->mUnk_0c = 0;
        seq->mHeap = 0;
    }
    NNS_FndRemoveListObject(&sPrioList, seq);
    NNS_FndAppendListObject(&gFreeSeqPlayerList, seq);
    seq->mStatus = 0;
}

u32 sCaptureLock;
u32 sAlarmLock;
NNSFndList gFreeSeqPlayerList;
u32 sChannelLock;
NNSFndList sPrioList;
NNSSndSeqPlayer sSeqPlayer[16];
NNSSndPlayer sPlayer[32];
