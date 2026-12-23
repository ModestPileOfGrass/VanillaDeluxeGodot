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
#include "autoload_3/sound_capture_state.h"
#include "sound_command_queue_5.h"
#include "sound_command_queue_7.h"
#include "sound_command_queue_6.h"
#include "dma_copy_fill_wait_5.h"
#include "signed_unsigned_division.h"

s32 NNS_SndCaptureStartEffect(void *buffer, s32 bufSize, s32 format, s32 rate, s32 interval,
                              void (*callback)(void *buffer, void *bufSize, s32 format, s32 rate, void *interval),
                              void *arg) {
    NNS_SndCaptureStopEffect();
    if (sCapParam.mActiveFlag != 0) {
        return 0;
    }
    MIi_CpuClear32(0, buffer, bufSize);
    DC_FlushRange(buffer, bufSize);
    return NNSi_SndCaptureStart(1, buffer, buffer + ((u32) bufSize >> 1), (u32) bufSize >> 1, format, 0, 0, 1, rate,
                                127, 0, 127, interval, callback, arg);
}

void NNS_SndCaptureStopEffect(void) {
    if (sCapParam.mActiveFlag == 0) {
        return;
    }
    if (sCapParam.mType != 1) {
        return;
    }
    NNSi_SndCaptureStop();
}

void NNS_SndCaptureCreateThread(s32 a) {
    if (sIsThreadCreated != 0) {
        return;
    }
    sCurEffectInfo = 0;
    OS_InitMessageQueue(&sMesgQ, gCaptureMessageSlots, 8);
    OS_CreateThread(&gCaptureThread, (void (*)(u32)) RunCaptureCallbackLoop, 0, gCaptureThreadStack + sizeof(gCaptureThreadStack),
                    sizeof(gCaptureThreadStack), a);
    sIsThreadCreated = 1;
    OS_WakeupThreadDirect(&gCaptureThread);
}

void NNSi_SndCaptureInit(void) {
    sIsThreadCreated = 0;
    sCapParam.mActiveFlag = 0;
}

void NNSi_SndCaptureMain(void) {
    CaptureParam *g = &sCapParam;
    NNSSndFader *f;
    s32 t;

    if (g->mActiveFlag == 0) {
        return;
    }
    if (g->mType != 0) {
        return;
    }
    f = &g->mFader;
    NNSi_SndFaderUpdate(f);
    if (g->mFadeOutFlag != 0 && NNSi_SndFaderIsFinished(f) != 0) {
        NNSi_SndCaptureStop();
        return;
    }
    t = NNSi_SndFaderGet(f) >> 8;
    if (t == g->mVolume) {
        return;
    }
    SND_SetChannelVolume(g->mPlayChBitMask, t, 0);
    g->mVolume = t;
}

s32 NNSi_SndCaptureStart(s32 type, void *left, void *right, s32 length, s32 format, u32 input, u32 output, u32 loop,
                         s32 rate, u32 volume, s32 panLeft, s32 panRight, s32 parts,
                         void (*callback)(void *type, void *left, s32 right, s32 length, void *format),
                         void *callbackArg) {
    s32 fp;
    Unk0205e464B l36;
    Unk0205e464A l40;
    s32 l44 = 0;
    s32 l48;
    s32 s;
    s32 r7;
    s32 r6 = -1;
    u32 r5;
    CaptureParam *t = &sCapParam;

    DC_FlushRange(left, length);
    DC_FlushRange(right, length);
    r7 = format == 1 ? 1 : 0;
    fp = _s32_div_f(0x00ffb0ff, rate);
    if (callback != 0) {
        u32 v = length;

        if (r7 == 0) {
            v >>= 1;
        }
        fp = (fp + 16) & ~31;
        s = fp >> 5;
        l48 = s * _u32_div_f(v, parts);
        r5 = 32;
        if (r7 == 0) {
            r5 >>= 1;
        }
        r5 = r5 * s;
    }
    l40 = r7 != 0 ? UNK_0205E464_A_0 : UNK_0205E464_A_1;
    l36 = r7 != 0 ? UNK_0205E464_B_1 : UNK_0205E464_B_0;
    if (type != 2) {
        l44 = 10;
    }
    if (callback != 0) {
        r6 = NNS_SndAllocAlarm();
        if (r6 < 0) {
            return 0;
        }
    }
    if (NNS_SndLockCapture(3) == 0) {
        if (r6 >= 0) {
            NNS_SndFreeAlarm(r6);
        }
        return 0;
    }
    if (NNS_SndLockChannel(10) == 0) {
        if (r6 >= 0) {
            NNS_SndFreeAlarm(r6);
        }
        NNS_SndUnlockCapture(3);
        return 0;
    }
    SND_SetupChannelPcm(1, l40, left, loop != 0 ? 1 : 2, 0, (u32) length >> 2, volume, 0, fp, panLeft);
    SND_SetupCapture(0, l36, left, (u32) length >> 2, loop, input, output);
    SND_SetupChannelPcm(3, l40, right, loop != 0 ? 1 : 2, 0, (u32) length >> 2, volume, 0, fp, panRight);
    SND_SetupCapture(1, l36, right, (u32) length >> 2, loop, input, output);
    if (r6 >= 0) {
        SND_SetupAlarm(r6, l48 + r5, l48, AlarmCallback, t);
    }
    if (type == 1) {
        SND_SetOutputSelector(1, 2, 1, 1);
    }
    SND_StartTimer(l44, 3, r6 >= 0 ? 1 << r6 : 0, 0);
    t->mActiveFlag = 1;
    t->mType = type;
    t->mChBitMask = 10;
    t->mPlayChBitMask = l44;
    t->mCapBitMask = 3;
    t->mAlarmNo = r6;
    t->mFormat = format;
    t->mBufferL = left;
    t->mBufferR = right;
    t->mBufLen = length;
    t->mBlockSize = _u32_div_f(length, parts);
    t->mCurBuffer = 0;
    t->mInterval = parts;
    t->mCallback = callback;
    t->mCallbackArg = callbackArg;
    t->mVolume = volume;
    NNSi_SndFaderInit(&t->mFader);
    NNSi_SndFaderSet(&t->mFader, volume << 8, 1);
    t->mFadeOutFlag = 0;
    return 1;
}

void NNSi_SndCaptureStop(void) {
    CaptureParam *g = &sCapParam;
    s32 f;
    s32 r;

    if (g->mActiveFlag == 0) {
        return;
    }
    f = g->mAlarmNo >= 0;
    SND_StopTimer(g->mPlayChBitMask, g->mCapBitMask, f != 0 ? 1 << g->mAlarmNo : 0, 0);
    if (f != 0) {
        r = SND_GetCurrentCommandTag();
        SND_FlushCommand(1);
        SND_WaitForCommandProc(r);
        while (OS_ReceiveMessage(&sMesgQ, NULL, 0) != 0) {
        }
    }
    if (g->mCapBitMask != 0) {
        NNS_SndUnlockCapture(g->mCapBitMask);
    }
    if (g->mChBitMask != 0) {
        NNS_SndUnlockChannel(g->mChBitMask);
    }
    if (f != 0) {
        NNS_SndFreeAlarm(g->mAlarmNo);
    }
    if (g->mType == 1) {
        SND_SetOutputSelector(0, 0, 0, 0);
    }
    g->mActiveFlag = 0;
}

void NNSi_SndCaptureBeginSleep(void) {
    CaptureParam *g = &sCapParam;
    s32 r;

    if (g->mActiveFlag == 0) {
        return;
    }
    SND_StopTimer(g->mPlayChBitMask, g->mCapBitMask, g->mAlarmNo >= 0 ? 1 << g->mAlarmNo : 0, 0);
    r = SND_GetCurrentCommandTag();
    SND_FlushCommand(1);
    SND_WaitForCommandProc(r);
}

void NNSi_SndCaptureEndSleep(void) {
    CaptureParam *g = &sCapParam;

    if (g->mActiveFlag == 0) {
        return;
    }
    g->mCurBuffer = 0;
    MIi_CpuClear32(0, g->mBufferL, g->mBufLen);
    MIi_CpuClear32(0, g->mBufferR, g->mBufLen);
    DC_FlushRange(g->mBufferL, g->mBufLen);
    DC_FlushRange(g->mBufferR, g->mBufLen);
    SND_StartTimer(g->mPlayChBitMask, g->mCapBitMask, g->mAlarmNo >= 0 ? 1 << g->mAlarmNo : 0, 0);
}

void AlarmCallback(void *alarmArg) {
    CaptureParam *arg = alarmArg;
    u8 *p;
    u8 *q;
    s32 n;
    s32 off;
    EffectInfo *e;

    n = arg->mBlockSize;
    off = n * arg->mCurBuffer;
    p = arg->mBufferL + off;
    q = arg->mBufferR + off;

    if (sIsThreadCreated != 0) {
        sEffectInfoBuffer[sCurEffectInfo].mCap = arg;
        e = &sEffectInfoBuffer[sCurEffectInfo];
        e->mBlockSize = n;
        e->mOffset = off;
        e->mBufferL = p;
        e->mBufferR = q;
        OS_SendMessage(&sMesgQ, e, 0);
        sCurEffectInfo++;
        if (sCurEffectInfo >= 8) {
            sCurEffectInfo = 0;
        }
    } else {
        DC_InvalidateRange(p, n);
        DC_InvalidateRange(q, n);
        arg->mCallback(p, q, n, arg->mFormat, arg->mCallbackArg);
    }
    arg->mCurBuffer++;
    if (arg->mCurBuffer >= arg->mInterval) {
        arg->mCurBuffer = 0;
    }
}

void RunCaptureCallbackLoop(void) {
    EffectInfo *m;
    EffectInfo *q;
    CaptureParam *g;

    while (1) {
        OS_ReceiveMessage(&sMesgQ, (OSMessage *) &m, 1);
        q = m;
        DC_InvalidateRange(q->mBufferL, q->mBlockSize);
        DC_InvalidateRange(q->mBufferR, q->mBlockSize);
        g = q->mCap;
        g->mCallback(q->mBufferL, q->mBufferR, q->mBlockSize, g->mFormat, g->mCallbackArg);
    }
}

OSMessage gCaptureMessageSlots[8];
OSMessageQueue sMesgQ;
CaptureParam sCapParam;
EffectInfo sEffectInfoBuffer[8];
OSThread gCaptureThread;
