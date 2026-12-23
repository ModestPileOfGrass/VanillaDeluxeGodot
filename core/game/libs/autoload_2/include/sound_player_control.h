#pragma once

#include "types.h"
#include "sound_archive_stream.h"
#include "linked_list_ops.h"

#ifdef __cplusplus
extern "C" {
#endif

struct NNSSndSeqPlayer;

typedef struct NNSSndHandle {
    /* 00 */ struct NNSSndSeqPlayer *mPlayer;
} NNSSndHandle;

typedef struct NNSSndSeqPlayer {
    /* 00 */ NNSSndHandle *mHandle;
    /* 04 */ struct NNSSndPlayer *mPlayer;
    /* 08 */ struct Unk0205d6e4B *mHeap;
    /* 0c */ NNSFndLink mPlayerLink;
    /* 14 */ NNSFndLink mPrioLink;
    /* 1c */ NNSSndFader mFader;
    /* 2c */ u8 mStatus;
    /* 2d */ u8 mStartFlag;
    /* 2e */ u8 mPauseFlag;
    /* 2f */ u8 mPrepareFlag;
    /* 30 */ s32 mCommandTag;
    /* 34 */ u16 mSeqType;
    /* 36 */ u8 mPad2[2];
    /* 38 */ u16 mSeqNo;
    /* 3a */ u16 mSeqArcIndex;
    /* 3c */ u8 mPlayerNo;
    /* 3d */ u8 mPrio;
    /* 3e */ s16 mVolume;
    /* 40 */ u8 mInitVolume;
    /* 41 */ u8 mExtVolume;
    /* 42 */ u8 mPad3[2];
} NNSSndSeqPlayer;

typedef struct Unk0208fc08 {
    /* 00 */ NNSSndHandle mUnk_00;
    /* 04 */ u32 mUnk_04;
    /* 08 */ u32 mUnk_08;
    /* 0c */ u32 mUnk_0c;
} Unk0208fc08;

extern Unk0208fc08 gSeqPlayerSlots[];
extern Unk0208fc08 data_0208fc18;

typedef struct NNSSndPlayer {
    /* 00 */ NNSFndList mPlayerList;
    /* 0c */ NNSFndList mHeapList;
    /* 18 */ u32 mPlayableSeqCount;
    /* 1c */ s32 mAllocChBitFlag;
    /* 20 */ u8 mVolume;
    /* 21 */ u8 mUnk_21[3];
} NNSSndPlayer;

typedef struct Unk0205d6e4B {
    /* 00 */ NNSFndLink mUnk_00;
    /* 08 */ void *mUnk_08;
    /* 0c */ NNSSndSeqPlayer *mUnk_0c;
    /* 10 */ s32 mUnk_10;
    /* 14 */ u8 mUnk_14[1];
} Unk0205d6e4B;

typedef enum { UNK_0205E464_A_0, UNK_0205E464_A_1 } Unk0205e464A;
typedef enum { UNK_0205E464_B_0, UNK_0205E464_B_1 } Unk0205e464B;

typedef struct CaptureParam {
    /* 00 */ s32 mActiveFlag;
    /* 04 */ s32 mType;
    /* 08 */ s32 mFormat;
    /* 0c */ void *mBufferL;
    /* 10 */ void *mBufferR;
    /* 14 */ s32 mBufLen;
    /* 18 */ s32 mBlockSize;
    /* 1c */ s32 mCurBuffer;
    /* 20 */ s32 mChBitMask;
    /* 24 */ s32 mPlayChBitMask;
    /* 28 */ s32 mCapBitMask;
    /* 2c */ s32 mAlarmNo;
    /* 30 */ s32 mInterval;
    /* 34 */ void (*mCallback)(void *a, void *b, s32 c, s32 d, void *e);
    /* 38 */ void *mCallbackArg;
    /* 3c */ NNSSndFader mFader;
    /* 4c */ s32 mFadeOutFlag;
    /* 50 */ s32 mVolume;
} CaptureParam;

typedef struct EffectInfo {
    /* 00 */ CaptureParam *mCap;
    /* 04 */ s32 mBlockSize;
    /* 08 */ s32 mOffset;
    /* 0c */ void *mBufferL;
    /* 10 */ void *mBufferR;
} EffectInfo;

NNSSndSeqPlayer *AllocSeqPlayer(s32 priority);
void ShutdownPlayer(NNSSndSeqPlayer *seq);
void ForceStopSeq(NNSSndSeqPlayer *seq);
void InsertPrioList(NNSSndSeqPlayer *seq);
void InsertPlayerList(NNSSndPlayer *player, NNSSndSeqPlayer *seq);
void InitPlayer(NNSSndSeqPlayer *seq);
void *NNSi_SndPlayerAllocHeap(s32 index, NNSSndSeqPlayer *seq);
void NNSi_SndPlayerPause(NNSSndSeqPlayer *a, s32 b);
void NNSi_SndPlayerStopSeq(NNSSndSeqPlayer *seq, s32 fadeSteps);
void NNSi_SndPlayerStartSeq(NNSSndSeqPlayer *seq, const void *data, u32 offset, const void *bank);
void NNSi_SndPlayerFreeSeqPlayer(NNSSndSeqPlayer *seq);
NNSSndSeqPlayer *NNSi_SndPlayerAllocSeqPlayer(NNSSndHandle *handle, s32 index, s32 priority);
void NNSi_SndPlayerMain(void);
void NNSi_SndPlayerInit(void);
s32 NNS_SndPlayerWriteGlobalVariable(s32 a, s16 b);
s32 NNS_SndPlayerWriteVariable(NNSSndHandle *handle, s32 variable, s32 value);
s32 NNS_SndPlayerReadVariable(NNSSndHandle *handle, s32 variable, s16 *value);
void NNS_SndPlayerSetSeqArcNo(NNSSndHandle *handle, s32 archive, s32 index);
void NNS_SndPlayerSetSeqNo(NNSSndHandle *handle, s32 number);
void NNS_SndPlayerSetTempoRatio(NNSSndHandle *handle, s32 ratio);
void NNS_SndPlayerSetTrackPan(NNSSndHandle *handle, s32 tracks, s32 pan);
void NNS_SndPlayerSetTrackPitch(NNSSndHandle *handle, s32 tracks, s32 pitch);
void NNS_SndPlayerSetTrackVolume(NNSSndHandle *handle, s32 tracks, s32 volume);
void NNS_SndPlayerSetTrackMuteEx(NNSSndHandle *handle, s32 tracks, s32 mute);
void NNS_SndPlayerSetChannelPriority(NNSSndHandle *handle, s32 priority);
void NNS_SndPlayerMoveVolume(NNSSndHandle *handle, s32 target, s32 steps);
void NNS_SndPlayerSetInitialVolume(NNSSndHandle *handle, s32 volume);
void NNS_SndPlayerSetVolume(NNSSndHandle *handle, s32 volume);
u16 NNS_SndPlayerCountPlayingSeqByPlayerNo(s32 a);
void NNS_SndHandleReleaseSeq(NNSSndHandle *handle);
void NNS_SndHandleInit(NNSSndHandle *handle);
void SetAllPriorityListPlayersPaused(s32 a);
void NNS_SndPlayerPause(NNSSndHandle *a, s32 b);
void StopSeqPlayersBySeqNoAndArc(s32 a, s32 b, s32 c);
void StopAllSeqsOfPlayer(s32 a, s32 b);
void NNS_SndPlayerStopSeq(NNSSndHandle *handle, s32 fadeSteps);
s32 NNS_SndPlayerCreateHeap(s32 index, void *heap, s32 size);
void NNS_SndPlayerSetAllocatableChannel(s32 index, s32 channels);
void NNS_SndPlayerSetPlayableSeqCount(s32 index, s32 seqCount);
void ShutdownStrm(NNSSndStrm *stream);
void ForceStopStrm(NNSSndStrm *stream);
void NNS_SndStrmSetVolume(NNSSndStrm *stream, s32 volume);
void NNS_SndStrmStop(NNSSndStrm *stream);
void NNS_SndStrmStart(NNSSndStrm *stream);
void NNS_SndStrmFreeChannel(NNSSndStrm *stream);
void RunCaptureCallbackLoop(void);
void AlarmCallback(void *alarmArg);
void NNSi_SndCaptureEndSleep(void);
void NNSi_SndCaptureBeginSleep(void);
void NNSi_SndCaptureStop(void);
s32 NNSi_SndCaptureStart(s32 type, void *left, void *right, s32 length, s32 format, u32 input, u32 output, u32 loop,
                         s32 rate, u32 volume, s32 panLeft, s32 panRight, s32 parts,
                         void (*callback)(void *type, void *left, s32 right, s32 length, void *format),
                         void *callbackArg);
void NNSi_SndCaptureMain(void);
void NNSi_SndCaptureInit(void);
void NNS_SndCaptureCreateThread(s32 a);
void NNS_SndCaptureStopEffect(void);
s32 NNS_SndCaptureStartEffect(void *buffer, s32 bufSize, s32 format, s32 rate, s32 interval,
                              void (*callback)(void *buffer, void *bufSize, s32 format, s32 rate, void *interval),
                              void *arg);

#ifdef __cplusplus
}
#endif
