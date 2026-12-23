#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

// A sound command: mNext, its id mId and four arguments mArg; the free list, the list waiting to be sent and the sent
// lists are chained through mNext.
typedef struct SNDCommand {
    /* 00 */ struct SNDCommand *mNext;
    /* 04 */ u32 mId;
    /* 08 */ u32 mArg[4];
} SNDCommand;

typedef void (*SNDAlarmHandler)(void *);

void PushCommand_impl(u32 id, u32 firstArg, u32 secondArg, u32 thirdArg, u32 fourthArg);
void SNDi_SetSurroundDecay(int decay);
void SNDi_SetTrackParam(int playerNo, u32 trackBitMask, u32 offset, u32 data, int size);
void SNDi_SetPlayerParam(int playerNo, u32 offset, u32 data, int size);
void SND_SetOutputSelector(int left, int right, int channel1, int channel3);
void SND_InvalidateWaveData(const void *start, const void *end);
void SND_InvalidateBankData(const void *start, const void *end);
void SND_InvalidateSeqData(const void *start, const void *end);
void SND_SetupChannelPcm(int chNo, int format, const void *dataaddr, int loop, int loopStart, int loopLen, u32 volume,
                         int shift, int timer, int pan);
void SND_SetChannelVolume(u32 chBitMask, int volume, int shift);
void SND_UnlockChannel(u32 chBitMask, u32 flags);
void SND_LockChannel(u32 chBitMask, u32 flags);
void SND_SetTrackMuteEx(int playerNo, u32 trackBitMask, int mute);
void SND_SetupAlarm(int alarmNo, u32 tick, u32 period, SNDAlarmHandler handler, void *arg);
void SND_SetupCapture(int capture, int format, void *buffer, u32 length, u32 loopFlag, u32 in, u32 out);
void SND_StopTimer(u32 chBitMask, u32 capBitMask, u32 alarmBitMask, u32 flags);
void SND_StartTimer(u32 chBitMask, u32 capBitMask, u32 alarmBitMask, u32 flags);
void SND_SetTrackAllocatableChannel(int playerNo, u32 trackBitMask, u32 chBitMask);
void SND_SetTrackPan(int playerNo, u32 trackBitMask, int pan);
void SND_SetTrackPitch(int playerNo, u32 trackBitMask, int pitch);
void SND_SetTrackVolume(int playerNo, u32 trackBitMask, int volume);

#ifdef __cplusplus
}
#endif
