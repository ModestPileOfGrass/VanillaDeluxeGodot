#pragma once

#include "types.h"

typedef struct NNSFndList NNSFndList;

#ifdef __cplusplus
extern "C" {
#endif

void SetFirstObject(NNSFndList *list, void *object);
void NNS_FndInitList(NNSFndList *list, u16 offset);

#ifdef __cplusplus
}
#endif
