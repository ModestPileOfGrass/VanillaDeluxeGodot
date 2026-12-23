#pragma once

#include "types.h"

class Heap;

Heap *GetArchiveHeap(void);

void DeleteArchiveHeap(void);
void CreateArchiveHeap(void);

extern u8 gArchiveHeapBlock[];
