#include "sequence_archive_slot_control.h"
#include "sound_archive_item_loading.h"
#include "autoload_2/value_helpers_player_volume_and_loop_names.h"
#include "autoload_3/sound_player_state_and_kind_records.h"

s32 gCurrentSeqTempoRatio = 0x100;
s32 gSecondSeqTempoRatio = 0x100;
char *gSoundDataPathPtr = gSoundDataPath;
char gSoundDataPath[] = "/sound_data.sdat";

s32 ResumeCurrentSeqAndStopSecondSeq(s32 a, s32 b) {
    s32 i;

    if (gFileSoundInitDone == 0) {
        return 0;
    }
    if (IsCurrentSeqHandleSet()) {
        NNS_SndPlayerPause(&gSeqPlayerSlots[gCurrentSeqPlayerIndex].mUnk_00, 0);
        i = gCurrentSeqPlayerIndex;
        gSeqPlayerSlots[i].mUnk_04 = 0;
        NNS_SndPlayerMoveVolume(&gSeqPlayerSlots[i].mUnk_00, gPlayerVolume, a);
    }
    NNS_SndPlayerStopSeq(&data_0208fc18.mUnk_00, b);
    data_0208fc18.mUnk_08 = 0;
    return 1;
}

s32 StartSeqInPlayerSlot(s32 a) {
    s32 i;
    Unk0208fc08 *p;

    if (gFileSoundInitDone == 0) {
        return 0;
    }
    if (gSeqStartBlockFlag != 0) {
        return 1;
    }
    i = gCurrentSeqPlayerIndex;
    if (!(gCurrentSeqNo == a && IsCurrentSeqHandleSet()) && a != 2 && a != 18 && a != 3) {
        i = WrapValueOnceIntoRange(gCurrentSeqPlayerIndex + 1, 0, 1);
        p = &gSeqPlayerSlots[i];
        NNS_SndPlayerStopSeq(&p->mUnk_00, 30);
        if (gCurrentSeqNo == -1 || a == 4 || a == 28 || a == 5 || a == 20 || a == 22 || a == 19 || a == 111 ||
            a == 33 || a == 34 || a == 108 || a == 8) {
            NNS_SndArcPlayerStartSeq(p, a);
            gTempoRaised = 0;
            gSeqStartDelayCount = -1;
        } else {
            gSeqStartDelayCount = 30;
        }
        gSeqPlayerSlots[i].mUnk_08 = 1;
    } else if (a == 2 || a == 3 || a == 18) {
        i = WrapValueOnceIntoRange(gCurrentSeqPlayerIndex + 1, 0, 1);
        p = &gSeqPlayerSlots[i];
        NNS_SndPlayerStopSeq(&p->mUnk_00, 1);
        NNS_SndArcPlayerStartSeq(p, a);
        gTempoRaised = 0;
        gSeqPlayerSlots[i].mUnk_08 = 1;
        gSeqStartDelayCount = -1;
    } else if (IsCurrentSeqHandleSet()) {
        if (gSeqPlayerSlots[i].mUnk_04 != 0) {
            NNS_SndPlayerPause(&gSeqPlayerSlots[i].mUnk_00, 0);
        }
    }
    gSeqPlayerSlots[i].mUnk_04 = 0;
    if (gArc25Seq10StartedFlagStartAndUpdate != 0) {
        SetAndMovePlayerVolume(0, 0);
    }
    gCurrentSeqPlayerIndex = i;
    gCurrentSeqNo = a;
    if (a == 107) {
        if (gTrackMuteFlag != 0) {
            NNS_SndPlayerSetTrackMuteEx(&gSeqPlayerSlots[i].mUnk_00, 0xffff, 0);
        } else {
            NNS_SndPlayerSetTrackMuteEx(&gSeqPlayerSlots[i].mUnk_00, 0x102, 1);
        }
    }
    for (i = 0; i < 4; i++) {
        gSeqVariableValues[i] = -1;
    }
    return 1;
}

s32 SetSeqTempoRatio(s32 a) {
    Unk0208fc08 *p;
    if (data_0208fc18.mUnk_00.mPlayer != 0) {
        gSecondSeqTempoRatio = a;
        p = &data_0208fc18;
    } else {
        if (!IsCurrentSeqHandleSet()) {
            return 0;
        }
        if (gCurrentSeqNo == 111) {
            return 0;
        }
        p = &gSeqPlayerSlots[gCurrentSeqPlayerIndex];
        gCurrentSeqTempoRatio = a;
    }
    return SetSeqSlotTempoRatio(p, a);
}

s32 SetSeqSlotTempoRatio(Unk0208fc08 *p, s32 a) {
    if (p == 0) {
        return 0;
    }
    if (p->mUnk_00.mPlayer == 0) {
        return 0;
    }
    NNS_SndPlayerSetTempoRatio(&p->mUnk_00, a);
    if (a == 256) {
        gTempoRaised = 0;
    }
    if (a == 358) {
        gTempoRaised = 1;
    }
    return 1;
}

void SetCurrentSeqPaused(s32 a) {
    if (!IsCurrentSeqHandleSet()) {
        return;
    }
    NNS_SndPlayerPause(&gSeqPlayerSlots[gCurrentSeqPlayerIndex].mUnk_00, a);
    gSeqPlayerSlots[gCurrentSeqPlayerIndex].mUnk_04 = a;
    SetAllPriorityListPlayersPaused(a);
}

void StopCurrentSeqAndClearState(s32 a) {
    gSeqPlayerSlots[gCurrentSeqPlayerIndex].mUnk_04 = 0;
    gSeqPlayerSlots[gCurrentSeqPlayerIndex].mUnk_08 = 0;
    if (IsCurrentSeqHandleSet()) {
        NNS_SndPlayerStopSeq(&gSeqPlayerSlots[gCurrentSeqPlayerIndex].mUnk_00, a);
    }
}

BOOL IsCurrentSeqHandleSet(void) {
    return gSeqPlayerSlots[gCurrentSeqPlayerIndex].mUnk_00.mPlayer != 0;
}

SeqArcSlot *PickFreeSeqArcSlot(s32 a) {
    s32 i;
    s32 r;

    gSeqArcSlotCursor = WrapValueOnceIntoRange(gSeqArcSlotCursor + 1, 0, 16);
    for (i = 0; i < 16; i++) {
        r = WrapValueOnceIntoRange(gSeqArcSlotCursor + i, 0, 16);
        if (gSeqArcSlots[r].mUnk_00.mPlayer == 0) {
            gSeqArcSlotCursor = r;
            return &gSeqArcSlots[r];
        }
    }
    if (a != 0) {
        return &gSeqArcSlots[gSeqArcSlotCursor];
    }
    return 0;
}

SeqArcSlot *FindPlayingSeqArcSlot(s32 a, s32 b) {
    s32 i;

    for (i = 0; i < 16; i++) {
        if (gSeqArcSlots[i].mUnk_08 == a && gSeqArcSlots[i].mUnk_04 == b && gSeqArcSlots[i].mUnk_00.mPlayer != 0) {
            return &gSeqArcSlots[i];
        }
    }
    return 0;
}

s32 StartSeqArcWithPositionAndLevel(s32 a, s32 b, s32 *p, s32 c) {
    return StartSeqArcPickingSlot(a, b, p, c);
}

s32 StartSeqArcPickingSlot(s32 a, s32 b, s32 *p, s32 c) {
    SeqArcSlot *e;
    s32 f;
    s32 h;
    s32 g;
    s32 v;
    s32 w;

    if (gFileSoundInitDone == 0 && gSoundSetupDone == 0) {
        return 0;
    }
    if (gSoundCharacterIndex != 0) {
        if ((b == 1 && a == 26) || (b == 28 && a == 1) || (b == 28 && a == 3) || (b == 28 && a == 5)
            || (b == 28 && a == 7)
            || (b == 14 && a == 0) || (b == 14 && a == 15) || (b == 19 && a == 5) || (b == 34 && a == 7)
            || (b == 37 && a == 6) || (b == 15 && a == 8)) {
            a++;
        }
    }
    e = FindPlayingSeqArcSlot(b, a);
    f = 0;
    if (c == 2) {
        e = PickFreeSeqArcSlot(e == 0);
    } else if (c == 0) {
        if (e == 0) {
            e = PickFreeSeqArcSlot(1);
        }
    } else if (e != 0) {
        if ((b == 8 && a == 1) || (b == 14 && a == 7) || (b == 15 && a == 10) || (b == 15 && a == 11)
            || (b == 23 && a == 15)) {
            g = ComputeAbsoluteValue(p[0] - 128);
            h = ComputeAbsoluteValue(gPreviousPositionOffset);
            if (ComputeAbsoluteValue(g - h) <= 256) {
                f = 1;
            } else {
                e = PickFreeSeqArcSlot(1);
            }
            gPreviousPositionOffset = p[0] - 128;
        } else {
            f = 1;
        }
    } else {
        e = PickFreeSeqArcSlot(1);
    }
    if (e == 0) {
        return 0;
    }
    if (f == 0) {
        NNS_SndPlayerStopSeq(&e->mUnk_00, 0);
        if (b == 29 && a == 28) {
            if (p[2] < 0) {
                p[2] = 0;
            }
            if (p[2] > 2) {
                p[2] = 0;
            }
            NNS_SndPlayerWriteGlobalVariable(0, p[2]);
        }
        if (b == 29 && a == 19) {
            if (p[2] - 1 < 0) {
                p[2] = 0;
            }
            if (p[2] - 1 > 8) {
                p[2] = 7;
            }
            NNS_SndPlayerWriteGlobalVariable(1, p[2] - 1);
        }
        NNS_SndArcPlayerStartSeqArc(e, b, a);
        if (b == 29 && a == 40) {
            SetAndMovePlayerVolume(0, 1);
            gArc29Seq40StartedFlag = 1;
        }
        if (b == 25 && a == 10) {
            SetAndMovePlayerVolume(0, 1);
            gArc25Seq10StartedFlagStartAndUpdate = 1;
            gArc25Seq10StartedFlagUpdateOnly = 1;
            gArc25Seq11StartedFlag = 0;
        }
        if (b == 25 && a == 11) {
            SetAndMovePlayerVolume(0, 0);
            gArc25Seq11StartedFlag = 1;
        }
        e->mUnk_04 = a;
        e->mUnk_08 = b;
        if (c == 1) {
            e->mUnk_0c = 1;
        } else {
            e->mUnk_0c = 0;
        }
    }
    e->mUnk_10 = 1;
    v = gSeqArcStartVolume;
    f = 64;
    if (p != 0) {
        if (IsValueInRange(p[0], 0, 256)) {
            f >>= 1;
        }
        g = p[0] - 128;
        NNS_SndPlayerSetTrackPan(&e->mUnk_00, 0xffff, ClampValueBetween(g * f / 128, -f, f));
        w = ClampValueBetween(v * 2 - ComputeAbsoluteValue(g), 0, 127);
        if ((b == 0 && a == 3) || (b == 1 && a == 22) || (b == 6 && a == 2) || (b == 38 && a == 2)
            || (b == 31 && a == 14) || (b == 31 && a == 15) || (b == 31 && a == 16) || (b == 31 && a == 27)
            || (b == 29 && a == 6)) {
            w = w * p[2] / 127;
        }
        NNS_SndPlayerSetVolume(&e->mUnk_00, w);
    }
    return 1;
}
