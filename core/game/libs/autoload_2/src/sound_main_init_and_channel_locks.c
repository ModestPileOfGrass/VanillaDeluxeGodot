#include "sound_main_init_and_channel_locks.h"
#include "sound_command_requests.h"
#include "sound_command_queue_6.h"
#include "sound_command_queue_7.h"
#include "sound_command_queue_9.h"
#include "linked_list_ops.h"
#include "sound_player_control.h"
#include "sound_sleep.h"
#include "sound_archive_load.h"
#include "sound_command_queue_5.h"
#include "microphone_start_stop_and_sleep_callbacks.h"

#include "autoload_3/geometry_buffer_state.h"
#include "autoload_3/sound_sleep_callbacks.h"
#include "autoload_3/sound_sequence_players_and_locks.h"
#include "autoload_3/sound_players.h"
#include "stream_main_and_output_effects.h"
#include "sound_init_and_mutex.h"

void PlayerHeapDisposeCallback(Unk0205d6e4B *a) {
    NNSSndSeqPlayer *n;

    if (a->mUnk_08 == 0) {
        return;
    }
    NNS_SndHeapDestroy(a->mUnk_08);
    n = a->mUnk_0c;
    if (n != NULL) {
        n->mHeap = 0;
        return;
    }
    NNS_FndRemoveListObject(&sPlayer[a->mUnk_10].mHeapList, a);
}

void SetPlayerPriority(NNSSndSeqPlayer *seq, u32 priority) {
    NNSSndPlayer *p;

    p = seq->mPlayer;
    if (p != NULL) {
        NNS_FndRemoveListObject(&p->mPlayerList, seq);
        seq->mPlayer = NULL;
    }
    NNS_FndRemoveListObject(&sPrioList, seq);
    seq->mPrio = priority;
    if (p != NULL) {
        InsertPlayerList(p, seq);
    }
    InsertPrioList(seq);
}

BOOL NNS_SndLockChannel(u32 channels) {
    if (channels == 0) {
        return TRUE;
    }
    if (channels & sChannelLock) {
        return FALSE;
    }
    SND_LockChannel(channels, 0);
    sChannelLock |= channels;
    return TRUE;
}

void NNS_SndUnlockChannel(u32 channels) {
    if (channels == 0) {
        return;
    }
    SND_UnlockChannel(channels, 0);
    sChannelLock &= ~channels;
}

BOOL NNS_SndLockCapture(u32 captures) {
    if (captures & sCaptureLock) {
        return FALSE;
    }
    sCaptureLock |= captures;
    return TRUE;
}

void NNS_SndUnlockCapture(u32 captures) {
    sCaptureLock &= ~captures;
}

s32 NNS_SndAllocAlarm(void) {
    s32 i;
    u32 m;

    m = 1;
    for (i = 0; i < 8; i++) {
        if (!(sAlarmLock & m)) {
            sAlarmLock |= m;
            return i;
        }
        m <<= 1;
    }
    return -1;
}

void NNS_SndFreeAlarm(s32 alarm) {
    sAlarmLock &= ~(1 << alarm);
}

void NNSi_SndInitResourceMgr(void) {
    sChannelLock = 0;
    sCaptureLock = 0;
    sAlarmLock = 0;
}

void NNS_SndInit(void) {
    if (sNnsSndInitialized != 0) {
        return;
    }
    sNnsSndInitialized = 1;
    SND_Init();
    sPreSleepCallback.mCallback = BeginSleep;
    sPreSleepCallback.mArg = 0;
    sPostSleepCallback.mCallback = EndSleep;
    sPostSleepCallback.mArg = 0;
    PM_PrependPreSleepCallback(&sPreSleepCallback);
    PM_AppendPostSleepCallback(&sPostSleepCallback);
    NNSi_SndInitResourceMgr();
    NNSi_SndCaptureInit();
    NNSi_SndPlayerInit();
    sCurDriverInfo = -1;
    sDriverInfoFirstFlag = 1;
}

void NNS_SndMain(void) {
    while (SND_RecvCommandReply(0) != NULL) {
    }
    NNSi_SndPlayerMain();
    NNSi_SndCaptureMain();
    NNSi_SndArcStrmMain();
    SND_FlushCommand(0);
}

void BeginSleep(void *arg) {
    u32 t;

    NNSi_SndCaptureBeginSleep();
    SND_StopTimer(0, 0, 0, 0);
    t = SND_GetCurrentCommandTag();
    SND_FlushCommand(1);
    SND_WaitForCommandProc(t);
}

s32 sDriverInfoFirstFlag;
s32 sNnsSndInitialized;
s8 sCurDriverInfo;
PMSleepCallbackInfo sPostSleepCallback;
PMSleepCallbackInfo sPreSleepCallback;
