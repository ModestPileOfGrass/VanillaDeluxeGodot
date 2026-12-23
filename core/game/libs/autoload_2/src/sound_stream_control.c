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
#include "autoload_3/sound_capture_state.h"
#include "autoload_3/sound_stream_channels.h"
#include "sound_command_queue_5.h"
#include "sound_command_requests.h"
#include "sound_command_queue_7.h"
#include "sound_command_queue_6.h"
#include "finished_command_and_player_status.h"

void NNS_SndStrmFreeChannel(NNSSndStrm *stream) {
    if (stream->mChBitMask != 0) {
        NNS_SndUnlockChannel(stream->mChBitMask);
        stream->mChBitMask = 0;
        stream->mNumChannels = 0;
    }
}

void NNS_SndStrmStart(NNSSndStrm *stream) {
    SND_StartTimer(stream->mChBitMask, 0, 1 << stream->mAlarmNo, 0);
    if (stream->mStartFlag == 0) {
        PM_PrependPreSleepCallback(&stream->mPreSleepInfo);
        PM_AppendPostSleepCallback(&stream->mPostSleepInfo);
        stream->mStartFlag = 1;
    }
}

void NNS_SndStrmStop(NNSSndStrm *stream) {
    if (stream->mActiveFlag != 0) {
        ForceStopStrm(stream);
    }
}

void NNS_SndStrmSetVolume(NNSSndStrm *stream, s32 volume) {
    s32 c;
    s32 i;
    s32 v;

    stream->mVolume = volume;
    for (i = 0; i < stream->mNumChannels; i++) {
        c = stream->mChannelNo[i];
        v = SND_CalcChannelVolume(stream->mVolume + sStrmChannel[c].mVolume);
        SND_SetChannelVolume(1 << c, v & 255, v >> 8);
    }
}

void ForceStopStrm(NNSSndStrm *stream) {
    s32 r;

    if (stream->mStartFlag != 0) {
        SND_StopTimer(stream->mChBitMask, 0, 1 << stream->mAlarmNo, 0);
        PM_DeletePreSleepCallback(&stream->mPreSleepInfo);
        PM_DeletePostSleepCallback(&stream->mPostSleepInfo);
        stream->mStartFlag = 0;
        r = SND_GetCurrentCommandTag();
        SND_FlushCommand(1);
        SND_WaitForCommandProc(r);
    }
    ShutdownStrm(stream);
}

void ShutdownStrm(NNSSndStrm *stream) {
    NNS_SndFreeAlarm(stream->mAlarmNo);
    NNS_FndRemoveListObject(&sStrmList, stream);
    stream->mActiveFlag = 0;
}

NNSFndList sStrmList;
NNSSndStrmChannel sStrmChannel[16];
