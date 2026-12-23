#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

void SwiCall24(void);
void SwiWriteByte(const u8 *a);
u32 SwiReadByte(void);

#ifdef __cplusplus
}
#endif
