#include "coop.h"  // PORT: coop
#include "main/input_repeat.h"
#include "main/file_slot.h"
#include "autoload_3/end_fade_hook.h"
#include "main/connection_callback_queue.h"
#include "main/wireless_connection_stages.h"

void UpdateInputAndRepeatBits(void) {
    s32 i;
    unsigned long k;
    s32 j;
    u32 pressedBits;
    u32 bitMask;

    gIsEndFadeBitsHeld = FALSE;
    if (gIsEndFadeRequested != 0) {
        for (i = 0; i < 4; i++) {
            UpdateDownPressedReleasedBits(i, 0);
        }
        return;
    }
    gOwnParticipantInputIndex = coop_campaign() ? coop_menu_player : gOwnParticipantIndex;  // PORT: coop
    for (i = 0; i < 4; i++) {
        UpdateDownPressedReleasedBits(i, GetParticipantDownBits(i));
    }
    for (k = 0; k < 4; k++) {
        pressedBits = gParticipantInputBits[k].mPressedBits;
        j = 0;
        gRepeatBits[k] = j;
        for (; j < 16; j++) {
            bitMask = 1 << j;
            if (bitMask & pressedBits) {
                gRepeatBits[k] |= bitMask;
                gRepeatTimers[k] = 16;
            } else if (bitMask & gParticipantInputBits[k].mDownBits) {
                if (gRepeatTimers[k] != 0) {
                    gRepeatTimers[k]--;
                } else {
                    gRepeatBits[k] |= bitMask;
                    gRepeatTimers[k] = 8;
                }
            }
        }
    }
}

void UpdateDownPressedReleasedBits(u32 participantIndex, u32 downBits) {
    u16 previousDownBits;
    u32 changedBits;
    DownAndPressedBits *participantInput;
    if ((downBits & 0x30) == 0x30) {
        downBits &= ~0x30;
    }
    if ((downBits & 0xc0) == 0xc0) {
        downBits &= ~0xc0;
    }
    if ((downBits & 0x30c) == 0x30c && participantIndex == gOwnParticipantInputIndex) {
        gIsEndFadeBitsHeld = TRUE;
    }
    participantInput = &gParticipantInputBits[participantIndex];
    previousDownBits = participantInput->mDownBits;
    changedBits = downBits ^ previousDownBits;
    participantInput->mDownBits = downBits;
    downBits &= changedBits;
    participantInput->mPressedBits = downBits;
    gReleasedBits[participantIndex] = previousDownBits & changedBits;
}

BOOL TryFindPressedParticipant(u32 *outParticipantIndex, u32 bitMask) {
    u32 i;

    for (i = 0; i < 4; i++) {
        if (bitMask & gParticipantInputBits[i].mPressedBits) {
            if (outParticipantIndex != NULL) {
                *outParticipantIndex = i;
            }
            return TRUE;
        }
    }
    return FALSE;
}

BOOL TryFindDownParticipant(u32 *outParticipantIndex, u32 bitMask) {
    u32 i;

    for (i = 0; i < 4; i++) {
        if (bitMask & gParticipantInputBits[i].mDownBits) {
            if (outParticipantIndex != NULL) {
                *outParticipantIndex = i;
            }
            return TRUE;
        }
    }
    return FALSE;
}

void MoveIndexByDownUpRepeat(s32 *indexPtr, s32 count) {
    u16 repeatBits;

    repeatBits = gRepeatBits[0];
    if (repeatBits & 0x80) {
        (*indexPtr)++;
        if (*indexPtr >= count) {
            *indexPtr = 0;
        }
    } else if (repeatBits & 0x40) {
        (*indexPtr)--;
        if (*indexPtr < 0) {
            *indexPtr = count - 1;
        }
    }
}

void MoveIndexByRightLeftRepeat(s32 *indexPtr, s32 count) {
    u16 repeatBits;

    repeatBits = gRepeatBits[0];
    if (repeatBits & 0x10) {
        (*indexPtr)++;
        if (*indexPtr >= count) {
            *indexPtr = 0;
        }
    } else if (repeatBits & 0x20) {
        (*indexPtr)--;
        if (*indexPtr < 0) {
            *indexPtr = count - 1;
        }
    }
}

u8 gOwnParticipantInputIndex;
u8 gIsEndFadeBitsHeld;
u16 gReleasedBits[4];
u16 gRepeatTimers[4];
u16 gRepeatBits[4];
DownAndPressedBits gParticipantInputBits[4];
