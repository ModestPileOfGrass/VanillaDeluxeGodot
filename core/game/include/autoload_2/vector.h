#pragma once

#include "types.h"

class PlaneVector;
class Vector;

struct TouchPoint {
    TouchPoint ComputeDifference(TouchPoint *other);
    TouchPoint() {}
    TouchPoint(s16 a, s16 b) {
        mPosX = a;
        mPosY = b;
    }
    ~TouchPoint() {}

    /* 00 */ s16 mPosX;
    /* 02 */ s16 mPosY;
};

u32 AdvanceRandomState(u32 *state);
