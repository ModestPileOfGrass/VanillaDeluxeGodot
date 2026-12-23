#include "stream_main_and_output_effects.h"
#include "cpu_copy_clear_16.h"
#include "sound_fader.h"
#include "cache_range_operations.h"
#include "dma_copy_fill_wait_5.h"
#include "sound_archive_item_loading.h"
#include "autoload_2/texture_vram_bank_and_sound_volume_tables.h"

#include "autoload_3/sound_stream_player_slots.h"
#include "sound_player_control.h"
#include "sound_command_requests.h"
#include "cpu_clear_copy_fill_bytes.h"
CallbackInfo sCallbackInfo = {-1};

extern s32 NNS_SndCaptureStartEffect(void *buffer, s32 bufSize, s32 format, s32 rate, s32 interval,
                                     void (*callback)(void *buffer, void *bufSize, s32 format, s32 rate,
                                                      void *interval),
                                     void *arg);

s32 NNS_SndCaptureStartOutputEffect(void *buffer, void *bufSize, s32 type) {
    NNS_SndCaptureChangeOutputEffect(type);
    return NNS_SndCaptureStartEffect(buffer, (s32) bufSize, 0, 32000, 2,
                                     (void (*)(void *, void *, s32, s32, void *)) EffectCallback, &sCallbackInfo);
}

void NNS_SndCaptureStopOutputEffect(void) {
    if (sCallbackInfo.mType == 1) {
        SNDi_SetSurroundDecay(0);
    }
    NNS_SndCaptureStopEffect();
}

void NNS_SndCaptureChangeOutputEffect(s32 type) {
    u32 s;

    if (type == sCallbackInfo.mType) {
        return;
    }
    if (sCallbackInfo.mType == 1) {
        SNDi_SetSurroundDecay(0);
    }
    s = OS_DisableInterrupts();
    MIi_CpuClear16(0, sCallbackInfo.mUnk_18, 192);
    sCallbackInfo.mType = type;
    switch (type) {
        case 1:
            sCallbackInfo.mEffectFunc = SurroundProc;
            break;
        case 2:
            sCallbackInfo.mEffectFunc = HeadphoneProc;
            break;
        case 3:
            sCallbackInfo.mEffectFunc = MonoProc;
            break;
        case 0:
            sCallbackInfo.mEffectFunc = NothingProc;
            break;
        default:
            sCallbackInfo.mEffectFunc = NothingProc;
            break;
    }
    OS_RestoreInterrupts(s);
    if (type != 1) {
        return;
    }
    SNDi_SetSurroundDecay(0x3000);
}

void EffectCallback(void *bufferL, void *bufferR, s32 len, s32 format, CallbackInfo *arg) {
    if (arg->mCbFunc != 0) {
        arg->mCbFunc(bufferL, bufferR, len, format, arg->mCbArg);
    }
    arg->mEffectFunc(bufferL, bufferR, len, arg);
    if (arg->mCbPostFunc != 0) {
        arg->mCbPostFunc(bufferL, bufferR, len, format, arg->mCbPostArg);
    }
    DC_FlushRange(bufferL, len);
    DC_FlushRange(bufferR, len);
}

void NothingProc(void) {}

void SurroundProc(s16 *bufferL, s16 *bufferR, u32 len, CallbackInfo *info) {
    s16 t[2];
    s32 n;
    s32 i;
    s32 x;
    s32 y;
    s32 e;
    s16 *p;
    s16 *q;

    n = len >> 1;
    for (i = 0; i < 2; i++) {
        x = (bufferL + n - 2)[i] - (bufferR + n - 2)[i];
        if (x < -32768) {
            x = -32768;
        } else if (x > 32767) {
            x = 32767;
        }
        t[i] = x;
    }
    p = &bufferL[n - 1];
    q = &bufferR[n - 1];
    for (; p >= bufferL + 2; p--, q--) {
        e = p[-2] - q[-2];
        x = p[0] + e;
        y = q[0] - e;
        if (e >= 0) {
            if (x < 32767) {
                p[0] = x;
            } else {
                p[0] = 32767;
            }
            if (y > -32768) {
                q[0] = y;
            } else {
                q[0] = -32768;
            }
        } else {
            if (x > -32768) {
                p[0] = x;
            } else {
                p[0] = -32768;
            }
            if (y < 32767) {
                q[0] = y;
            } else {
                q[0] = 32767;
            }
        }
    }
    for (i = 1; i >= 0; i--) {
        x = bufferL[i] + info->mUnk_18_w[i];
        if (x < -32768) {
            x = -32768;
        } else if (x > 32767) {
            x = 32767;
        }
        bufferL[i] = x;
        y = bufferR[i] - info->mUnk_18_w[i];
        if (y < -32768) {
            y = -32768;
        } else if (y > 32767) {
            y = 32767;
        }
        bufferR[i] = y;
    }
    for (i = 0; i < 2; i++) {
        info->mUnk_18_w[i] = t[i];
    }
}

void HeadphoneProc(s16 *bufferL, s16 *bufferR, u32 len, CallbackInfo *info) {
    u32 n;
    u32 m;
    s32 j;
    s32 idx;
    s32 x;
    s32 y;
    s32 v;
    u32 base;
    s32 w;
    u32 e;
    s16 f;
    s32 g;
    s32 h;
    n = len >> 1;
    base = 0;
    if (n > 24) {
        do {
            for (j = 0; j < 24; j++) {
                idx = j + base;
                f = bufferL[idx];
                x = f + info->mUnk_18[j].mUnk_00;
                y = bufferR[idx] + info->mUnk_18[j].mUnk_04;
                v = x;
                if (v < -32768) {
                    v = -32768;
                } else if (v > 32767) {
                    v = 32767;
                }
                bufferL[idx] = v;
                w = y;
                if (w < -32768) {
                    w = -32768;
                } else if (w > 32767) {
                    w = 32767;
                }
                bufferR[idx] = w;
                info->mUnk_18[j].mUnk_00 = y + 1 >> 2;
                info->mUnk_18[j].mUnk_04 = x + 1 >> 2;
            }

            base += 24;
        } while (n > base + 24);
    }
    m = n - base;
    for (j = 0; j < m; j++) {
        idx = j + base;
        g = bufferL[idx] + info->mUnk_18[j].mUnk_00;
        y = bufferR[idx] + info->mUnk_18[j].mUnk_04;
        if (g < -32768) {
            g = -32768;
        } else if (g > 32767) {
            g = 32767;
        }
        bufferL[idx] = g;
        if (y < -32768) {
            y = -32768;
        } else if (y > 32767) {
            y = 32767;
        }
        bufferR[idx] = y;
    }

    e = 24 - m;
    for (h = 0; h < e; h++) {
        info->mUnk_18[h].mUnk_00 = (&info->mUnk_18[m])[h].mUnk_00;
        info->mUnk_18[h].mUnk_04 = (&info->mUnk_18[m])[h].mUnk_04;
    }

    for (j = 0; j < m; j++) {
        info->mUnk_18[j + 24 - m].mUnk_00 = bufferR[j + base] + 1 >> 2;
        info->mUnk_18[j + 24 - m].mUnk_04 = bufferL[j + base] + 1 >> 2;
    }
}

void MonoProc(s16 *a, s16 *b, u32 c) {
    u32 n;
    s32 i;
    n = c >> 1;
    for (i = 0; i < n; i++) {
        a[i] = a[i] + b[i] + 1 >> 1;
    }

    MIi_CpuCopyFast(a, b, c);
}

void NNSi_SndArcStrmMain(void) {
    s16 *t;
    s32 i;
    s32 r;
    NNSSndStrmPlayer *p;
    u32 a;
    for (p = gStreamPlayers, i = 0, t = sStrmPlayer; i < 4; i++, p++) {
        if (!p->mActiveFlag) {
            continue;
        }
        if (p->mFinishCounter == 0) {
            ForceStopStrm_(p);
            continue;
        }
        if (p->mStartFlag && p->mPrepareFlag != 0) {
            NNS_SndStrmStart(&p->mStream);
            p->mPlayFlag = 1;
            p->mStartFlag = 0;
        }
        if (!p->mPlayFlag) {
            continue;
        }
        NNSi_SndFaderUpdate(&p->mFader);
        r = sStrmPlayer[p->mInitVolume];
        a = sStrmPlayer[NNSi_SndFaderGet(&p->mFader) >> 8];
        r = a + r;
        if (r != p->mVolume) {
            NNS_SndStrmSetVolume(&p->mStream, r);
            p->mVolume = r;
        }
        if (p->mFadeOutFlag && NNSi_SndFaderIsFinished(&p->mFader) != 0) {
            ForceStopStrm_(p);
        }
    }
}
