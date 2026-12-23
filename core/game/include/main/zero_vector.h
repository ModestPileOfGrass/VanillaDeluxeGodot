#pragma once

#include "types.h"

class ZeroVector {
public:
    ZeroVector();
    virtual ~ZeroVector();

    /* 04 */ s32 mX;
    /* 08 */ s32 mY;
    /* 0c */ s32 mZ;
};
