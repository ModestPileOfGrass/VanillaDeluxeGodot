#pragma once

#include "types.h"

struct PointValue;

void SetPointValue(u32 positionX, u32 positionY, u16 value);

u16 GetPointValue(u32 positionX, u32 positionY);

void ResetPointValues(void);

extern PointValue gPointValues[32];
