#pragma once

#include "types.h"

class ZeroRotation {
public:
    ZeroRotation();
    virtual ~ZeroRotation();

    /* 04 */ s16 mAngleX;
    /* 06 */ s16 mAngleY;
    /* 08 */ s16 mAngleZ;
};
