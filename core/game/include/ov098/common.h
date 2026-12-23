#pragma once
#include "types.h"

class BulgeCurveBlock;

class HangingStripBlock;

BOOL LoadRopeNsbtx(void);

void SetPointValue(u32 positionX, u32 positionY, u16 value);

u16 GetPointValue(u32 positionX, u32 positionY);

#define BLOCK_STRIKE_KIND_VERTICAL_CONTACT 1

#define BLOCK_STRIKE_KIND_GROUND_POUND_DIVE 2

#define BLOCK_BREAK_CODE_VERTICAL_STRIKE 2

#define BLOCK_BREAK_CODE_CONTACT_BY_GIANT 3
