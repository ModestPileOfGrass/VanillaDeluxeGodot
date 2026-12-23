#pragma once

#include "types.h"

typedef struct Unk0207e614 Unk0207e614;
typedef struct Unk0207e614F Unk0207e614F;

#ifdef __cplusplus
extern "C" {
#endif

void RestoreSavedRegistersAndJump(Unk0207e614 *a, Unk0207e614F *b, u32 c);
void __rethrow(void);

#ifdef __cplusplus
}
#endif
