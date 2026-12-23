#pragma once

#include "types.h"

class Vector;

class Rotation;

class KoopaNew;

struct SpeedXBySide {
    /* 00 */ s32 mSpeedXBySide[2];
};

struct SpeedByKindTable {
    /* 00 */ s32 mSpeedByKind[3];
};

typedef void (KoopaNew::*KoopaNewVectorFn)(Vector *);

void AddModelProjectileWithRotation(s32 kind, Vector *startPos, s32 startValue, s32 initValue, Vector *scale,
                                    Rotation *rotation);
