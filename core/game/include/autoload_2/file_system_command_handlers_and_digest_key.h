#pragma once

#include "types.h"

typedef struct FSFile FSFile;

extern s32 (*fsi_default_command[])(FSFile *a);
extern u8 gDigestKeyBytes[];
