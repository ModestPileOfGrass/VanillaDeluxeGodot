#pragma once

#include "types.h"

#define MUL_FIXED12_ROUNDED(a, b) ((s32) ((s64) (a) * (b) + 0x800 >> 12))
