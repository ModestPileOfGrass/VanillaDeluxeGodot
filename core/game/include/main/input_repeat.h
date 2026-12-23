#pragma once

#include "types.h"

extern u8 gOwnParticipantInputIndex;

extern u8 gIsEndFadeBitsHeld;
extern u16 gRepeatTimers[4];
extern u16 gReleasedBits[4];
extern u16 gRepeatBits[4];

#define DOWN_AND_PRESSED_BITS_A 1
#define DOWN_AND_PRESSED_BITS_B 2
#define DOWN_AND_PRESSED_BITS_SELECT 4
#define DOWN_AND_PRESSED_BITS_START 8
#define DOWN_AND_PRESSED_BITS_RIGHT 0x10
#define DOWN_AND_PRESSED_BITS_LEFT 0x20
#define DOWN_AND_PRESSED_BITS_UP 0x40
#define DOWN_AND_PRESSED_BITS_DOWN 0x80
#define DOWN_AND_PRESSED_BITS_R 0x100
#define DOWN_AND_PRESSED_BITS_L 0x200
#define DOWN_AND_PRESSED_BITS_X 0x400
#define DOWN_AND_PRESSED_BITS_Y 0x800
#define DOWN_AND_PRESSED_BITS_SELECT_AND_START (DOWN_AND_PRESSED_BITS_SELECT | DOWN_AND_PRESSED_BITS_START)
#define DOWN_AND_PRESSED_BITS_R_AND_L (DOWN_AND_PRESSED_BITS_R | DOWN_AND_PRESSED_BITS_L)

struct DownAndPressedBits {
    /* 00 */ u16 mDownBits;
    /* 02 */ u16 mPressedBits;
};

extern DownAndPressedBits gParticipantInputBits[4];
