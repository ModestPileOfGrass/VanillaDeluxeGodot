#pragma once

#include "types.h"
#include "sound_player_control.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct SeqArcSlot {
    /* 00 */ NNSSndHandle mUnk_00;
    /* 04 */ s32 mUnk_04;
    /* 08 */ s32 mUnk_08;
    /* 0c */ s32 mUnk_0c;
    /* 10 */ s32 mUnk_10;
} SeqArcSlot;

extern SeqArcSlot gSeqArcSlots[16];
extern char *gSoundDataPathPtr;
extern s32 gSecondSeqTempoRatio;
extern s32 gCurrentSeqTempoRatio;
extern char gSoundDataPath[];

s32 StartSeqArcPickingSlot(s32 a, s32 b, s32 *p, s32 c);
s32 StartSeqArcWithPositionAndLevel(s32 a, s32 b, s32 *p, s32 c);
SeqArcSlot *FindPlayingSeqArcSlot(s32 a, s32 b);
SeqArcSlot *PickFreeSeqArcSlot(s32 a);
BOOL IsCurrentSeqHandleSet(void);
void StopCurrentSeqAndClearState(s32 a);
void SetCurrentSeqPaused(s32 a);
s32 SetSeqSlotTempoRatio(Unk0208fc08 *p, s32 a);
s32 SetSeqTempoRatio(s32 a);
s32 StartSeqInPlayerSlot(s32 a);
s32 ResumeCurrentSeqAndStopSecondSeq(s32 a, s32 b);

#ifdef __cplusplus
}
#endif
